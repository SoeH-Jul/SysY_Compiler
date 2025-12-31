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
            std::vector<std::pair<int, int>> segments; // 改为多个区间段
            bool                 crossesCall = false;

            void include(int pos)
            {
                if (segments.empty())
                {
                    segments.emplace_back(pos, pos + 1);
                    return;
                }

                // Conservative: extend a single live range from first to last use/def.
                if (pos < segments.back().first) segments.back().first = pos;
                if (pos + 1 > segments.back().second) segments.back().second = pos + 1;
            }

            // 获取区间的起始位置
            int getStart() const { return segments.empty() ? std::numeric_limits<int>::max() : segments.front().first; }
            
            // 获取区间的结束位置
            int getEnd() const { return segments.empty() ? -1 : segments.back().second; }
        };

        struct IntervalOrder
        {
            bool operator()(const Interval* a, const Interval* b) const
            {
                return a->getStart() < b->getStart();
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

        for (auto& [bid, block] : func.blocks)
        {
            auto rangeIt = blockRange.find(block);
            if (rangeIt == blockRange.end()) continue;
            int start = rangeIt->second.first;
            int end   = rangeIt->second.second;
            if (start >= end) continue;

            auto markRange = [&](const BE::Register& reg) {
                if (!reg.isVreg) return;
                auto& interval = isFloatReg(reg) ? floatIntervals[reg] : intIntervals[reg];
                interval.vreg  = reg;
                interval.include(start);
                interval.include(end - 1);
            };

            for (auto& r : IN[block]) markRange(r);
            for (auto& r : OUT[block]) markRange(r);
        }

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
                if (interval.getStart() == std::numeric_limits<int>::max())
                {
                    // 如果没有区间段，添加一个默认的[0, 1)区间段
                    interval.segments.emplace_back(0, 1);
                }
                for (int cp : callPoints)
                {
                    for (auto& [start, end] : interval.segments)
                    {
                        if (cp >= start && cp < end)
                        {
                            interval.crossesCall = true;
                            break;
                        }
                    }
                    if (interval.crossesCall) break;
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

        auto linearScan = [&](std::vector<Interval*>& intervals, std::vector<int>& regPool, 
                                 const std::set<int>& calleeSet, bool isFloat) {
            std::vector<std::pair<Interval*, int>> active;
            std::set<int>                          used;

            auto expireOld = [&](int position) {
                active.erase(std::remove_if(active.begin(), active.end(),
                                   [&](const auto& entry) {
                                       if (entry.first->getEnd() <= position)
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

            // 使用索引遍历，而不是范围for循环，以避免迭代器失效
            size_t i = 0;
            while (i < intervals.size())
            {
                auto* interval = intervals[i];
                expireOld(interval->getStart());
                int phys = choosePhys(interval);
                if (phys == -1)
                {
                    if (active.empty())
                    {
                        int slot = func.frameInfo.createSpillSlot(8);
                        vregSpill[interval->vreg] = slot;
                        i++;
                        continue;
                    }
                    
                    // 找到结束点最远的区间
                    auto spillIt = active.end() - 1;
                    auto spillInterval = spillIt->first;
                    int spillPhys = spillIt->second;
                    
                    // 检查溢出区间是否与当前区间重叠
                    bool overlaps = false;
                    for (auto& [currentStart, currentEnd] : interval->segments)
                    {
                        for (auto& [spillStart, spillEnd] : spillInterval->segments)
                        {
                            if (currentStart < spillEnd && currentEnd > spillStart)
                            {
                                overlaps = true;
                                break;
                            }
                        }
                        if (overlaps) break;
                    }
                    
                    if (overlaps && spillInterval->getEnd() > interval->getEnd())
                    {
                        // 执行split操作
                        // 在当前区间的起始位置分割溢出区间
                        int splitPos = interval->getStart();
                        
                        // 创建一个新的区间用于存储分割后的后半部分
                        Interval* newInterval = new Interval(*spillInterval);
                        newInterval->segments.clear();
                        
                        // 将溢出区间的区间段分割
                        auto it = spillInterval->segments.begin();
                        while (it != spillInterval->segments.end())
                        {
                            if (it->first < splitPos && it->second > splitPos)
                            {
                                // 分割这个区间段
                                int oldEnd = it->second;
                                it->second = splitPos;
                                // 将分割后的后半部分添加到新区间
                                newInterval->segments.emplace_back(splitPos, oldEnd);
                                ++it;
                            }
                            else if (it->first >= splitPos)
                            {
                                // 将整个区间段移动到新区间
                                newInterval->segments.push_back(*it);
                                it = spillInterval->segments.erase(it);
                            }
                            else
                            {
                                ++it;
                            }
                        }
                        
                        // 如果溢出区间没有区间段了，从active中移除
                        if (spillInterval->segments.empty())
                        {
                            active.erase(spillIt);
                            used.erase(spillPhys);
                        }
                        else
                        {
                            // 重新排序active列表
                            std::sort(active.begin(), active.end(), 
                                      [](auto& a, auto& b) { return a.first->getEnd() < b.first->getEnd(); });
                        }
                        
                        // 分配物理寄存器给当前区间
                        vregPhys[interval->vreg] = spillPhys;
                        used.insert(spillPhys);
                        active.emplace_back(interval, spillPhys);
                        std::sort(active.begin(), active.end(), 
                                  [](auto& a, auto& b) { return a.first->getEnd() < b.first->getEnd(); });
                        
                        // 将分割后的新区间添加到intervals列表末尾
                        intervals.push_back(newInterval);
                        i++;
                    }
                    else
                    {
                        // 无法分割或没有溢出区间，当前区间溢出
                        vregSpill[interval->vreg] = func.frameInfo.createSpillSlot(8);
                        i++;
                    }
                }
                else
                {
                    // 分配物理寄存器
                    vregPhys[interval->vreg] = phys;
                    used.insert(phys);
                    active.emplace_back(interval, phys);
                    std::sort(active.begin(), active.end(), [](auto& a, auto& b) { return a.first->getEnd() < b.first->getEnd(); });
                    i++;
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
            for (size_t idx = 0; idx < block->insts.size(); ++idx)
            {
                auto* inst = block->insts[idx];
                std::vector<BE::Register> uses, defs;
                BE::Targeting::g_adapter->enumUses(inst, uses);
                BE::Targeting::g_adapter->enumDefs(inst, defs);

                for (auto& u : uses)
                {
                    if (!u.isVreg) continue;
                    if (auto phys = getPhysReg(u))
                        BE::Targeting::g_adapter->replaceUse(inst, u, *phys);
                    else
                    {
                        int   fi     = getSpillSlot(u);
                        auto  scratch = getScratch(u);
                        if (fi >= 0 && scratch.rId != regInfo.zeroRegId())
                        {
                            auto it = block->insts.begin() + static_cast<std::deque<BE::MInstruction*>::difference_type>(idx);
                            BE::Targeting::g_adapter->insertReloadBefore(block, it, scratch, fi);
                            BE::Targeting::g_adapter->replaceUse(inst, u, scratch);
                            ++idx;
                        }
                    }
                }

                size_t insertedAfter = 0;
                for (auto& d : defs)
                {
                    if (!d.isVreg) continue;
                    if (auto phys = getPhysReg(d))
                    {
                        BE::Targeting::g_adapter->replaceDef(inst, d, *phys);
                    }
                    else
                    {
                        int   fi      = getSpillSlot(d);
                        auto  scratch = getScratch(d);
                        if (fi >= 0 && scratch.rId != regInfo.zeroRegId())
                        {
                            BE::Targeting::g_adapter->replaceDef(inst, d, scratch);
                            auto it = block->insts.begin() + static_cast<std::deque<BE::MInstruction*>::difference_type>(idx);
                            BE::Targeting::g_adapter->insertSpillAfter(block, it, scratch, fi);
                            ++insertedAfter;
                        }
                    }
                }

                if (insertedAfter > 0)
                    idx += insertedAfter;
            }
        }
    }
}  // namespace BE::RA
