#include <middleend/pass/tail_call_opt.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <vector>
#include <algorithm>

namespace
{
    using namespace ME;

    bool isTailRecursiveCall(Block* block, CallInst*& callInst, RetInst*& retInst, ArithmeticInst*& combineInst)
    {
        callInst   = nullptr;
        retInst    = nullptr;
        combineInst = nullptr;


        if (!block || block->insts.size() < 2) return false;

        auto retIt = block->insts.end();
        --retIt;
        Instruction* tailInst = *retIt;
        if (!tailInst || tailInst->opcode != Operator::RET) return false;
        retInst = static_cast<RetInst*>(tailInst);


        // find the last call before return
        auto revIt = block->insts.rbegin();
        ++revIt;  // skip the ret itself
        for (; revIt != block->insts.rend(); ++revIt)
        {
            Instruction* inst = *revIt;
            if (!inst) continue;
            if (inst->opcode == Operator::CALL)
            {
                callInst = static_cast<CallInst*>(inst);
                break;
            }
        }
        if (!callInst) return false;

        if (retInst->res == callInst->res) return true;

        auto callPos = std::find(block->insts.begin(), block->insts.end(), static_cast<Instruction*>(callInst));
        auto retPos  = std::find(block->insts.begin(), block->insts.end(), static_cast<Instruction*>(retInst));
        if (callPos == block->insts.end() || retPos == block->insts.end()) return false;

        for (auto it = std::next(callPos); it != retPos; ++it)
        {
            Instruction* inst = *it;
            if (!inst) continue;
            else if (inst->opcode == Operator::ADD || inst->opcode == Operator::MUL)
            {
                auto* arithmetic = static_cast<ArithmeticInst*>(inst);
                if (arithmetic->res != retInst->res) continue;
                if (arithmetic->lhs != callInst->res && arithmetic->rhs != callInst->res) continue;
                combineInst = arithmetic;
                return true;
            }
        }

        return false;
    }
}  // namespace

namespace ME
{
    void TailCallOptPass::runOnFunction(Function& function)
    {
        if (eliminateTailRecursion(function)) Analysis::AM.invalidate(function);
    }

