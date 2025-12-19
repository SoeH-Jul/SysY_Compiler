#include <middleend/pass/aggressive_dce.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <unordered_map>
#include <unordered_set>
#include <deque>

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

    bool isEssentialInstruction(Instruction* inst)
    {
        if (!inst) return false;
        if (inst->isTerminator()) return true;

        switch (inst->opcode)
        {
            case Operator::STORE:
            case Operator::CALL: return true;
            default: break;
        }

        return false;
    }
}  // namespace

namespace ME
{
    void AggressiveDCEPass::runOnFunction(Function& function)
    {
        if (eliminate(function)) Analysis::AM.invalidate(function);
    }

    bool AggressiveDCEPass::eliminate(Function& function)
    {
        std::unordered_map<size_t, Instruction*> defMap;
        std::unordered_set<Instruction*>         live;
        std::deque<Instruction*>                 worklist;

        auto markLive = [&](Instruction* inst) {
            if (!inst) return;
            if (live.insert(inst).second) worklist.push_back(inst);
        };

        for (auto& entry : function.blocks)
        {
            auto* block = entry.second;
            for (auto* inst : block->insts)
            {
                if (auto* def = getDefinedRegOperand(inst);
                    def && def->getType() == OperandType::REG)
                {
                    defMap[def->getRegNum()] = inst;
                }

                if (isEssentialInstruction(inst)) markLive(inst);
            }
        }

        auto useOperand = [&](Operand* operand) {
            if (!operand || operand->getType() != OperandType::REG) return;
            auto it = defMap.find(operand->getRegNum());
            if (it != defMap.end()) markLive(it->second);
        };

        while (!worklist.empty())
        {
            Instruction* inst = worklist.front();
            worklist.pop_front();
            forEachOperand(inst, useOperand);
        }

        bool changed = false;
        for (auto& entry : function.blocks)
        {
            auto* block = entry.second;
            for (auto it = block->insts.begin(); it != block->insts.end();)
            {
                Instruction* inst = *it;
                if (live.count(inst))
                {
                    ++it;
                }
                else
                {
                    it = block->insts.erase(it);
                    delete inst;
                    changed = true;
                }
            }
        }

        return changed;
    }
}  // namespace ME
