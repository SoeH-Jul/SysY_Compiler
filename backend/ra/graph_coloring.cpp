#include <backend/ra/graph_coloring.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_instruction.h>
#include <backend/mir/m_block.h>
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
        // 冲突图节点
        struct Node
        {
            Register vreg;
            std::unordered_set<Node*> neighbors;
            int degree = 0;
            int color = -1;  // -1表示未着色
            bool spilled = false;
            int frameIndex = -1;
        };

        // 冲突图
        class ConflictGraph
        {
        public:
            std::unordered_map<int, Node*> nodes;  // 虚拟寄存器ID -> 节点

            ~ConflictGraph()
            {
                for (auto& [id, node] : nodes)
                    delete node;
            }

            // 添加节点
            Node* addNode(const Register& vreg)
            {
                if (nodes.find(vreg.rId) != nodes.end())
                    return nodes[vreg.rId];
                Node* node = new Node{ vreg, {}, 0, -1, false, -1 };
                nodes[vreg.rId] = node;
                return node;
            }

            // 添加边
            void addEdge(Node* a, Node* b)
            {
                if (a == b) return;
                if (a->neighbors.find(b) == a->neighbors.end())
                {
                    a->neighbors.insert(b);
                    a->degree++;
                    b->neighbors.insert(a);
                    b->degree++;
                }
            }

            // 移除节点（用于简化阶段）
            void removeNode(Node* node)
            {
                for (Node* neighbor : node->neighbors)
                {
                    neighbor->neighbors.erase(node);
                    neighbor->degree--;
                }
                nodes.erase(node->vreg.rId);
            }
        };

        // 活跃性分析结果
        struct LivenessInfo
        {
            std::map<Block*, std::unordered_set<int>> live_in;
            std::map<Block*, std::unordered_set<int>> live_out;
        };

        // 活跃性分析
        LivenessInfo analyzeLiveness(Function& func)
        {
            LivenessInfo info;
            BE::MIR::CFGBuilder builder(BE::Targeting::g_adapter);
            auto cfg = builder.buildCFGForFunction(&func);
            bool changed = true;

            // 初始化live_in和live_out为空
            for (auto& [id, block] : func.blocks)
            {
                info.live_in[block] = std::unordered_set<int>();
                info.live_out[block] = std::unordered_set<int>();
            }

            while (changed)
            {
                changed = false;
                
                // 按逆序遍历基本块
                for (auto it = func.blocks.rbegin(); it != func.blocks.rend(); ++it)
                {
                    auto& [id, block] = *it;
                    std::unordered_set<int> old_in = info.live_in[block];
                    std::unordered_set<int> old_out = info.live_out[block];

                    // live_out[B] = ∪ live_in[S] for S in succ[B]
                    std::unordered_set<int> new_out;
                    // 使用CFG的graph_id来获取后继块
                    auto it_block = cfg->blocks.find(block->blockId);
                    if (it_block != cfg->blocks.end() && block->blockId < cfg->graph_id.size())
                    {
                        auto& succ_ids = cfg->graph_id[block->blockId];
                        for (uint32_t succ_id : succ_ids)
                        {
                            auto it_succ = cfg->blocks.find(succ_id);
                            if (it_succ != cfg->blocks.end())
                            {
                                Block* succ = it_succ->second;
                                auto it_live_in = info.live_in.find(succ);
                                if (it_live_in != info.live_in.end())
                                {
                                    for (int reg : it_live_in->second)
                                        new_out.insert(reg);
                                }
                            }
                        }
                    }

                    // live_in[B] = use[B] ∪ (live_out[B] - def[B])
                    std::unordered_set<int> use, def;
                    
                    // 收集当前块的use和def
                    for (auto inst : block->insts)
                    {
                        std::vector<Register> uses, defs;
                        BE::Targeting::g_adapter->enumUses(inst, uses);
                        BE::Targeting::g_adapter->enumDefs(inst, defs);
                        
                        for (auto& reg : uses)
                            if (reg.isVreg)
                                use.insert(reg.rId);
                        for (auto& reg : defs)
                            if (reg.isVreg)
                                def.insert(reg.rId);
                    }

                    std::unordered_set<int> new_in = use;
                    for (int reg : new_out)
                        if (def.find(reg) == def.end())
                            new_in.insert(reg);

                    // 更新live_in和live_out
                    if (new_in != old_in || new_out != old_out)
                    {
                        info.live_in[block] = new_in;
                        info.live_out[block] = new_out;
                        changed = true;
                    }
                }
            }

            delete cfg;
            return info;
        }

        // 构建冲突图
        ConflictGraph buildConflictGraph(Function& func, const LivenessInfo& liveness)
        {
            ConflictGraph graph;
            
            // 为每个虚拟寄存器创建节点
            for (auto& [id, block] : func.blocks)
            {
                for (auto inst : block->insts)
                {
                    std::vector<Register> uses, defs;
                    BE::Targeting::g_adapter->enumUses(inst, uses);
                    BE::Targeting::g_adapter->enumDefs(inst, defs);
                    
                    for (auto& reg : uses)
                        if (reg.isVreg)
                            graph.addNode(reg);
                    for (auto& reg : defs)
                        if (reg.isVreg)
                            graph.addNode(reg);
                }
            }

            // 分析每条指令，构建冲突边
            for (auto& [id, block] : func.blocks)
            {
                auto it_out = liveness.live_out.find(block);
                std::unordered_set<int> live;
                if (it_out != liveness.live_out.end())
                    live = it_out->second;
                
                // 逆序遍历指令
                for (auto it = block->insts.rbegin(); it != block->insts.rend(); ++it)
                {
                    auto inst = *it;
                    std::vector<Register> uses, defs;
                    BE::Targeting::g_adapter->enumUses(inst, uses);
                    BE::Targeting::g_adapter->enumDefs(inst, defs);
                    
                    // 处理定义的寄存器
                    for (auto& def_reg : defs)
                    {
                        if (def_reg.isVreg)
                        {
                            Node* def_node = graph.nodes[def_reg.rId];
                            
                            // 与所有当前活跃的寄存器冲突
                            for (int live_reg_id : live)
                            {
                                if (live_reg_id != def_reg.rId)
                                {
                                    Node* live_node = graph.nodes[live_reg_id];
                                    graph.addEdge(def_node, live_node);
                                }
                            }
                            
                            // 定义的寄存器不再活跃
                            live.erase(def_reg.rId);
                        }
                    }
                    
                    // 处理使用的寄存器
                    for (auto& use_reg : uses)
                    {
                        if (use_reg.isVreg)
                        {
                            live.insert(use_reg.rId);
                        }
                    }
                }
            }

            return graph;
        }

        // 图着色算法
        void colorGraph(ConflictGraph& graph, const BE::Targeting::TargetRegInfo& regInfo, bool isFloat)
        {
            // 获取可用物理寄存器
            const std::vector<int>& regs = isFloat ? regInfo.floatRegs() : regInfo.intRegs();
            const std::vector<int>& reserved = regInfo.reservedRegs();
            
            // 过滤掉保留寄存器
            std::vector<int> available_regs;
            for (int reg_id : regs)
            {
                bool is_reserved = false;
                for (int res_id : reserved)
                {
                    if (reg_id == res_id)
                    {
                        is_reserved = true;
                        break;
                    }
                }
                if (!is_reserved)
                    available_regs.push_back(reg_id);
            }
            
            int K = available_regs.size();  // 可用物理寄存器数量
            
            // 简化阶段
            std::stack<Node*> stack;
            ConflictGraph original_graph = graph;  // 保存原始图
            
            while (!graph.nodes.empty())
            {
                // 查找度数小于K的节点
                Node* node_to_remove = nullptr;
                for (auto& [id, node] : graph.nodes)
                {
                    if (node->degree < K)
                    {
                        node_to_remove = node;
                        break;
                    }
                }
                
                if (node_to_remove == nullptr)
                {
                    // 没有度数小于K的节点，选择一个节点溢出
                    auto it = graph.nodes.begin();
                    node_to_remove = it->second;
                    node_to_remove->spilled = true;
                }
                
                // 移除节点并压入栈
                stack.push(node_to_remove);
                graph.removeNode(node_to_remove);
            }
            
            // 着色阶段
            graph = original_graph;
            while (!stack.empty())
            {
                Node* node = stack.top();
                stack.pop();
                
                if (node->spilled)
                    continue;
                
                // 收集邻居使用的颜色
                std::unordered_set<int> used_colors;
                for (Node* neighbor : node->neighbors)
                {
                    if (neighbor->color != -1)
                        used_colors.insert(neighbor->color);
                }
                
                // 分配一个可用的颜色
                int color = -1;
                for (int i = 0; i < available_regs.size(); i++)
                {
                    if (used_colors.find(i) == used_colors.end())
                    {
                        color = i;
                        break;
                    }
                }
                
                if (color != -1)
                {
                    node->color = color;
                    // 更新虚拟寄存器为物理寄存器
                    node->vreg = Register(available_regs[color], node->vreg.dt, false);
                }
                else
                {
                    // 无法分配颜色，标记为溢出
                    node->spilled = true;
                }
            }
        }

        // 处理溢出的寄存器
        void processSpilledRegisters(Function& func, const ConflictGraph& graph)
        {
            // 为溢出的寄存器创建栈槽
            std::unordered_map<int, int> spillSlots;
            for (auto& [id, node] : graph.nodes)
            {
                if (node->spilled && node->frameIndex == -1)
                {
                    // 创建栈槽，假设每个寄存器占用8字节
                    int slot = func.frameInfo.createSpillSlot(8);
                    node->frameIndex = slot;
                    spillSlots[id] = slot;
                }
            }
        }
        
        // 重写MIR，将虚拟寄存器替换为物理寄存器
        void rewriteMIR(Function& func, const ConflictGraph& graph, const BE::Targeting::TargetRegInfo& regInfo)
        {
            // 获取临时寄存器用于处理溢出
            int spillTmpInt = -1;
            int spillTmpFloat = -1;
            
            // 获取可用的整数临时寄存器
            const std::vector<int>& intRegs = regInfo.intRegs();
            const std::vector<int>& reservedRegs = regInfo.reservedRegs();
            if (!intRegs.empty()) {
                // 找一个未保留的寄存器作为临时寄存器
                for (int reg : intRegs) {
                    bool isReserved = false;
                    for (int res : reservedRegs) {
                        if (reg == res) {
                            isReserved = true;
                            break;
                        }
                    }
                    if (!isReserved) {
                        spillTmpInt = reg;
                        break;
                    }
                }
            }
            
            // 获取可用的浮点临时寄存器
            const std::vector<int>& floatRegs = regInfo.floatRegs();
            if (!floatRegs.empty()) {
                // 找一个未保留的寄存器作为临时寄存器
                for (int reg : floatRegs) {
                    bool isReserved = false;
                    for (int res : reservedRegs) {
                        if (reg == res) {
                            isReserved = true;
                            break;
                        }
                    }
                    if (!isReserved) {
                        spillTmpFloat = reg;
                        break;
                    }
                }
            }
            
            // 获取临时寄存器的辅助函数
            auto getScratch = [&](const Register& vr) -> Register {
                if (vr.dt && vr.dt->dt == BE::DataType::Type::FLOAT && spillTmpFloat >= 0) {
                    return Register(spillTmpFloat, vr.dt, false);
                }
                if (vr.dt && vr.dt->dt == BE::DataType::Type::INT && spillTmpInt >= 0) {
                    return Register(spillTmpInt, vr.dt, false);
                }
                return Register(regInfo.zeroRegId(), vr.dt, false);
            };
            
            for (auto& [id, block] : func.blocks)
            {
                for (auto it = block->insts.begin(); it != block->insts.end(); ++it)
                {
                    auto inst = *it;
                    std::vector<Register> uses, defs;
                    BE::Targeting::g_adapter->enumUses(inst, uses);
                    BE::Targeting::g_adapter->enumDefs(inst, defs);
                    
                    // 替换使用的寄存器
                    for (auto& use_reg : uses)
                    {
                        if (use_reg.isVreg)
                        {
                            auto it_node = graph.nodes.find(use_reg.rId);
                            if (it_node != graph.nodes.end()) {
                                if (!it_node->second->spilled) {
                                    BE::Targeting::g_adapter->replaceUse(inst, use_reg, it_node->second->vreg);
                                } else {
                                    // 处理溢出的寄存器：在指令前插入reload
                                    int fi = it_node->second->frameIndex;
                                    Register scratch = getScratch(use_reg);
                                    if (fi >= 0 && scratch.rId != regInfo.zeroRegId()) {
                                        BE::Targeting::g_adapter->insertReloadBefore(block, it, scratch, fi);
                                        BE::Targeting::g_adapter->replaceUse(inst, use_reg, scratch);
                                    }
                                }
                            }
                        }
                    }
                    
                    // 替换定义的寄存器
                    for (auto& def_reg : defs)
                    {
                        if (def_reg.isVreg)
                        {
                            auto it_node = graph.nodes.find(def_reg.rId);
                            if (it_node != graph.nodes.end()) {
                                if (!it_node->second->spilled) {
                                    BE::Targeting::g_adapter->replaceDef(inst, def_reg, it_node->second->vreg);
                                } else {
                                    // 处理溢出的寄存器：在指令后插入spill
                                    int fi = it_node->second->frameIndex;
                                    Register scratch = getScratch(def_reg);
                                    if (fi >= 0 && scratch.rId != regInfo.zeroRegId()) {
                                        BE::Targeting::g_adapter->replaceDef(inst, def_reg, scratch);
                                        BE::Targeting::g_adapter->insertSpillAfter(block, it, scratch, fi);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    void GraphColoringRA::allocateFunction(BE::Function& func, const BE::Targeting::TargetRegInfo& regInfo)
    {
        // 活跃性分析
        auto liveness = analyzeLiveness(func);
        
        // 分别处理整数和浮点寄存器
        ConflictGraph int_graph = buildConflictGraph(func, liveness);
        ConflictGraph float_graph = buildConflictGraph(func, liveness);
        
        // 过滤出整数和浮点节点
        ConflictGraph filtered_int_graph;
        ConflictGraph filtered_float_graph;
        
        for (auto& [id, node] : int_graph.nodes)
        {
            if (node->vreg.dt && node->vreg.dt->dt == BE::DataType::Type::INT)
                filtered_int_graph.nodes[id] = node;
        }
        
        for (auto& [id, node] : float_graph.nodes)
        {
            if (node->vreg.dt && node->vreg.dt->dt == BE::DataType::Type::FLOAT)
                filtered_float_graph.nodes[id] = node;
        }
        
        // 图着色
        colorGraph(filtered_int_graph, regInfo, false);
        colorGraph(filtered_float_graph, regInfo, true);
        
        // 合并着色结果
        ConflictGraph final_graph;
        for (auto& [id, node] : filtered_int_graph.nodes)
            final_graph.nodes[id] = node;
        for (auto& [id, node] : filtered_float_graph.nodes)
            final_graph.nodes[id] = node;
        
        // 处理溢出的寄存器
        processSpilledRegisters(func, final_graph);
        
        // 重写MIR
        rewriteMIR(func, final_graph, regInfo);
    }
}