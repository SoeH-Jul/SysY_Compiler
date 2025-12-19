#include <middleend/pass/dead_code_elim.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/module/ir_module.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <unordered_set>
#include <unordered_map>
#include <vector>

namespace
{
    using namespace ME;

    template <typename Fn>
    void forEachOperand(Instruction* inst, Fn&& fn)
    {
        if (!inst) return;

        switch (inst->opcode)
        {
            case Operator::LOAD:
            {
                auto* load = static_cast<LoadInst*>(inst);
                fn(load->ptr);
                break;
            }
            case Operator::STORE:
            {
                auto* store = static_cast<StoreInst*>(inst);
                fn(store->val);
                fn(store->ptr);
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
                fn(arith->lhs);
                fn(arith->rhs);
                break;
            }
            case Operator::ICMP:
            {
                auto* icmp = static_cast<IcmpInst*>(inst);
                fn(icmp->lhs);
                fn(icmp->rhs);
                break;
            }
            case Operator::FCMP:
            {
                auto* fcmp = static_cast<FcmpInst*>(inst);
                fn(fcmp->lhs);
                fn(fcmp->rhs);
                break;
            }
            case Operator::BR_COND:
            {
                auto* br = static_cast<BrCondInst*>(inst);
                fn(br->cond);
                break;
            }
            case Operator::CALL:
            {
                auto* call = static_cast<CallInst*>(inst);
                for (auto& arg : call->args) fn(arg.second);
                break;
            }
            case Operator::RET:
            {
                auto* ret = static_cast<RetInst*>(inst);
                fn(ret->res);
                break;
            }
            case Operator::GETELEMENTPTR:
            {
                auto* gep = static_cast<GEPInst*>(inst);
                fn(gep->basePtr);
                for (auto* idx : gep->idxs) fn(idx);
                break;
            }
            case Operator::SITOFP:
            {
                auto* cvt = static_cast<SI2FPInst*>(inst);
                fn(cvt->src);
                break;
            }
            case Operator::FPTOSI:
            {
                auto* cvt = static_cast<FP2SIInst*>(inst);
                fn(cvt->src);
                break;
            }
            case Operator::ZEXT:
            {
                auto* zext = static_cast<ZextInst*>(inst);
                fn(zext->src);
                break;
            }
            case Operator::PHI:
            {
                auto* phi = static_cast<PhiInst*>(inst);
                for (auto& incoming : phi->incomingVals) fn(incoming.second);
                break;
            }
            default:
                break;
        }
    }

    Operand* getDefinedRegOperand(Instruction* inst)
    {
        if (!inst) return nullptr;

        switch (inst->opcode)
        {
            case Operator::LOAD: return static_cast<LoadInst*>(inst)->res;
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
            case Operator::LSHR: return static_cast<ArithmeticInst*>(inst)->res;
            case Operator::ICMP: return static_cast<IcmpInst*>(inst)->res;
            case Operator::FCMP: return static_cast<FcmpInst*>(inst)->res;
            case Operator::GETELEMENTPTR: return static_cast<GEPInst*>(inst)->res;
            case Operator::SITOFP: return static_cast<SI2FPInst*>(inst)->dest;
            case Operator::FPTOSI: return static_cast<FP2SIInst*>(inst)->dest;
            case Operator::ZEXT: return static_cast<ZextInst*>(inst)->dest;
            case Operator::PHI: return static_cast<PhiInst*>(inst)->res;
            case Operator::ALLOCA: return static_cast<AllocaInst*>(inst)->res;
            case Operator::CALL: return static_cast<CallInst*>(inst)->res;
            default: break;
        }

        return nullptr;
    }

    bool instructionUsesAny(Instruction* inst, const std::unordered_set<size_t>& regs)
    {
        if (regs.empty() || !inst) return false;

        bool used = false;
        forEachOperand(inst, [&](Operand* operand) {
            if (!operand || operand->getType() != OperandType::REG) return;
            if (regs.find(operand->getRegNum()) != regs.end()) used = true;
        });

        return used;
    }

    bool hasSideEffect(Instruction* inst)
    {
        if (!inst) return false;
        switch (inst->opcode)
        {
            case Operator::STORE:
            case Operator::CALL:
            case Operator::RET: return true;
            default: break;
        }
        return false;
    }

