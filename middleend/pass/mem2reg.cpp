#include <middleend/pass/mem2reg.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/dominfo.h>
#include <middleend/module/ir_module.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <functional>
#include <deque>
#include <queue>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace ME
{
    namespace
    {
        // mem2reg 针对每个 alloca 的状态记录
        struct VarInfo
        {
            AllocaInst*   allocaInst = nullptr;
            size_t        ptrReg     = 0;
            DataType      type       = DataType::UNK;
            Block*        parentBlk  = nullptr;
            size_t        parentId   = 0;
            bool          promotable = true;   // 指针未被当作普通值使用则可提升
            bool          hasStore   = false;  // 是否有写入
            bool          hasLoad    = false;   // 是否有读取
            std::set<int> defBlocks;           // 发生 store 的基本块集合
        };

        using ReplacementMap = std::unordered_map<size_t, Operand*>;

        // 未定义路径进入 phi 时，用类型对应的零值补齐
        Operand* getDefaultValue(DataType type)
        {
            switch (type)
            {
                case DataType::F32:
                case DataType::DOUBLE:
                    return getImmeF32Operand(0.0f);
                case DataType::I32:
                case DataType::I1:
                case DataType::I8:
                case DataType::I64:
                case DataType::PTR:
                default:
                    return getImmeI32Operand(0);
            }
        }

        // 扫描每个块的终结指令，构建前驱列表
        std::unordered_map<int, std::vector<size_t>> buildPredMap(Function& function)
        {
            std::unordered_map<int, std::vector<size_t>> preds;

            for (auto& [blockId, block] : function.blocks)
            {
                if (!block || block->insts.empty()) continue;

                // 末尾指令应为 terminator，根据跳转目标写入 preds
                Instruction* terminator = block->insts.back();
                switch (terminator->opcode)
                {
                    case Operator::BR_COND:
                    {
                        auto* br = static_cast<BrCondInst*>(terminator);
                        if (br->trueTar && br->trueTar->getType() == OperandType::LABEL)
                        {
                            auto* label = static_cast<LabelOperand*>(br->trueTar);
                            preds[static_cast<int>(label->lnum)].push_back(blockId);
                        }
                        if (br->falseTar && br->falseTar->getType() == OperandType::LABEL)
                        {
                            auto* label = static_cast<LabelOperand*>(br->falseTar);
                            preds[static_cast<int>(label->lnum)].push_back(blockId);
                        }
                        break;
                    }
                    case Operator::BR_UNCOND:
                    {
                        auto* br = static_cast<BrUncondInst*>(terminator);
                        if (br->target && br->target->getType() == OperandType::LABEL)
                        {
                            auto* label = static_cast<LabelOperand*>(br->target);
                            preds[static_cast<int>(label->lnum)].push_back(blockId);
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

            return preds;
        }

        // 对缺失的 phi 入参进行补全，保证每条前驱边都有值
        void ensurePhiIncoming(Function& function, std::vector<VarInfo>& vars,
            std::unordered_map<int, std::unordered_map<size_t, PhiInst*>>& blockPhi)
        {
            auto predsMap = buildPredMap(function);

            for (auto& [blockId, phiMap] : blockPhi)
            {
                auto predIt = predsMap.find(blockId);
                if (predIt == predsMap.end()) continue;
                auto& preds = predIt->second;

                for (auto& [varIdx, phi] : phiMap)
                {
                    if (!vars[varIdx].promotable) continue;
                    for (size_t predId : preds)
                    {
                        Operand* label = getLabelOperand(predId);  // 前驱边标识
                        if (phi->incomingVals.count(label)) continue;
                        phi->addIncoming(getDefaultValue(vars[varIdx].type), label);
                    }
                }
            }
        }

        // phi 必须在块首，且放在已有 phi 之后
        void insertPhiAtBlockBegin(Block& block, PhiInst* phi)
        {
            auto insertPos = block.insts.begin();
            while (insertPos != block.insts.end() && (*insertPos)->opcode == Operator::PHI) ++insertPos;
            block.insts.insert(insertPos, phi);
        }

        // 遍历指令中“使用到的操作数”（不包含定义结果）
        template <typename Callback>
        void forEachOperandUse(Instruction* inst, Callback&& cb)
        {
            switch (inst->opcode)
            {
                case Operator::LOAD:
                {
                    auto* load = static_cast<LoadInst*>(inst);
                    cb(load->ptr);
                    break;
                }
                case Operator::STORE:
                {
                    auto* store = static_cast<StoreInst*>(inst);
                    // store 使用 value 和 ptr
                    cb(store->val);
                    cb(store->ptr);
                    break;
                }
                case Operator::ADD:
                case Operator::SUB:
                case Operator::MUL:
                case Operator::DIV:
                case Operator::FADD:
                case Operator::FSUB:
                case Operator::FMUL:
                case Operator::FDIV:
                case Operator::MOD:
                case Operator::BITXOR:
                case Operator::BITAND:
                case Operator::SHL:
                case Operator::ASHR:
                case Operator::LSHR:
                {
                    auto* arith = static_cast<ArithmeticInst*>(inst);
                    cb(arith->lhs);
                    cb(arith->rhs);
                    break;
                }
                case Operator::ICMP:
                {
                    auto* icmp = static_cast<IcmpInst*>(inst);
                    cb(icmp->lhs);
                    cb(icmp->rhs);
                    break;
                }
                case Operator::FCMP:
                {
                    auto* fcmp = static_cast<FcmpInst*>(inst);
                    cb(fcmp->lhs);
                    cb(fcmp->rhs);
                    break;
                }
                case Operator::BR_COND:
                {
                    auto* br = static_cast<BrCondInst*>(inst);
                    cb(br->cond);
                    break;
                }
                case Operator::CALL:
                {
                    auto* call = static_cast<CallInst*>(inst);
                    // 参数均为 use
                    for (auto& arg : call->args) cb(arg.second);
                    break;
                }
                case Operator::RET:
                {
                    auto* ret = static_cast<RetInst*>(inst);
                    cb(ret->res);
                    break;
                }
                case Operator::GETELEMENTPTR:
                {
                    auto* gep = static_cast<GEPInst*>(inst);
                    cb(gep->basePtr);
                    for (auto*& idx : gep->idxs) cb(idx);
                    break;
                }
                case Operator::SITOFP:
                {
                    auto* cvt = static_cast<SI2FPInst*>(inst);
                    cb(cvt->src);
                    break;
                }
                case Operator::FPTOSI:
                {
                    auto* cvt = static_cast<FP2SIInst*>(inst);
                    cb(cvt->src);
                    break;
                }
                case Operator::ZEXT:
                {
                    auto* zext = static_cast<ZextInst*>(inst);
                    cb(zext->src);
                    break;
                }
                case Operator::PHI:
                {
                    auto* phi = static_cast<PhiInst*>(inst);
                    for (auto& incoming : phi->incomingVals) cb(incoming.second);
                    break;
                }
                default:
                    break;
            }
        }

        // 使用替换表重写所有指令操作数（把 load 出来的临时寄存器替换为 SSA 值）
        void applyReplacements(Function& function, const ReplacementMap& replacements)
        {
            if (replacements.empty()) return;

            auto resolveOperand = [&](Operand* operand) -> Operand* {
                if (!operand) return operand;
                Operand* current = operand;
                std::unordered_set<size_t> visited;
                while (current && current->getType() == OperandType::REG)
                {
                    size_t reg = current->getRegNum();
                    auto   it  = replacements.find(reg);
                    if (it == replacements.end()) break;
                    // 防止替换链出现环
                    if (!visited.insert(reg).second) break;
                    current = it->second;
                }
                return current;
            };

            auto replaceOperand = [&](Operand*& operand) {
                if (!operand || operand->getType() != OperandType::REG) return;
                Operand* resolved = resolveOperand(operand);
                if (resolved) operand = resolved;
            };

            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                for (auto* inst : block->insts) forEachOperandUse(inst, replaceOperand);
            }
        }

        // 收集可提升的 alloca（仅标量；数组/复杂对象不处理）
        std::vector<VarInfo> collectCandidates(Function& function, std::unordered_map<size_t, size_t>& ptr2var)
        {
            std::vector<VarInfo> vars;

            for (auto& [blockId, block] : function.blocks)
            {
                for (auto* inst : block->insts)
                {
                    if (inst->opcode != Operator::ALLOCA) continue;

                    auto* allocaInst = static_cast<AllocaInst*>(inst);
                    if (!allocaInst->dims.empty()) continue;  // 跳过数组
                    if (!allocaInst->res || allocaInst->res->getType() != OperandType::REG) continue;

                    VarInfo info;
                    info.allocaInst = allocaInst;
                    info.ptrReg     = allocaInst->res->getRegNum();
                    info.type       = allocaInst->dt;
                    info.parentBlk  = block;
                    info.parentId   = blockId;
                    vars.push_back(info);
                    ptr2var[info.ptrReg] = vars.size() - 1;
                }
            }

            return vars;
        }

        // 根据支配边界插入 phi：从定义块扩散到 frontier
        void insertPhiNodes(Function& function, Analysis::CFG* cfg, Analysis::DomInfo* domInfo,
            std::vector<VarInfo>& vars, std::unordered_map<int, std::unordered_map<size_t, PhiInst*>>& blockPhi)
        {
            auto& domFrontier = domInfo->getDomFrontier();

            for (size_t idx = 0; idx < vars.size(); ++idx)
            {
                auto& var = vars[idx];
                if (!var.promotable || !var.hasLoad) continue;  // 没有读则不需要 phi
                if (var.defBlocks.empty()) continue;

                std::queue<int> worklist;
                std::set<int>   visited;

                for (int defBlock : var.defBlocks)
                {
                    if (defBlock >= static_cast<int>(domFrontier.size())) continue;
                    worklist.push(defBlock);
                }

                while (!worklist.empty())
                {
                    int blockId = worklist.front();
                    worklist.pop();

                    if (blockId >= static_cast<int>(domFrontier.size())) continue;

                    for (int frontierBlock : domFrontier[blockId])
                    {
                        if (!cfg->id2block.count(frontierBlock)) continue;
                        if (blockPhi[frontierBlock].count(idx)) continue;

                        Operand* res = getRegOperand(function.getNewRegId());
                        auto*    phi = new PhiInst(var.type, res);
                        insertPhiAtBlockBegin(*cfg->id2block[frontierBlock], phi);
                        blockPhi[frontierBlock][idx] = phi;

                        // 如果 frontier 不是定义块，也要继续向外传播
                        if (!var.defBlocks.count(frontierBlock))
                        {
                            var.defBlocks.insert(frontierBlock);
                            worklist.push(frontierBlock);
                        }
                    }
                }
            }
        }

        // 沿支配树进行 SSA 重命名，用 valueStack 维护“当前值”
        void renameVariables(Function& function, Analysis::CFG* cfg, Analysis::DomInfo* domInfo,
            std::vector<VarInfo>& vars, const std::unordered_map<size_t, size_t>& ptr2var,
            std::unordered_map<int, std::unordered_map<size_t, PhiInst*>>& blockPhi, ReplacementMap& replacements)
        {
            if (!cfg->id2block.count(0)) return;

            const auto& domTree = domInfo->getDomTree();
            std::vector<std::vector<Operand*>> valueStack(vars.size());

            std::function<void(int)> renameBlock = [&](int blockId) {
                if (!cfg->id2block.count(blockId)) return;
                Block* block = cfg->id2block[blockId];

                std::vector<size_t> localDefines;

                auto pushValue = [&](size_t varIdx, Operand* value) {
                    valueStack[varIdx].push_back(value);
                    localDefines.push_back(varIdx);
                };

                auto phiIt = blockPhi.find(blockId);
                if (phiIt != blockPhi.end())
                {
                    for (auto& [varIdx, phiInst] : phiIt->second)
                    {
                        if (!vars[varIdx].promotable) continue;
                        // phi 结果作为该变量在本块的最新定义
                        pushValue(varIdx, phiInst->res);
                    }
                }

                std::deque<Instruction*> newInsts;
                newInsts.resize(0);
                for (Instruction* inst : block->insts)
                {
                    bool     erase  = false;
                    Operator opcode = inst->opcode;

                    if (opcode == Operator::STORE)
                    {
                        auto* store = static_cast<StoreInst*>(inst);
                        Operand* ptrOp = store->ptr;
                        if (ptrOp && ptrOp->getType() == OperandType::REG)
                        {
                            auto varIt = ptr2var.find(ptrOp->getRegNum());
                            if (varIt != ptr2var.end())
                            {
                                size_t varIdx = varIt->second;
                                if (vars[varIdx].promotable)
                                {
                                    // store 变为“更新当前值”，不再保留内存指令
                                    pushValue(varIdx, store->val);
                                    delete inst;
                                    erase = true;
                                }
                            }
                        }
                    }
                    else if (opcode == Operator::LOAD)
                    {
                        auto* load = static_cast<LoadInst*>(inst);
                        Operand* ptrOp = load->ptr;
                        if (ptrOp && ptrOp->getType() == OperandType::REG)
                        {
                            auto varIt = ptr2var.find(ptrOp->getRegNum());
                            if (varIt != ptr2var.end())
                            {
                                size_t varIdx = varIt->second;
                                if (vars[varIdx].promotable && !valueStack[varIdx].empty())
                                {
                                    // load 直接替换为当前 SSA 值
                                    replacements[load->res->getRegNum()] = valueStack[varIdx].back();
                                    delete inst;
                                    erase = true;
                                }
                            }
                        }
                    }

                    if (!erase) newInsts.push_back(inst);
                }
                block->insts.swap(newInsts);

                if (blockId < static_cast<int>(cfg->G_id.size()))
                {
                    for (size_t succId : cfg->G_id[blockId])
                    {
                        auto succIt = blockPhi.find(static_cast<int>(succId));
                        if (succIt == blockPhi.end()) continue;

                        Operand* label = getLabelOperand(blockId);
                        for (auto& [varIdx, phi] : succIt->second)
                        {
                            if (!vars[varIdx].promotable) continue;
                            Operand* incoming = nullptr;
                            if (valueStack[varIdx].empty())
                                incoming = getDefaultValue(vars[varIdx].type);
                            else
                                incoming = valueStack[varIdx].back();
                            // 为后继块的 phi 添加来自当前块的实参
                            phi->addIncoming(incoming, label);
                        }
                    }
                }

                if (blockId < static_cast<int>(domTree.size()))
                {
                    // 先处理支配者，再处理被支配者
                    for (int child : domTree[blockId]) renameBlock(child);
                }

                for (auto it = localDefines.rbegin(); it != localDefines.rend(); ++it)
                {
                    size_t idx = *it;
                    if (!valueStack[idx].empty()) valueStack[idx].pop_back();
                }
            };

            renameBlock(0);
        }

        // 删除已被提升或完全未使用的 alloca
        void removeAllocas(Function& function, const std::vector<VarInfo>& vars)
        {
            std::unordered_set<Instruction*> removable;
            for (auto& var : vars)
            {
                // 正常可推广的 alloca
                if (var.promotable && var.allocaInst) removable.insert(var.allocaInst);

                // 额外处理：完全未被 load/store 使用的 alloca 也可以直接删除
                if (!var.hasStore && !var.hasLoad && var.allocaInst) removable.insert(var.allocaInst);
            }

            if (removable.empty()) return;

            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                std::deque<Instruction*> newInsts;
                newInsts.resize(0);
                for (Instruction* inst : block->insts)
                {
                    if (removable.count(inst))
                    {
                        delete inst;
                        continue;
                    }
                    newInsts.push_back(inst);
                }
                block->insts.swap(newInsts);
            }
        }
    }  // namespace

    void Mem2RegPass::runOnModule(Module& module)
    {
        for (auto* func : module.functions)
            if (func) promote(*func);
    }

    void Mem2RegPass::runOnFunction(Function& function) { promote(function); }

    // 主流程：收集候选变量 → 标注 def/use → 插入 phi → 重命名 → 替换 → 清理
    void Mem2RegPass::promote(Function& function)
    {
        std::unordered_map<size_t, size_t> ptr2var;
        auto vars = collectCandidates(function, ptr2var);
        if (vars.empty()) return;

        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg || cfg->id2block.empty()) return;

        auto* domInfo = Analysis::AM.get<Analysis::DomInfo>(function);
        if (!domInfo) return;

        for (auto& [blockId, block] : function.blocks)
        {
            for (auto* inst : block->insts)
            {
                Operator opcode = inst->opcode;
                if (opcode == Operator::STORE)
                {
                    auto* store = static_cast<StoreInst*>(inst);
                    if (!store->ptr || store->ptr->getType() != OperandType::REG) continue;
                    auto it = ptr2var.find(store->ptr->getRegNum());
                    if (it == ptr2var.end()) continue;

                    auto& var = vars[it->second];
                    var.hasStore = true;
                    var.defBlocks.insert(static_cast<int>(blockId));
                }
                else if (opcode == Operator::LOAD)
                {
                    auto* load = static_cast<LoadInst*>(inst);
                    if (!load->ptr || load->ptr->getType() != OperandType::REG) continue;
                    auto it = ptr2var.find(load->ptr->getRegNum());
                    if (it == ptr2var.end()) continue;
                    vars[it->second].hasLoad = true;
                }

                forEachOperandUse(inst, [&](Operand*& operand) {
                    if (!operand || operand->getType() != OperandType::REG) return;
                    auto it = ptr2var.find(operand->getRegNum());
                    if (it == ptr2var.end()) return;
                    if (opcode == Operator::LOAD || opcode == Operator::STORE) return;
                    // 指针被当作普通值使用，破坏 mem2reg 前提
                    vars[it->second].promotable = false;
                });
            }
        }

        bool hasPromotable = false;
        for (auto& var : vars)
        {
            // 没有 store 的变量无法形成 SSA 定义
            var.promotable = var.promotable && var.hasStore;
            if (var.promotable) hasPromotable = true;
        }

        if (!hasPromotable) return;

        std::unordered_map<int, std::unordered_map<size_t, PhiInst*>> blockPhi;
        insertPhiNodes(function, cfg, domInfo, vars, blockPhi);

        ReplacementMap replacements;
        renameVariables(function, cfg, domInfo, vars, ptr2var, blockPhi, replacements);
        ensurePhiIncoming(function, vars, blockPhi);

        applyReplacements(function, replacements);
        removeAllocas(function, vars);

        Analysis::AM.invalidate(function);
    }
}  // namespace ME
