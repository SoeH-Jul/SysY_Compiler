#include <backend/ra/linear_scan.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_instruction.h>
#include <backend/mir/m_block.h>
#include <backend/mir/m_defs.h>
#include <backend/target/target_reg_info.h>
#include <backend/target/target_instr_adapter.h>
#include <backend/common/cfg.h>
#include <backend/common/cfg_builder.h>
#include <utils/dynamic_bitset.h>
#include <debug.h>

#include <map>
#include <set>
#include <unordered_map>
#include <deque>
#include <algorithm>
#include <limits>
#include <optional>

namespace BE::RA
{
    /*
     * 线性扫描寄存器分配（Linear Scan）教学版说明
     *
     * 目标：将每个虚拟寄存器（vreg）的活跃区间映射到目标机的物理寄存器或栈槽（溢出）。
     *
     * 核心步骤（整数/浮点分开执行，流程相同）：
     * 1) 指令线性化与编号：为函数内所有指令分配全局顺序号，记录每个基本块的 [start, end) 区间，
     *    同时收集调用点（callPoints），用于偏好分配被调用者保存寄存器（callee-saved）。
     * 2) 构建 USE/DEF：枚举每条指令的使用与定义寄存器，聚合到基本块级的 USE/DEF 集合。
     * 3) 活跃性分析：在 CFG 上迭代 IN/OUT，满足 IN = USE ∪ (OUT − DEF) 直至收敛。
     * 4) 活跃区间构建：按基本块从后向前，根据 IN/OUT 与指令次序，累积每个 vreg 的若干 [start, end) 段并合并。
     * 5) 标记跨调用：若区间与任意调用点重叠（交叉），标记 crossesCall=true，以便后续优先使用被调用者保存寄存器。
     * 6) 线性扫描分配：将区间按起点排序，维护活动集合 active；到达新区间时先移除已过期区间，然后
     *    尝试选择空闲物理寄存器；若无空闲则选择一个区间溢出（常见启发：溢出“结束点更远”的区间）。
     * 7) 重写 MIR：对未分配物理寄存器的 use/def，在指令前/后插入 reload/spill，并用临时物理寄存器替换操作数。
     *
     * 提示：
     * - 通过 TargetInstrAdapter 提供的接口完成目标无关的指令读写。
     * - TargetRegInfo 提供了可分配寄存器集合、被调用者保存寄存器、保留寄存器等信息。
     */
    namespace
    {
        struct Interval
        {
            BE::Register         vreg;
            int                  start       = std::numeric_limits<int>::max();
            int                  end         = -1;
            bool                 crossesCall = false;

            void include(int pos)
            {
                if (pos < start) start = pos;
                if (pos + 1 > end) end = pos + 1;
            }
        };

        struct IntervalOrder
        {
            bool operator()(const Interval* a, const Interval* b) const
            {
                if (a->start != b->start) return a->start < b->start;
                return a->end < b->end;
            }
        };
    }  // namespace

    static std::vector<int> buildAllocatableInt(const BE::Targeting::TargetRegInfo& ri)
    {
        std::set<int> reserved(ri.reservedRegs().begin(), ri.reservedRegs().end());
        std::vector<int> regs;
        for (int r : ri.intRegs())
            if (!reserved.count(r)) regs.push_back(r);
        return regs;
    }
    static std::vector<int> buildAllocatableFloat(const BE::Targeting::TargetRegInfo& ri)
    {
        std::set<int> reserved(ri.reservedRegs().begin(), ri.reservedRegs().end());
        std::vector<int> regs;
        for (int r : ri.floatRegs())
            if (!reserved.count(r)) regs.push_back(r);
        return regs;
    }

