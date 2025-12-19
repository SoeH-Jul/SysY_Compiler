#include <middleend/pass/tail_call_opt.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <vector>

namespace
{
    using namespace ME;

    bool isTailRecursiveCall(Block* block, CallInst*& callInst, RetInst*& retInst)
    {
        if (!block || block->insts.size() < 2) return false;

        auto retIt = block->insts.end();
        --retIt;
        Instruction* tailInst = *retIt;
        if (!tailInst || tailInst->opcode != Operator::RET) return false;
        retInst = static_cast<RetInst*>(tailInst);

        auto callIt = retIt;
        --callIt;
        Instruction* prevInst = *callIt;
        if (!prevInst || prevInst->opcode != Operator::CALL) return false;
        callInst = static_cast<CallInst*>(prevInst);

        if (retInst->res != callInst->res) return false;
        return true;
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

        bool changed = false;

        for (auto& [blockId, block] : function.blocks)
        {
            CallInst* callInst = nullptr;
            RetInst*  retInst  = nullptr;
            if (!isTailRecursiveCall(block, callInst, retInst)) continue;

            if (callInst->funcName != function.funcDef->funcName) continue;
            if (callInst->args.size() != args.size()) continue;

            std::vector<CallInst::argPair> callArgs = callInst->args;

            block->insts.pop_back();
            delete retInst;

            block->insts.pop_back();
            delete callInst;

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

        return changed;
    }
}  // namespace ME
