#include <middleend/pass/scalar_cse.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/dominfo.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_module.h>
#include <middleend/module/ir_operand.h>
#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
    using namespace ME;

    struct ExprKey
    {
        Operator              opcode;
        DataType              type;
        std::vector<std::string> operands;

        bool operator==(const ExprKey& other) const
        {
            return opcode == other.opcode && type == other.type && operands == other.operands;
        }
    };

    struct ExprKeyHash
    {
        size_t operator()(const ExprKey& key) const
        {
            std::hash<std::string> strHash;
            size_t                 h = static_cast<size_t>(key.opcode) * 1315423911u + static_cast<size_t>(key.type);
            for (auto& op : key.operands)
                h = (h * 1315423911u) ^ strHash(op);
            return h;
        }
    };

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

    void applyToOperands(Instruction* inst, const std::function<void(Operand*&)>& fn)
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
                for (auto*& idx : gep->idxs) fn(idx);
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

    bool isCommutative(Operator op)
    {
        switch (op)
        {
            case Operator::ADD:
            case Operator::MUL:
            case Operator::BITXOR:
            case Operator::BITAND:
                return true;
            default:
                return false;
        }
    }

    bool isCSECandidate(Instruction* inst)
    {
        if (!inst) return false;
        switch (inst->opcode)
        {
            case Operator::ADD:
            case Operator::SUB:
            case Operator::MUL:
            case Operator::DIV:
            case Operator::MOD:
            case Operator::BITAND:
            case Operator::BITXOR:
            case Operator::SHL:
            case Operator::ASHR:
            case Operator::LSHR: return true;
            default: break;
        }
        return false;
    }

    bool isImpureBuiltin(const std::string& name)
    {
        static const std::unordered_set<std::string> impure = {"getint", "getch", "getarray", "getfloat", "getfarray",
            "putint", "putch", "putarray", "putfloat", "putfarray", "_sysy_starttime", "_sysy_stoptime",
            "llvm.memset.p0.i32", "llvm.memcpy.p0.p0.i32"};
        return impure.count(name) > 0;
    }

    bool isLikelyPureCall(const std::string& name)
    {
        if (isImpureBuiltin(name)) return false;
        if (name.empty()) return false;
        if (name.rfind("pure_", 0) == 0) return true;
        return false;
    }


    std::string operandKey(Operand* operand)
    {
        if (!operand) return "null";
        switch (operand->getType())
        {
            case OperandType::REG: return "r" + std::to_string(operand->getRegNum());
            case OperandType::IMMEI32:
            case OperandType::IMMEF32:
            case OperandType::GLOBAL:
            case OperandType::LABEL: return operand->toString();
            default: return operand->toString();
        }
    }

    ExprKey buildExprKey(Instruction* inst)
    {
        ExprKey key;
        key.opcode = inst->opcode;
        if (auto* arithmetic = dynamic_cast<ArithmeticInst*>(inst)) key.type = arithmetic->dt;
        else key.type = DataType::UNK;

        std::vector<std::string> ops;
        applyToOperands(inst, [&](Operand*& operand) { ops.push_back(operandKey(operand)); });

        if (isCommutative(inst->opcode) && ops.size() == 2 && ops[0] > ops[1]) std::swap(ops[0], ops[1]);

        key.operands = std::move(ops);
        return key;
    }

    void substituteOperands(Instruction* inst, std::unordered_map<size_t, Operand*>& replacements)
    {
        applyToOperands(inst, [&](Operand*& operand) {
            if (!operand || operand->getType() != OperandType::REG) return;
            auto it = replacements.find(operand->getRegNum());
            if (it != replacements.end()) operand = it->second;
        });
    }

}  // namespace

namespace ME
{
    void ScalarCSEPass::runOnModule(Module& module)
    {
        for (auto* function : module.functions)
        {
            if (function) runOnFunction(*function);
        }
    }

    void ScalarCSEPass::runOnFunction(Function& function)
    {
        if (!function.funcDef) return;

        bool hasFloatOps = false;
        for (auto& [blockId, block] : function.blocks)
        {
            (void)blockId;
            for (auto* inst : block->insts)
            {
                if (!inst) continue;
                switch (inst->opcode)
                {
                    case Operator::FADD:
                    case Operator::FSUB:
                    case Operator::FMUL:
                    case Operator::FDIV:
                    case Operator::FCMP:
                        hasFloatOps = true;
                        break;
                    default:
                        break;
                }
                if (hasFloatOps) break;
            }
            if (hasFloatOps) break;
        }

        if (hasFloatOps) return;

        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;
        auto* domInfo = Analysis::AM.get<Analysis::DomInfo>(function);
        if (!domInfo) return;

        bool                                   changed      = false;
        std::unordered_map<size_t, Operand*>   replacements;
        const auto&                            domTree      = domInfo->getDomTree();
        using ExprEnv                                        = std::unordered_map<ExprKey, Operand*, ExprKeyHash>;

        std::function<void(int, ExprEnv)> processBlock = [&](int blockId, ExprEnv env) {
            auto itBlock = cfg->id2block.find(blockId);
            if (itBlock == cfg->id2block.end()) return;
            Block* block = itBlock->second;
            std::unordered_map<std::string, Operand*> loadEnv;

            for (auto it = block->insts.begin(); it != block->insts.end();)
            {
                Instruction* inst = *it;

                substituteOperands(inst, replacements);

                if (inst->opcode == Operator::STORE)
                {
                    loadEnv.clear();
                    ++it;
                    continue;
                }
                if (inst->opcode == Operator::CALL)
                {
                    auto* call = static_cast<CallInst*>(inst);
                    if (!call || !isLikelyPureCall(call->funcName)) loadEnv.clear();
                    ++it;
                    continue;
                }
                if (inst->opcode == Operator::LOAD)
                {
                    auto* load = static_cast<LoadInst*>(inst);
                    std::string key = operandKey(load ? load->ptr : nullptr);
                    if (!key.empty() && key != "null" && load && load->res && load->res->getType() == OperandType::REG)
                    {
                        auto found = loadEnv.find(key);
                        if (found != loadEnv.end())
                        {
                            replacements[load->res->getRegNum()] = found->second;
                            delete inst;
                            it      = block->insts.erase(it);
                            changed = true;
                            continue;
                        }
                        loadEnv.emplace(key, load->res);
                    }
                    ++it;
                    continue;
                }

                if (!isCSECandidate(inst))
                {
                    ++it;
                    continue;
                }

                ExprKey key   = buildExprKey(inst);
                auto    found = env.find(key);

                if (found != env.end())
                {
                    if (auto* def = getDefinedRegOperand(inst))
                    {
                        if (def->getType() == OperandType::REG)
                        {
                            replacements[def->getRegNum()] = found->second;
                            delete inst;
                            it      = block->insts.erase(it);
                            changed = true;
                            continue;
                        }
                    }
                }
                else
                {
                    if (auto* def = getDefinedRegOperand(inst))
                    {
                        env.emplace(key, def);
                    }
                }

                ++it;
            }

            if (blockId < static_cast<int>(domTree.size()))
            {
                for (int child : domTree[blockId]) processBlock(child, {});
            }
        };

        if (cfg->id2block.count(0)) processBlock(0, {});

        if (changed)
        {
            for (auto& [blockId, block] : function.blocks)
            {
                (void)blockId;
                for (auto* inst : block->insts) substituteOperands(inst, replacements);
            }
            Analysis::AM.invalidate(function);
        }
    }
}  // namespace ME