    void LinearScanRA::allocateFunction(BE::Function& func, const BE::Targeting::TargetRegInfo& regInfo)
    {
        ASSERT(BE::Targeting::g_adapter && "TargetInstrAdapter is not set");

        std::map<BE::Block*, std::pair<int, int>>                                   blockRange;
        std::vector<std::pair<BE::Block*, std::deque<BE::MInstruction*>::iterator>> id2iter;
        std::set<int>                                                               callPoints;
        int                                                                         ins_id = 0;
        for (auto& [bid, block] : func.blocks)
        {
            int start = ins_id;
            for (auto it = block->insts.begin(); it != block->insts.end(); ++it, ++ins_id)
            {
                id2iter.emplace_back(block, it);
                if (BE::Targeting::g_adapter->isCall(*it)) callPoints.insert(ins_id);
            }
            blockRange[block] = {start, ins_id};
        }

        std::map<BE::Block*, std::set<BE::Register>> USE, DEF;
        for (auto& [bid, block] : func.blocks)
        {
            std::set<BE::Register> use, def;
            for (auto it = block->insts.begin(); it != block->insts.end(); ++it)
            {
                std::vector<BE::Register> uses, defs;
                BE::Targeting::g_adapter->enumUses(*it, uses);
                BE::Targeting::g_adapter->enumDefs(*it, defs);
                for (auto& d : defs)
                    if (!def.count(d)) def.insert(d);
                for (auto& u : uses)
                    if (!def.count(u)) use.insert(u);
            }
            USE[block] = std::move(use);
            DEF[block] = std::move(def);
        }

        BE::MIR::CFG*                                 cfg = nullptr;
        std::map<BE::Block*, std::vector<BE::Block*>> succs;
        {
            BE::MIR::CFGBuilder builder(BE::Targeting::g_adapter);
            cfg = builder.buildCFGForFunction(&func);
            if (cfg)
            {
                for (auto& [bid, block] : func.blocks)
                {
                    if (!block) continue;
                    std::vector<BE::Block*> succ;
                    if (bid < cfg->graph_id.size())
                    {
                        for (uint32_t to : cfg->graph_id[bid])
                        {
                            if (cfg->blocks.count(to)) succ.push_back(cfg->blocks[to]);
                        }
                    }
                    succs[block] = std::move(succ);
                }
            }
        }

        // ============================================================================
        // 活跃性分析（IN/OUT）
        // ============================================================================
        // IN[b] = USE[b] ∪ (OUT[b] − DEF[b])，OUT[b] = ⋃ IN[s]，其中 s ∈ succs[b]
        // 迭代执行上述操作直到不变为止
        std::map<BE::Block*, std::set<BE::Register>> IN, OUT;
        bool                                         changed = true;
        while (changed)
        {
            changed = false;
            for (auto& [bid, block] : func.blocks)
            {
                std::set<BE::Register> newOUT;
                for (auto* s : succs[block])
                {
                    auto it = IN.find(s);
                    if (it != IN.end()) newOUT.insert(it->second.begin(), it->second.end());
                }
                std::set<BE::Register> newIN = USE[block];

                for (auto& r : newOUT)
                    if (!DEF[block].count(r)) newIN.insert(r);

                if (!(newOUT != OUT[block] || newIN != IN[block])) continue;

                OUT[block] = std::move(newOUT);
                IN[block]  = std::move(newIN);
                changed    = true;
            }
        }

        delete cfg;

        auto isFloatReg = [](const BE::Register& r) -> bool {
            if (!r.dt) return false;
            return r.dt->dt == BE::DataType::Type::FLOAT;
        };

        std::map<BE::Register, Interval> intIntervals;
        std::map<BE::Register, Interval> floatIntervals;

        for (int idx = 0; idx < static_cast<int>(id2iter.size()); ++idx)
        {
            auto [block, it] = id2iter[idx];
            std::vector<BE::Register> uses, defs;
            BE::Targeting::g_adapter->enumUses(*it, uses);
            BE::Targeting::g_adapter->enumDefs(*it, defs);

            for (auto& u : uses)
            {
                if (!u.isVreg) continue;
                auto& interval = isFloatReg(u) ? floatIntervals[u] : intIntervals[u];
                interval.vreg  = u;
                interval.include(idx);
            }

            for (auto& d : defs)
            {
                if (!d.isVreg) continue;
                auto& interval = isFloatReg(d) ? floatIntervals[d] : intIntervals[d];
                interval.vreg  = d;
                interval.include(idx);
            }
        }

        auto finalizeIntervals = [&](std::map<BE::Register, Interval>& table) {
            std::vector<Interval*> list;
            for (auto& [reg, interval] : table)
            {
                if (interval.start == std::numeric_limits<int>::max()) interval.start = 0;
                if (interval.end < interval.start) interval.end = interval.start + 1;
                for (int cp : callPoints)
                {
                    if (cp >= interval.start && cp < interval.end)
                    {
                        interval.crossesCall = true;
                        break;
                    }
                }
                list.push_back(&interval);
            }
            std::sort(list.begin(), list.end(), IntervalOrder());
            return list;
        };

        auto intList   = finalizeIntervals(intIntervals);
        auto floatList = finalizeIntervals(floatIntervals);

        // ============================================================================
        // 线性扫描主循环
        // ============================================================================
        // 作用：按区间起点排序；进入新区间前，先从活动集合 active 移除“已结束”的区间；
        // 然后尝试分配空闲物理寄存器；若无可用，执行溢出策略（如“溢出结束点更远”的区间）。
        auto allIntRegs   = buildAllocatableInt(regInfo);
        auto allFloatRegs = buildAllocatableFloat(regInfo);

        int spillTmpInt   = -1;
        int spillTmpFloat = -1;
        if (!allIntRegs.empty())
        {
            spillTmpInt = allIntRegs.back();
            allIntRegs.pop_back();
        }
        if (!allFloatRegs.empty())
        {
            spillTmpFloat = allFloatRegs.back();
            allFloatRegs.pop_back();
        }

        std::set<int> calleeInt(regInfo.calleeSavedIntRegs().begin(), regInfo.calleeSavedIntRegs().end());
        std::set<int> calleeFloat(regInfo.calleeSavedFloatRegs().begin(), regInfo.calleeSavedFloatRegs().end());

        std::map<BE::Register, int> vregPhys;
        std::map<BE::Register, int> vregSpill;

        auto linearScan = [&](const std::vector<Interval*>& intervals, std::vector<int>& regPool,
                                 const std::set<int>& calleeSet, bool isFloat) {
            std::vector<std::pair<Interval*, int>> active;
            std::set<int>                          used;

            auto expireOld = [&](int position) {
                active.erase(std::remove_if(active.begin(), active.end(),
                                   [&](const auto& entry) {
                                       if (entry.first->end <= position)
                                       {
                                           used.erase(entry.second);
                                           return true;
                                       }
                                       return false;
                                   }),
                    active.end());
            };

            auto choosePhys = [&](Interval* interval) -> int {
                std::vector<int> ordered;
                if (interval->crossesCall)
                {
                    for (int r : regPool)
                        if (calleeSet.count(r)) ordered.push_back(r);
                    for (int r : regPool)
                        if (!calleeSet.count(r)) ordered.push_back(r);
                }
                else
                {
                    for (int r : regPool)
                        if (!calleeSet.count(r)) ordered.push_back(r);
                    for (int r : regPool)
                        if (calleeSet.count(r)) ordered.push_back(r);
                }
                for (int r : ordered)
                    if (!used.count(r)) return r;
                return -1;
            };

            for (auto* interval : intervals)
            {
                expireOld(interval->start);
                int phys = choosePhys(interval);
                if (phys == -1)
                {
                    if (active.empty())
                    {
                        int slot = func.frameInfo.createSpillSlot(8);
                        vregSpill[interval->vreg] = slot;
                        continue;
                    }
                    auto spill = active.back();
                    if (spill.first->end > interval->end)
                    {
                        vregSpill[spill.first->vreg] = func.frameInfo.createSpillSlot(8);
                        vregPhys[interval->vreg]     = spill.second;
                        used.insert(spill.second);
                        active.back()       = {interval, spill.second};
                        std::sort(active.begin(), active.end(), [](auto& a, auto& b) { return a.first->end < b.first->end; });
                        vregPhys.erase(spill.first->vreg);
                    }
                    else
                    {
                        vregSpill[interval->vreg] = func.frameInfo.createSpillSlot(8);
                    }
                }
                else
                {
                    vregPhys[interval->vreg] = phys;
                    used.insert(phys);
                    active.emplace_back(interval, phys);
                    std::sort(active.begin(), active.end(), [](auto& a, auto& b) { return a.first->end < b.first->end; });
                }
            }
        };

        linearScan(intList, allIntRegs, calleeInt, false);
        linearScan(floatList, allFloatRegs, calleeFloat, true);

        // ============================================================================
        // 重写 MIR（插入 reload/spill，替换 use/def）
        // ============================================================================
        auto getPhysReg = [&](const BE::Register& vr) -> std::optional<BE::Register> {
            auto it = vregPhys.find(vr);
            if (it == vregPhys.end()) return std::nullopt;
            if (it->second < 0) return std::nullopt;
            return BE::Register(it->second, vr.dt, false);
        };

        auto getSpillSlot = [&](const BE::Register& vr) -> int {
            auto it = vregSpill.find(vr);
            if (it == vregSpill.end()) return -1;
            return it->second;
        };

        auto getScratch = [&](const BE::Register& vr) -> BE::Register {
            if (isFloatReg(vr) && spillTmpFloat >= 0) return BE::Register(spillTmpFloat, vr.dt, false);
            if (!isFloatReg(vr) && spillTmpInt >= 0) return BE::Register(spillTmpInt, vr.dt, false);
            return BE::Register(regInfo.zeroRegId(), vr.dt, false);
        };

        for (auto& [bid, block] : func.blocks)
        {
            if (!block) continue;
            for (auto it = block->insts.begin(); it != block->insts.end(); ++it)
            {
                std::vector<BE::Register> uses, defs;
                BE::Targeting::g_adapter->enumUses(*it, uses);
                BE::Targeting::g_adapter->enumDefs(*it, defs);

                for (auto& u : uses)
                {
                    if (!u.isVreg) continue;
                    if (auto phys = getPhysReg(u))
                        BE::Targeting::g_adapter->replaceUse(*it, u, *phys);
                    else
                    {
                        int   fi     = getSpillSlot(u);
                        auto  scratch = getScratch(u);
                        if (fi >= 0 && scratch.rId != regInfo.zeroRegId())
                        {
                            BE::Targeting::g_adapter->insertReloadBefore(block, it, scratch, fi);
                            BE::Targeting::g_adapter->replaceUse(*it, u, scratch);
                        }
                    }
                }

                for (auto& d : defs)
                {
                    if (!d.isVreg) continue;
                    if (auto phys = getPhysReg(d))
                    {
                        BE::Targeting::g_adapter->replaceDef(*it, d, *phys);
                    }
                    else
                    {
                        int   fi      = getSpillSlot(d);
                        auto  scratch = getScratch(d);
                        if (fi >= 0 && scratch.rId != regInfo.zeroRegId())
                        {
                            BE::Targeting::g_adapter->replaceDef(*it, d, scratch);
                            BE::Targeting::g_adapter->insertSpillAfter(block, it, scratch, fi);
                        }
                    }
                }
            }
        }
    }
}  // namespace BE::RA
