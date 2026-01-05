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
    namespace
    {
        struct Interval
        {
            BE::Register vreg;
            std::vector<std::pair<int, int>> segments; 
            bool crossesCall = false;

            void addRange(int start, int end) {
                if (start >= end) return;
                segments.emplace_back(start, end);
                std::sort(segments.begin(), segments.end());
                std::vector<std::pair<int, int>> merged;
                for (auto& seg : segments) {
                    if (merged.empty() || seg.first > merged.back().second) {
                        merged.push_back(seg);
                    } else {
                        merged.back().second = std::max(merged.back().second, seg.second);
                    }
                }
                segments = std::move(merged);
            }

            void include(int pos) { addRange(pos, pos + 1); }
            int getStart() const { return segments.empty() ? std::numeric_limits<int>::max() : segments.front().first; }
            int getEnd() const { return segments.empty() ? -1 : segments.back().second; }
        };

        struct IntervalOrder {
            bool operator()(const Interval* a, const Interval* b) const {
                if (a->getStart() != b->getStart()) return a->getStart() < b->getStart();
                return a->vreg.rId < b->vreg.rId;
            }
        };
    }

    static std::vector<int> buildAllocatableInt(const BE::Targeting::TargetRegInfo& ri) {
        std::set<int> reserved(ri.reservedRegs().begin(), ri.reservedRegs().end());
        std::vector<int> regs;
        for (int r : ri.intRegs()) if (!reserved.count(r)) regs.push_back(r);
        return regs;
    }

    static std::vector<int> buildAllocatableFloat(const BE::Targeting::TargetRegInfo& ri) {
        std::set<int> reserved(ri.reservedRegs().begin(), ri.reservedRegs().end());
        std::vector<int> regs;
        for (int r : ri.floatRegs()) if (!reserved.count(r)) regs.push_back(r);
        return regs;
    }

    void LinearScanRA::allocateFunction(BE::Function& func, const BE::Targeting::TargetRegInfo& regInfo)
    {
        ASSERT(BE::Targeting::g_adapter && "TargetInstrAdapter is not set");

        std::map<BE::Block*, std::pair<int, int>> blockRange;
        std::vector<std::pair<BE::Block*, std::deque<BE::MInstruction*>::iterator>> id2iter;
        std::set<int> callPoints;
        int ins_id = 0;

        for (auto& [bid, block] : func.blocks) {
            int start = ins_id;
            for (auto it = block->insts.begin(); it != block->insts.end(); ++it, ++ins_id) {
                id2iter.emplace_back(block, it);
                if (BE::Targeting::g_adapter->isCall(*it)) callPoints.insert(ins_id);
            }
            blockRange[block] = {start, ins_id};
        }

        // 1. 活跃性分析 (解决跨块活跃问题)
        std::map<BE::Block*, std::set<BE::Register>> USE, DEF, IN, OUT;
        for (auto& [bid, block] : func.blocks) {
            for (auto it = block->insts.begin(); it != block->insts.end(); ++it) {
                std::vector<BE::Register> u_list, d_list;
                BE::Targeting::g_adapter->enumUses(*it, u_list);
                BE::Targeting::g_adapter->enumDefs(*it, d_list);
                for (auto& u : u_list) if (u.isVreg && !DEF[block].count(u)) USE[block].insert(u);
                for (auto& d : d_list) if (d.isVreg) DEF[block].insert(d);
            }
        }

        BE::MIR::CFGBuilder builder(BE::Targeting::g_adapter);
        auto* cfg = builder.buildCFGForFunction(&func);
        bool changed = true;
        while (changed) {
            changed = false;
            for (auto it = func.blocks.rbegin(); it != func.blocks.rend(); ++it) {
                BE::Block* block = it->second;
                std::set<BE::Register> newOUT;
                if (cfg && block->blockId < cfg->graph_id.size()) {
                    for (uint32_t to_id : cfg->graph_id[block->blockId]) {
                        if (cfg->blocks.count(to_id)) {
                            auto& next_in = IN[cfg->blocks[to_id]];
                            newOUT.insert(next_in.begin(), next_in.end());
                        }
                    }
                }
                std::set<BE::Register> newIN = USE[block];
                for (auto& r : newOUT) if (!DEF[block].count(r)) newIN.insert(r);
                if (newIN != IN[block] || newOUT != OUT[block]) {
                    IN[block] = std::move(newIN);
                    OUT[block] = std::move(newOUT);
                    changed = true;
                }
            }
        }

        // 2. 构建连续活跃区间
        std::map<BE::Register, Interval> intIntervals, floatIntervals;
        auto isFloat = [](const BE::Register& r) { return r.dt && r.dt->dt == BE::DataType::Type::FLOAT; };

        for (auto& [bid, block] : func.blocks) {
            int bStart = blockRange[block].first;
            int bEnd = blockRange[block].second;
            
            std::set<BE::Register> live;
            std::map<BE::Register, int> liveEnd;

            for (auto& reg : OUT[block]) {
                live.insert(reg);
                liveEnd[reg] = bEnd;
            }

            for (int i = bEnd - 1; i >= bStart; --i) {
                auto* inst = *id2iter[i].second;
                std::vector<BE::Register> defs, uses;
                BE::Targeting::g_adapter->enumDefs(inst, defs);
                BE::Targeting::g_adapter->enumUses(inst, uses);

                for (auto& d : defs) {
                    if (!d.isVreg) continue;
                    auto& iv = isFloat(d) ? floatIntervals[d] : intIntervals[d];
                    iv.vreg = d;
                    if (live.count(d)) {
                        iv.addRange(i, liveEnd[d]);
                        live.erase(d);
                    } else {
                        iv.addRange(i, i + 1);
                    }
                }

                for (auto& u : uses) {
                    if (!u.isVreg) continue;
                    if (!live.count(u)) {
                        live.insert(u);
                        liveEnd[u] = i + 1;
                    }
                }
            }

            for (auto& r : live) {
                auto& iv = isFloat(r) ? floatIntervals[r] : intIntervals[r];
                iv.vreg = r;
                iv.addRange(bStart, liveEnd[r]);
            }
        }

        auto finalize = [&](std::map<BE::Register, Interval>& table) {
            std::vector<Interval*> list;
            for (auto& [reg, interval] : table) {
                for (int cp : callPoints) {
                    for (auto& seg : interval.segments) {
                        if (cp >= seg.first && cp < seg.second) { interval.crossesCall = true; break; }
                    }
                    if (interval.crossesCall) break;
                }
                list.push_back(&interval);
            }
            std::sort(list.begin(), list.end(), IntervalOrder());
            return list;
        };

        // 2.5. 标记参数虚拟寄存器为"必须保持活跃" - 已注释，因为这可能导致寄存器压力过大
        // 参数虚拟寄存器应该在整个函数范围内都被认为是活跃的，
        // 以防止多个参数被分配到同一个物理寄存器（即使它们的实际使用不重叠）。
        /*
        std::set<BE::Register> paramVRegs(func.params.begin(), func.params.end());
        for (auto& vreg : paramVRegs) {
            bool isFloat = (vreg.dt && vreg.dt->dt == BE::DataType::Type::FLOAT);
            auto& intervalMap = isFloat ? floatIntervals : intIntervals;
            if (intervalMap.count(vreg)) {
                Interval& iv = intervalMap[vreg];
                if (!iv.segments.empty()) {
                    // Extend from first definition to end of function
                    int firstDef = iv.segments.front().first;
                    iv.segments.clear();
                    iv.addRange(firstDef, ins_id);
                }
            }
        }
        */

        auto intList = finalize(intIntervals);
        auto floatList = finalize(floatIntervals);

        // 3. 分离分配池与 Scratch 池 (预留各 3 个)
        auto allIntRegs = buildAllocatableInt(regInfo);
        auto allFloatRegs = buildAllocatableFloat(regInfo);
        std::vector<int> scratchInt, scratchFloat;
        for (int i = 0; i < 3 && !allIntRegs.empty(); ++i) { scratchInt.push_back(allIntRegs.back()); allIntRegs.pop_back(); }
        for (int i = 0; i < 3 && !allFloatRegs.empty(); ++i) { scratchFloat.push_back(allFloatRegs.back()); allFloatRegs.pop_back(); }

        std::set<int> calleeInt(regInfo.calleeSavedIntRegs().begin(), regInfo.calleeSavedIntRegs().end());
        std::set<int> calleeFloat(regInfo.calleeSavedFloatRegs().begin(), regInfo.calleeSavedFloatRegs().end());
        std::map<BE::Register, int> vregPhys, vregSpill;

        // 4. 严格线性扫描 (跨调用强制 Callee-saved)
        auto scan = [&](std::vector<Interval*>& ivs, std::vector<int>& pool, const std::set<int>& cS) {
            std::vector<std::pair<Interval*, int>> active;
            std::set<int> used;
            for (auto* iv : ivs) {
                // FIX: Use strict < instead of <= to avoid conflict at boundary.
                // If interval A ends at point i and interval B starts at i, they overlap
                // at i (A is still being read while B is being defined in the same instruction).
                active.erase(std::remove_if(active.begin(), active.end(), [&](const auto& a) {
                    if (a.first->getEnd() < iv->getStart()) { used.erase(a.second); return true; } return false;
                }), active.end());

                int phys = -1;
                if (iv->crossesCall) {
                    for (int r : pool) if (cS.count(r) && !used.count(r)) { phys = r; break; }
                } else {
                    for (int r : pool) if (!cS.count(r) && !used.count(r)) { phys = r; break; }
                    if (phys == -1) for (int r : pool) if (cS.count(r) && !used.count(r)) { phys = r; break; }
                }

                if (phys != -1) {
                    vregPhys[iv->vreg] = phys; used.insert(phys); active.push_back({iv, phys});
                } else {
                    vregSpill[iv->vreg] = func.frameInfo.createSpillSlot(8);
                }
            }
        };

        scan(intList, allIntRegs, calleeInt);
        scan(floatList, allFloatRegs, calleeFloat);

        // 5. 重写 MIR (多 Scratch 寄存器分步处理)
        for (auto& [bid, block] : func.blocks) {
            for (size_t i = 0; i < block->insts.size(); ++i) {
                auto* inst = block->insts[i];
                std::vector<BE::Register> uses, defs;
                BE::Targeting::g_adapter->enumUses(inst, uses);
                BE::Targeting::g_adapter->enumDefs(inst, defs);

                int uS = 0;
                for (auto& u : uses) if (u.isVreg) {
                    if (vregPhys.count(u)) {
                        BE::Targeting::g_adapter->replaceUse(inst, u, BE::Register(vregPhys[u], u.dt, false));
                    } else {
                        int pr = isFloat(u) ? scratchFloat[uS++] : scratchInt[uS++];
                        BE::Register scratch(pr, u.dt, false);
                        BE::Targeting::g_adapter->insertReloadBefore(block, block->insts.begin() + i, scratch, vregSpill[u]);
                        BE::Targeting::g_adapter->replaceUse(inst, u, scratch);
                        i++;
                    }
                }

                int dS = 0; size_t insA = 0;
                for (auto& d : defs) if (d.isVreg) {
                    if (vregPhys.count(d)) {
                        BE::Targeting::g_adapter->replaceDef(inst, d, BE::Register(vregPhys[d], d.dt, false));
                    } else {
                        int pr = isFloat(d) ? scratchFloat[dS++] : scratchInt[dS++];
                        BE::Register scratch(pr, d.dt, false);
                        BE::Targeting::g_adapter->replaceDef(inst, d, scratch);
                        BE::Targeting::g_adapter->insertSpillAfter(block, block->insts.begin() + i, scratch, vregSpill[d]);
                        insA++;
                    }
                }
                i += insA;
            }
        }
        delete cfg;
    }
}