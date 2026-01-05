#include <backend/ra/graph_coloring.h>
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
#include <unordered_set>
#include <vector>
#include <stack>
#include <algorithm>
#include <queue>

namespace BE::RA
{
    namespace
    {
        struct Node
        {
            Register vreg;
            std::unordered_set<Node*> neighbors;
            int degree = 0;
            int color = -1; 
            bool spilled = false;
            int frameIndex = -1;
            bool crossesCall = false; // 是否跨越函数调用
        };

        class ConflictGraph
        {
        public:
            std::unordered_map<int, Node*> nodes; 

            ~ConflictGraph() {
                for (auto& [id, node] : nodes) delete node;
            }

            Node* addNode(const Register& vreg) {
                if (nodes.find(vreg.rId) == nodes.end()) {
                    Node* node = new Node();
                    node->vreg = vreg;
                    nodes[vreg.rId] = node;
                }
                return nodes[vreg.rId];
            }

            void addEdge(const Register& r1, const Register& r2) {
                if (r1.rId == r2.rId) return;
                Node* u = addNode(r1);
                Node* v = addNode(r2);
                if (u->neighbors.find(v) == u->neighbors.end()) {
                    u->neighbors.insert(v);
                    v->neighbors.insert(u);
                    u->degree++;
                    v->degree++;
                }
            }
        };

        // 活跃性分析辅助函数
        struct LivenessInfo {
            std::map<BE::Block*, std::set<Register>> IN, OUT;
        };

        LivenessInfo analyzeLiveness(BE::Function& func) {
            LivenessInfo info;
            std::map<BE::Block*, std::set<Register>> USE, DEF;
            for (auto& [bid, block] : func.blocks) {
                for (auto& inst : block->insts) {
                    std::vector<Register> u_list, d_list;
                    BE::Targeting::g_adapter->enumUses(inst, u_list);
                    BE::Targeting::g_adapter->enumDefs(inst, d_list);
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
                    std::set<Register> newOUT;
                    if (cfg && block->blockId < cfg->graph_id.size()) {
                        for (uint32_t to : cfg->graph_id[block->blockId]) {
                            if (cfg->blocks.count(to)) {
                                auto& nextIN = info.IN[cfg->blocks[to]];
                                newOUT.insert(nextIN.begin(), nextIN.end());
                            }
                        }
                    }
                    std::set<Register> newIN = USE[block];
                    for (auto& r : newOUT) if (!DEF[block].count(r)) newIN.insert(r);
                    if (newIN != info.IN[block] || newOUT != info.OUT[block]) {
                        info.IN[block] = std::move(newIN);
                        info.OUT[block] = std::move(newOUT);
                        changed = true;
                    }
                }
            }
            delete cfg;
            return info;
        }
    }