    bool TailCallOptPass::eliminateTailRecursion(Function& function)
    {
        if (!function.funcDef) return false;

        Block* entry = function.getBlock(0);
        if (!entry || entry->insts.empty()) return false;

        Instruction* entryTerm = entry->insts.back();
        if (!entryTerm || entryTerm->opcode != Operator::BR_UNCOND) return false;
        auto* entryBr = static_cast<BrUncondInst*>(entryTerm);
        Operand* loopTarget     = entryBr->target;

        const auto& args = function.funcDef->argRegs;
        std::vector<Operand*> paramSlots(args.size(), nullptr);

        for (auto* inst : entry->insts)
        {
            if (inst->opcode != Operator::STORE) continue;
            auto* store = static_cast<StoreInst*>(inst);
            Operand* val = store->val;
            if (!val || val->getType() != OperandType::REG) continue;

            for (size_t idx = 0; idx < args.size(); ++idx)
            {
                if (args[idx].second == val)
                {
                    paramSlots[idx] = store->ptr;
                    break;
                }
            }
        }

        if (!paramSlots.empty())
        {
            for (auto* slot : paramSlots)
                if (!slot) return false;
        }

        Operand* accumulatorSlot   = nullptr;
        bool     accumulatorActive = false;
        Operator accumulatorOp     = Operator::ADD;

        auto ensureAccumulatorSlot = [&](Operator op) -> Operand* {
            if (accumulatorSlot) return accumulatorSlot;
            if (function.funcDef->retType != DataType::I32) return nullptr;
            accumulatorOp = op;
            Operand* slotPtr = getRegOperand(function.getNewRegId());
            auto*    alloca  = new AllocaInst(function.funcDef->retType, slotPtr);
            Operand* initVal = (op == Operator::MUL) ? getImmeI32Operand(1) : getImmeI32Operand(0);
            auto*    init    = new StoreInst(function.funcDef->retType, initVal, slotPtr);

            auto termIt = entry->insts.end();
            if (termIt != entry->insts.begin())
            {
                --termIt;
                entry->insts.insert(termIt, alloca);
                entry->insts.insert(termIt, init);
            }
            else
            {
                entry->insertBack(alloca);
                entry->insertBack(init);
            }

            accumulatorSlot = slotPtr;
            return accumulatorSlot;
        };

        auto eraseInstruction = [&](Block* blk, Instruction* inst) {
            if (!blk || !inst) return;
            auto pos = std::find(blk->insts.begin(), blk->insts.end(), inst);
            if (pos != blk->insts.end()) blk->insts.erase(pos);
            delete inst;
        };
        bool changed = false;

        for (auto& [blockId, block] : function.blocks)
        {
            CallInst*        callInst    = nullptr;
            RetInst*         retInst     = nullptr;
            ArithmeticInst*  combineInst = nullptr;
            if (!isTailRecursiveCall(block, callInst, retInst, combineInst)) continue;

            if (callInst->funcName != function.funcDef->funcName) continue;
            if (callInst->args.size() != args.size()) continue;

            Operand* extraOperand    = nullptr;
            bool     updateAccumulator = false;

            if (combineInst)
            {
                if (combineInst->opcode != Operator::ADD && combineInst->opcode != Operator::MUL) continue;
                Operand* callRes = callInst->res;
                if (!callRes) continue;
                bool lhsIsCall = combineInst->lhs == callRes;
                bool rhsIsCall = combineInst->rhs == callRes;
                if (!lhsIsCall && !rhsIsCall) continue;
                extraOperand = lhsIsCall ? combineInst->rhs : combineInst->lhs;
                if (!extraOperand) continue;

                if (!ensureAccumulatorSlot(combineInst->opcode)) continue;

                accumulatorActive = true;
                updateAccumulator = true;
            }

            std::vector<CallInst::argPair> callArgs = callInst->args;

            eraseInstruction(block, retInst);
            if (combineInst) eraseInstruction(block, combineInst);
            eraseInstruction(block, callInst);

            if (updateAccumulator)
            {
                Operand* accVal = getRegOperand(function.getNewRegId());
                auto*    loadAcc =
                    new LoadInst(function.funcDef->retType, accumulatorSlot, accVal);
                block->insertBack(loadAcc);

                Operand* updatedAcc = getRegOperand(function.getNewRegId());
                auto*    updateAcc =
                    new ArithmeticInst(accumulatorOp, function.funcDef->retType, accVal, extraOperand, updatedAcc);
                block->insertBack(updateAcc);

                auto* storeAcc = new StoreInst(function.funcDef->retType, updatedAcc, accumulatorSlot);
                block->insertBack(storeAcc);
            }

            for (size_t idx = 0; idx < callArgs.size(); ++idx)
            {
                auto* slot = args.empty() ? nullptr : paramSlots[idx];
                if (slot)
                {
                    auto* store = new StoreInst(callArgs[idx].first, callArgs[idx].second, slot);
                    block->insertBack(store);
                }
            }

            auto* br = new BrUncondInst(loopTarget);
            block->insertBack(br);

            changed = true;
        }

        if (accumulatorActive && accumulatorSlot)
        {
            std::vector<std::pair<Block*, RetInst*>> retInsts;
            for (auto& [bid, blk] : function.blocks)
            {
                for (auto* inst : blk->insts)
                {
                    if (!inst || inst->opcode != Operator::RET) continue;
                    retInsts.emplace_back(blk, static_cast<RetInst*>(inst));
                }
            }

            for (auto& [blk, retInst] : retInsts)
            {
                if (!retInst->res) continue;
                auto retPos = std::find(blk->insts.begin(), blk->insts.end(), static_cast<Instruction*>(retInst));
                if (retPos == blk->insts.end()) continue;

                Operand* accVal = getRegOperand(function.getNewRegId());
                auto*    loadAcc =
                    new LoadInst(function.funcDef->retType, accumulatorSlot, accVal);
                blk->insts.insert(retPos, loadAcc);

                retPos = std::find(blk->insts.begin(), blk->insts.end(), static_cast<Instruction*>(retInst));
                if (retPos == blk->insts.end()) continue;

                Operand* sumReg = getRegOperand(function.getNewRegId());
                auto*    combineRetInst =
                    new ArithmeticInst(accumulatorOp, function.funcDef->retType, retInst->res, accVal, sumReg);
                blk->insts.insert(retPos, combineRetInst);
                retInst->res = sumReg;
            }
        }
        return changed;
    }
}  // namespace ME