    Block* getBlockFromLabel(Function& func, Operand* label)
    {
        if (!label || label->getType() != OperandType::LABEL) return nullptr;
        size_t id = static_cast<LabelOperand*>(label)->lnum;
        auto   it = func.blocks.find(id);
        if (it == func.blocks.end()) return nullptr;
        return it->second;
    }

    bool targetsBlock(Operand* label, size_t blockId)
    {
        return label && label->getType() == OperandType::LABEL &&
               static_cast<LabelOperand*>(label)->lnum == blockId;
    }
}

namespace ME
{
    struct TrivialLoopInfo
    {
        size_t headerId{0};
        size_t bodyId{0};
        size_t exitId{0};
    };
    void DeadCodeElimPass::runOnModule(Module& module)
    {
        for (auto* function : module.functions)
        {
            if (function) eliminateDeadInstructions(*function);
        }
    }

    void DeadCodeElimPass::runOnFunction(Function& function) { eliminateDeadInstructions(function); }

    bool DeadCodeElimPass::removeTrivialLoops(Function& function)
    {
        bool changed = false;

        auto isLatchBlock = [&](Block* header, Block* candidate) -> bool {
            if (!candidate || candidate->insts.empty()) return false;
            Instruction* tail = candidate->insts.back();
            if (!tail || tail->opcode != Operator::BR_UNCOND) return false;
            auto* br = static_cast<BrUncondInst*>(tail);
            return targetsBlock(br->target, header->blockId);
        };

        auto collectDefs = [&](Block* block, Instruction* terminator, std::unordered_set<size_t>& defs) -> bool {
            for (auto* inst : block->insts)
            {
                if (inst == terminator) break;
                if (hasSideEffect(inst)) return false;
                if (auto* def = getDefinedRegOperand(inst))
                {
                    if (def->getType() == OperandType::REG) defs.insert(def->getRegNum());
                }
            }
            return true;
        };

        std::vector<TrivialLoopInfo> loopsToRemove;

        auto canRemoveLoop = [&](Block* header, TrivialLoopInfo& info) -> bool {
            if (!header || header->insts.empty()) return false;
            Instruction* term = header->insts.back();
            if (!term || term->opcode != Operator::BR_COND) return false;

            auto* br = static_cast<BrCondInst*>(term);
            Block* trueBlock  = getBlockFromLabel(function, br->trueTar);
            Block* falseBlock = getBlockFromLabel(function, br->falseTar);
            if (!trueBlock || !falseBlock) return false;

            Block* body      = nullptr;
            Block* exitBlock = nullptr;

            if (isLatchBlock(header, trueBlock))
            {
                body      = trueBlock;
                exitBlock = falseBlock;
            }
            else if (isLatchBlock(header, falseBlock))
            {
                body      = falseBlock;
                exitBlock = trueBlock;
            }

            if (!body || !exitBlock) return false;

            for (auto& [bid, block] : function.blocks)
            {
                if (bid == header->blockId || bid == body->blockId) continue;
                if (block->insts.empty()) continue;
                Instruction* tail = block->insts.back();
                if (!tail || !tail->isTerminator()) continue;

                if (tail->opcode == Operator::BR_COND)
                {
                    auto* otherBr = static_cast<BrCondInst*>(tail);
                    if (targetsBlock(otherBr->trueTar, body->blockId) ||
                        targetsBlock(otherBr->falseTar, body->blockId))
                        return false;
                }
                else if (tail->opcode == Operator::BR_UNCOND)
                {
                    auto* otherBr = static_cast<BrUncondInst*>(tail);
                    if (targetsBlock(otherBr->target, body->blockId)) return false;
                }
            }

            for (auto* inst : exitBlock->insts)
            {
                if (inst->opcode != Operator::PHI) break;
                auto* phi = static_cast<PhiInst*>(inst);
                for (auto& incoming : phi->incomingVals)
                {
                    if (targetsBlock(incoming.first, header->blockId) ||
                        targetsBlock(incoming.first, body->blockId))
                        return false;
                }
            }

            std::unordered_set<size_t> loopDefs;
            if (!collectDefs(header, term, loopDefs)) return false;

            Instruction* bodyTerm = body->insts.empty() ? nullptr : body->insts.back();
            if (!bodyTerm || bodyTerm->opcode != Operator::BR_UNCOND) return false;
            if (!collectDefs(body, bodyTerm, loopDefs)) return false;

            if (loopDefs.empty()) return false;

            for (auto& [bid, block] : function.blocks)
            {
                if (bid == header->blockId || bid == body->blockId) continue;
                for (auto* inst : block->insts)
                {
                    if (instructionUsesAny(inst, loopDefs)) return false;
                }
            }

            info.headerId = header->blockId;
            info.bodyId   = body->blockId;
            info.exitId   = exitBlock->blockId;
            return true;
        };

        for (auto& [bid, block] : function.blocks)
        {
            TrivialLoopInfo info{};
            if (canRemoveLoop(block, info)) loopsToRemove.push_back(info);
        }

        auto eraseBlock = [&](size_t blockId) {
            auto it = function.blocks.find(blockId);
            if (it == function.blocks.end()) return;
            Block* block = it->second;
            function.blocks.erase(it);
            delete block;
        };

        for (auto& loop : loopsToRemove)
        {
            if (!function.blocks.count(loop.headerId) || !function.blocks.count(loop.bodyId) ||
                !function.blocks.count(loop.exitId))
                continue;

            auto replaceTarget = [&](Operand*& operand) {
                if (targetsBlock(operand, loop.headerId) || targetsBlock(operand, loop.bodyId))
                    operand = getLabelOperand(loop.exitId);
            };

            for (auto& [bid, block] : function.blocks)
            {
                if (bid == loop.headerId || bid == loop.bodyId) continue;
                if (block->insts.empty()) continue;
                Instruction* tail = block->insts.back();
                if (!tail || !tail->isTerminator()) continue;

                if (tail->opcode == Operator::BR_COND)
                {
                    auto* otherBr = static_cast<BrCondInst*>(tail);
                    replaceTarget(otherBr->trueTar);
                    replaceTarget(otherBr->falseTar);
                }
                else if (tail->opcode == Operator::BR_UNCOND)
                {
                    auto* otherBr = static_cast<BrUncondInst*>(tail);
                    replaceTarget(otherBr->target);
                }
            }

            eraseBlock(loop.bodyId);
            eraseBlock(loop.headerId);
            changed = true;
        }

        return changed;
    }