    void GraphColoringRA::allocateFunction(BE::Function& func, const BE::Targeting::TargetRegInfo& regInfo)
    {
        auto liveness = analyzeLiveness(func);
        ConflictGraph graph;
        std::set<int> callInstIds;
        int global_idx = 0;

        // 1. 构建冲突图并标记跨调用节点
        for (auto& [bid, block] : func.blocks) {
            std::set<Register> live = liveness.OUT[block];
            for (auto it = block->insts.rbegin(); it != block->insts.rend(); ++it, ++global_idx) {
                if (BE::Targeting::g_adapter->isCall(*it)) {
                    for (const auto& r : live) graph.addNode(r)->crossesCall = true;
                }
                std::vector<Register> defs, uses;
                BE::Targeting::g_adapter->enumDefs(*it, defs);
                BE::Targeting::g_adapter->enumUses(*it, uses);
                for (auto& d : defs) if (d.isVreg) {
                    for (auto& l : live) graph.addEdge(d, l);
                    live.erase(d);
                }
                for (auto& u : uses) if (u.isVreg) live.insert(u);
            }
        }

        // 2. 预留 Scratch 寄存器（防止溢出冲突）
        auto allInt = regInfo.intRegs();
        auto allFloat = regInfo.floatRegs();
        std::set<int> reserved(regInfo.reservedRegs().begin(), regInfo.reservedRegs().end());
        
        std::vector<int> poolI, poolF, scratchI, scratchF;
        auto sortPool = [&](std::vector<int>& raw, std::vector<int>& p, std::vector<int>& s) {
            for (int r : raw) {
                if (reserved.count(r)) continue;
                p.push_back(r);
            }
            for (int i = 0; i < 3 && !p.empty(); ++i) {
                s.push_back(p.back()); p.pop_back();
            }
        };
        sortPool(allInt, poolI, scratchI);
        sortPool(allFloat, poolF, scratchF);

        // 3. 启发式图着色（考虑调用约定）
        std::set<int> calleeI(regInfo.calleeSavedIntRegs().begin(), regInfo.calleeSavedIntRegs().end());
        std::set<int> calleeF(regInfo.calleeSavedFloatRegs().begin(), regInfo.calleeSavedFloatRegs().end());

        auto colorNodes = [&](bool isFloat) {
            std::vector<Node*> stack;
            std::set<Node*> processed;
            auto& pool = isFloat ? poolF : poolI;
            auto& cSet = isFloat ? calleeF : calleeI;

            for (auto& [id, n] : graph.nodes) {
                bool nF = n->vreg.dt && n->vreg.dt->dt == BE::DataType::Type::FLOAT;
                if (nF == isFloat) stack.push_back(n);
            }

            while (!stack.empty()) {
                Node* n = stack.back(); stack.pop_back();
                std::set<int> usedColors;
                for (auto* neighbor : n->neighbors) if (neighbor->color != -1) usedColors.insert(neighbor->color);

                int chosen = -1;
                if (n->crossesCall) {
                    // 跨调用：必须选 Callee-saved
                    for (int r : pool) if (cSet.count(r) && !usedColors.count(r)) { chosen = r; break; }
                } else {
                    // 不跨调用：优先选 Caller-saved
                    for (int r : pool) if (!cSet.count(r) && !usedColors.count(r)) { chosen = r; break; }
                    if (chosen == -1) 
                        for (int r : pool) if (cSet.count(r) && !usedColors.count(r)) { chosen = r; break; }
                }

                if (chosen != -1) n->color = chosen;
                else {
                    n->spilled = true;
                    n->frameIndex = func.frameInfo.createSpillSlot(8);
                }
            }
        };

        colorNodes(false); colorNodes(true);

        // 4. 重写 MIR
        for (auto& [bid, block] : func.blocks) {
            for (size_t i = 0; i < block->insts.size(); ++i) {
                auto* inst = block->insts[i];
                std::vector<Register> uses, defs;
                BE::Targeting::g_adapter->enumUses(inst, uses);
                BE::Targeting::g_adapter->enumDefs(inst, defs);

                int curIdx = 0;
                for (auto& u : uses) if (u.isVreg) {
                    Node* n = graph.nodes[u.rId];
                    if (!n->spilled) {
                        BE::Targeting::g_adapter->replaceUse(inst, u, Register(n->color, u.dt, false));
                    } else {
                        bool isF = u.dt && u.dt->dt == BE::DataType::Type::FLOAT;
                        int pr = isF ? scratchF[curIdx++] : scratchI[curIdx++];
                        Register tmp(pr, u.dt, false);
                        BE::Targeting::g_adapter->insertReloadBefore(block, block->insts.begin() + i, tmp, n->frameIndex);
                        BE::Targeting::g_adapter->replaceUse(inst, u, tmp);
                        i++;
                    }
                }

                curIdx = 0; size_t insA = 0;
                for (auto& d : defs) if (d.isVreg) {
                    Node* n = graph.nodes[d.rId];
                    if (!n->spilled) {
                        BE::Targeting::g_adapter->replaceDef(inst, d, Register(n->color, d.dt, false));
                    } else {
                        bool isF = d.dt && d.dt->dt == BE::DataType::Type::FLOAT;
                        int pr = isF ? scratchF[curIdx++] : scratchI[curIdx++];
                        Register tmp(pr, d.dt, false);
                        BE::Targeting::g_adapter->replaceDef(inst, d, tmp);
                        BE::Targeting::g_adapter->insertSpillAfter(block, block->insts.begin() + i, tmp, n->frameIndex);
                        insA++;
                    }
                }
                i += insA;
            }
        }
    }
}