    bool DeadCodeElimPass::eliminateDeadInstructions(Function& function)
    {
        bool changed = false;

        if (removeTrivialLoops(function)) changed = true;

        // 收集所有被使用的寄存器
        std::unordered_set<size_t> usedRegs;

        // 先收集哪些指令定义了寄存器
        std::unordered_map<size_t, Instruction*> defMap;

        for (auto& [blockId, block] : function.blocks)
        {
            for (auto* inst : block->insts)
            {
                // 收集使用的寄存器
                auto collectUses = [&](Operand* operand) {
                    if (!operand || operand->getType() != OperandType::REG) return;
                    usedRegs.insert(operand->getRegNum());
                };

                switch (inst->opcode)
                {
                    case Operator::LOAD:
                    {
                        auto* load = static_cast<LoadInst*>(inst);
                        collectUses(load->ptr);
                        if (load->res && load->res->getType() == OperandType::REG)
                            defMap[load->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::STORE:
                    {
                        auto* store = static_cast<StoreInst*>(inst);
                        collectUses(store->val);
                        collectUses(store->ptr);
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
                        collectUses(arith->lhs);
                        collectUses(arith->rhs);
                        if (arith->res && arith->res->getType() == OperandType::REG)
                            defMap[arith->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::ICMP:
                    {
                        auto* icmp = static_cast<IcmpInst*>(inst);
                        collectUses(icmp->lhs);
                        collectUses(icmp->rhs);
                        if (icmp->res && icmp->res->getType() == OperandType::REG)
                            defMap[icmp->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::FCMP:
                    {
                        auto* fcmp = static_cast<FcmpInst*>(inst);
                        collectUses(fcmp->lhs);
                        collectUses(fcmp->rhs);
                        if (fcmp->res && fcmp->res->getType() == OperandType::REG)
                            defMap[fcmp->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::BR_COND:
                    {
                        auto* br = static_cast<BrCondInst*>(inst);
                        collectUses(br->cond);
                        break;
                    }
                    case Operator::CALL:
                    {
                        auto* call = static_cast<CallInst*>(inst);
                        for (auto& arg : call->args) collectUses(arg.second);
                        if (call->res && call->res->getType() == OperandType::REG)
                            defMap[call->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::RET:
                    {
                        auto* ret = static_cast<RetInst*>(inst);
                        collectUses(ret->res);
                        break;
                    }
                    case Operator::GETELEMENTPTR:
                    {
                        auto* gep = static_cast<GEPInst*>(inst);
                        collectUses(gep->basePtr);
                        for (auto* idx : gep->idxs) collectUses(idx);
                        if (gep->res && gep->res->getType() == OperandType::REG)
                            defMap[gep->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::SITOFP:
                    {
                        auto* cvt = static_cast<SI2FPInst*>(inst);
                        collectUses(cvt->src);
                        if (cvt->dest && cvt->dest->getType() == OperandType::REG)
                            defMap[cvt->dest->getRegNum()] = inst;
                        break;
                    }
                    case Operator::FPTOSI:
                    {
                        auto* cvt = static_cast<FP2SIInst*>(inst);
                        collectUses(cvt->src);
                        if (cvt->dest && cvt->dest->getType() == OperandType::REG)
                            defMap[cvt->dest->getRegNum()] = inst;
                        break;
                    }
                    case Operator::ZEXT:
                    {
                        auto* zext = static_cast<ZextInst*>(inst);
                        collectUses(zext->src);
                        if (zext->dest && zext->dest->getType() == OperandType::REG)
                            defMap[zext->dest->getRegNum()] = inst;
                        break;
                    }
                    case Operator::PHI:
                    {
                        auto* phi = static_cast<PhiInst*>(inst);
                        for (auto& incoming : phi->incomingVals) collectUses(incoming.second);
                        if (phi->res && phi->res->getType() == OperandType::REG)
                            defMap[phi->res->getRegNum()] = inst;
                        break;
                    }
                    case Operator::ALLOCA:
                    {
                        auto* alloca = static_cast<AllocaInst*>(inst);
                        if (alloca->res && alloca->res->getType() == OperandType::REG)
                            defMap[alloca->res->getRegNum()] = inst;
                        break;
                    }
                    default:
                        break;
                }
            }
        }

        // 标记有副作用的指令（不能删除）
        std::unordered_set<Instruction*> critical;
        for (auto& [blockId, block] : function.blocks)
        {
            for (auto* inst : block->insts)
            {
                // Store, Call, Terminator 等关键指令不能删除
                if (inst->isTerminator() || inst->opcode == Operator::STORE ||
                    inst->opcode == Operator::CALL)
                {
                    critical.insert(inst);
                }
            }
        }

        // 删除未使用的定义指令
        for (auto& [blockId, block] : function.blocks)
        {
            for (auto it = block->insts.begin(); it != block->insts.end();)
            {
                Instruction* inst = *it;

                // 跳过关键指令
                if (critical.count(inst))
                {
                    ++it;
                    continue;
                }

                // 检查该指令是否定义了寄存器
                bool definesUnusedReg = false;
                Operand* defReg       = nullptr;

                switch (inst->opcode)
                {
                    case Operator::LOAD:
                        defReg = static_cast<LoadInst*>(inst)->res;
                        break;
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
                        defReg = static_cast<ArithmeticInst*>(inst)->res;
                        break;
                    case Operator::ICMP:
                        defReg = static_cast<IcmpInst*>(inst)->res;
                        break;
                    case Operator::FCMP:
                        defReg = static_cast<FcmpInst*>(inst)->res;
                        break;
                    case Operator::GETELEMENTPTR:
                        defReg = static_cast<GEPInst*>(inst)->res;
                        break;
                    case Operator::SITOFP:
                        defReg = static_cast<SI2FPInst*>(inst)->dest;
                        break;
                    case Operator::FPTOSI:
                        defReg = static_cast<FP2SIInst*>(inst)->dest;
                        break;
                    case Operator::ZEXT:
                        defReg = static_cast<ZextInst*>(inst)->dest;
                        break;
                    case Operator::PHI:
                        defReg = static_cast<PhiInst*>(inst)->res;
                        break;
                    case Operator::ALLOCA:
                        defReg = static_cast<AllocaInst*>(inst)->res;
                        break;
                    default:
                        break;
                }

                if (defReg && defReg->getType() == OperandType::REG)
                {
                    size_t regNum = defReg->getRegNum();
                    if (usedRegs.find(regNum) == usedRegs.end())
                    {
                        definesUnusedReg = true;
                    }
                }

                if (definesUnusedReg)
                {
                    delete inst;
                    it      = block->insts.erase(it);
                    changed = true;
                }
                else
                {
                    ++it;
                }
            }
        }

        if (changed) Analysis::AM.invalidate(function);

        return changed;
    }
}  // namespace ME
