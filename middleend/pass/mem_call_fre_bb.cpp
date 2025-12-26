#include <middleend/pass/mem_call_fre_bb.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/dominfo.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_module.h>
#include <middleend/module/ir_operand.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
    using namespace ME;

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

    bool isImpureBuiltin(const std::string& name)
    {
        static const std::unordered_set<std::string> impure = {"getint", "getch", "getarray", "getfloat", "getfarray",
            "putint", "putch", "putarray", "putfloat", "putfarray", "_sysy_starttime", "_sysy_stoptime",
            "llvm.memset.p0.i32", "llvm.memcpy.p0.p0.i32"};
        return impure.count(name) > 0;
    }

    struct FunctionPuritySummary
    {
        bool                            readsGlobalOrUnknown{false};
        bool                            writesGlobalOrArgOrUnknown{false};
        bool                            callsImpureOrExternal{false};
        std::unordered_set<std::string> callees;
    };

    std::unordered_map<size_t, Instruction*> collectRegDefs(Function& function)
    {
        std::unordered_map<size_t, Instruction*> regDef;
        for (auto& [blockId, block] : function.blocks)
        {
            (void)blockId;
            for (auto* inst : block->insts)
            {
                if (auto* def = getDefinedRegOperand(inst))
                {
                    if (def->getType() == OperandType::REG) regDef[def->getRegNum()] = inst;
                }
            }
        }
        return regDef;
    }

    std::unordered_set<size_t> collectPointerArgRegs(Function& function)
    {
        std::unordered_set<size_t> argRegs;
        if (!function.funcDef) return argRegs;
        for (auto& arg : function.funcDef->argRegs)
        {
            if (arg.first != DataType::PTR) continue;
            if (!arg.second || arg.second->getType() != OperandType::REG) continue;
            argRegs.insert(arg.second->getRegNum());
        }
        return argRegs;
    }

    Operand* getPointerBase(Operand* ptr, const std::unordered_map<size_t, Instruction*>& regDef,
        std::unordered_set<size_t>& visiting)
    {
        if (!ptr) return nullptr;
        if (ptr->getType() != OperandType::REG) return ptr;
        size_t reg = ptr->getRegNum();
        if (!visiting.insert(reg).second) return ptr;
        auto it = regDef.find(reg);
        if (it == regDef.end() || !it->second) return ptr;
        Instruction* def = it->second;
        if (def->opcode == Operator::GETELEMENTPTR)
        {
            auto* gep = static_cast<GEPInst*>(def);
            Operand* res = getPointerBase(gep->basePtr, regDef, visiting);
            visiting.erase(reg);
            return res;
        }
        visiting.erase(reg);
        return ptr;
    }

    Operand* getPointerBase(Operand* ptr, const std::unordered_map<size_t, Instruction*>& regDef)
    {
        std::unordered_set<size_t> visiting;
        return getPointerBase(ptr, regDef, visiting);
    }

    enum class BaseKind
    {
        Global,
        Alloca,
        Arg,
        Unknown
    };

    BaseKind getPointerBaseKindForPurity(Operand* ptr, const std::unordered_map<size_t, Instruction*>& regDef,
        const std::unordered_set<size_t>& argRegs)
    {
        Operand* base = getPointerBase(ptr, regDef);
        if (!base) return BaseKind::Unknown;
        if (base->getType() == OperandType::GLOBAL) return BaseKind::Global;
        if (base->getType() == OperandType::REG)
        {
            size_t reg = base->getRegNum();
            if (argRegs.count(reg) > 0) return BaseKind::Arg;
            auto it = regDef.find(reg);
            if (it != regDef.end() && it->second && it->second->opcode == Operator::ALLOCA) return BaseKind::Alloca;
        }
        return BaseKind::Unknown;
    }

    FunctionPuritySummary analyzeFunctionPurity(Function& function,
        const std::unordered_map<std::string, Function*>& funcMap)
    {
        FunctionPuritySummary summary;
        auto regDef  = collectRegDefs(function);
        auto argRegs = collectPointerArgRegs(function);

        for (auto& [blockId, block] : function.blocks)
        {
            (void)blockId;
            for (auto* inst : block->insts)
            {
                if (!inst) continue;
                switch (inst->opcode)
                {
                    case Operator::LOAD:
                    {
                        auto* load = static_cast<LoadInst*>(inst);
                        BaseKind kind = getPointerBaseKindForPurity(load ? load->ptr : nullptr, regDef, argRegs);
                        if (kind == BaseKind::Global || kind == BaseKind::Unknown) summary.readsGlobalOrUnknown = true;
                        break;
                    }
                    case Operator::STORE:
                    {
                        auto* store = static_cast<StoreInst*>(inst);
                        BaseKind kind = getPointerBaseKindForPurity(store ? store->ptr : nullptr, regDef, argRegs);
                        if (kind == BaseKind::Global || kind == BaseKind::Arg || kind == BaseKind::Unknown)
                            summary.writesGlobalOrArgOrUnknown = true;
                        break;
                    }
                    case Operator::CALL:
                    {
                        auto* call = static_cast<CallInst*>(inst);
                        if (!call || call->funcName.empty())
                        {
                            summary.callsImpureOrExternal = true;
                            break;
                        }
                        if (isImpureBuiltin(call->funcName))
                        {
                            summary.callsImpureOrExternal = true;
                            break;
                        }
                        if (funcMap.count(call->funcName) == 0)
                        {
                            summary.callsImpureOrExternal = true;
                            break;
                        }
                        summary.callees.insert(call->funcName);
                        break;
                    }
                    default:
                        break;
                }
            }
        }

        return summary;
    }

    std::unordered_map<std::string, bool> buildPureFunctionMap(Module& module)
    {
        std::unordered_map<std::string, Function*> funcMap;
        for (auto* function : module.functions)
        {
            if (!function || !function->funcDef) continue;
            funcMap[function->funcDef->funcName] = function;
        }

        std::unordered_map<std::string, FunctionPuritySummary> summaries;
        for (auto& [name, func] : funcMap)
        {
            summaries.emplace(name, analyzeFunctionPurity(*func, funcMap));
        }

        std::unordered_map<std::string, bool> pure;
        for (auto& [name, func] : funcMap)
        {
            (void)func;
            pure[name] = false;
        }

        bool changed = true;
        while (changed)
        {
            changed = false;
            for (auto& [name, summary] : summaries)
            {
                bool next = !(summary.readsGlobalOrUnknown || summary.writesGlobalOrArgOrUnknown
                    || summary.callsImpureOrExternal);

                if (next)
                {
                    for (const auto& callee : summary.callees)
                    {
                        auto it = pure.find(callee);
                        if (it == pure.end() || !it->second)
                        {
                            next = false;
                            break;
                        }
                    }
                }

                auto it = pure.find(name);
                if (it == pure.end() || it->second != next)
                {
                    pure[name] = next;
                    changed    = true;
                }
            }
        }

        return pure;
    }

    bool isLikelyPureCall(const std::string& name, const std::unordered_map<std::string, bool>& pureFuncs)
    {
        if (isImpureBuiltin(name)) return false;
        auto it = pureFuncs.find(name);
        return it != pureFuncs.end() && it->second;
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

    struct BaseInfo
    {
        BaseKind    kind{BaseKind::Unknown};
        Operand*    base{nullptr};
        std::string key{"unknown"};
    };

    BaseInfo getPointerBaseInfo(Operand* ptr, const std::unordered_map<size_t, Instruction*>& regDef)
    {
        BaseInfo info;
        Operand* base = getPointerBase(ptr, regDef);
        if (!base) return info;

        info.base = base;
        if (base->getType() == OperandType::GLOBAL)
        {
            info.kind = BaseKind::Global;
            info.key  = operandKey(base);
            return info;
        }
        if (base->getType() == OperandType::REG)
        {
            auto it = regDef.find(base->getRegNum());
            if (it != regDef.end() && it->second && it->second->opcode == Operator::ALLOCA)
            {
                info.kind = BaseKind::Alloca;
                info.key  = operandKey(base);
                return info;
            }
        }

        return info;
    }

    struct LoadInfo
    {
        Operand*    res{nullptr};
        std::string baseKey;
    };

    struct CallKey
    {
        std::string              funcName;
        DataType                 retType;
        std::vector<std::string> operands;

        bool operator==(const CallKey& other) const
        {
            return funcName == other.funcName && retType == other.retType && operands == other.operands;
        }
    };

    struct CallKeyHash
    {
        size_t operator()(const CallKey& key) const
        {
            std::hash<std::string> strHash;
            size_t                 h = strHash(key.funcName) ^ (static_cast<size_t>(key.retType) * 16777619u);
            for (auto& op : key.operands)
                h = (h * 16777619u) ^ strHash(op);
            return h;
        }
    };

    struct CallInfo
    {
        Operand*                        res{nullptr};
        std::unordered_set<std::string> ptrBases;
        bool                            hasUnknownBase{false};
    };

    CallKey buildCallKey(CallInst* call)
    {
        CallKey key;
        key.funcName = call->funcName;
        key.retType  = call->retType;
        for (auto& arg : call->args)
        {
            key.operands.push_back(std::to_string(static_cast<int>(arg.first)) + ":" + operandKey(arg.second));
        }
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
    void MemCallFREBBPass::runOnModule(Module& module)
    {
        pureFuncMap_ = buildPureFunctionMap(module);
        for (auto* function : module.functions)
        {
            if (function) runOnFunction(*function);
        }
    }

    void MemCallFREBBPass::runOnFunction(Function& function)
    {
        if (!function.funcDef) return;

        auto* cfg = Analysis::AM.get<Analysis::CFG>(function);
        if (!cfg) return;
        auto* domInfo = Analysis::AM.get<Analysis::DomInfo>(function);
        if (!domInfo) return;

        bool                                 changed = false;
        std::unordered_map<size_t, Operand*> replacements;
        std::unordered_map<size_t, Instruction*> regDef;
        for (auto& [blockId, block] : function.blocks)
        {
            (void)blockId;
            for (auto* inst : block->insts)
            {
                if (auto* def = getDefinedRegOperand(inst))
                {
                    if (def->getType() == OperandType::REG) regDef[def->getRegNum()] = inst;
                }
            }
        }

        using LoadEnv = std::unordered_map<std::string, LoadInfo>;
        using CallEnv = std::unordered_map<CallKey, CallInfo, CallKeyHash>;
        const auto& domTree = domInfo->getDomTree();

        std::function<void(int, LoadEnv, CallEnv)> processBlock = [&](int blockId, LoadEnv loadEnv, CallEnv callEnv) {
            auto itBlock = cfg->id2block.find(blockId);
            if (itBlock == cfg->id2block.end()) return;
            Block* block = itBlock->second;

            for (auto it = block->insts.begin(); it != block->insts.end();)
            {
                Instruction* inst = *it;

                substituteOperands(inst, replacements);

                if (inst->opcode == Operator::STORE)
                {
                    auto* store = static_cast<StoreInst*>(inst);
                    BaseInfo baseInfo = getPointerBaseInfo(store ? store->ptr : nullptr, regDef);
                    if (baseInfo.kind == BaseKind::Unknown)
                    {
                        loadEnv.clear();
                        callEnv.clear();
                    }
                    else
                    {
                        for (auto loadIt = loadEnv.begin(); loadIt != loadEnv.end();)
                        {
                            if (loadIt->second.baseKey == baseInfo.key) loadIt = loadEnv.erase(loadIt);
                            else ++loadIt;
                        }
                        for (auto callIt = callEnv.begin(); callIt != callEnv.end();)
                        {
                            if (callIt->second.hasUnknownBase || callIt->second.ptrBases.count(baseInfo.key))
                            {
                                callIt = callEnv.erase(callIt);
                            }
                            else
                            {
                                ++callIt;
                            }
                        }
                    }
                    ++it;
                    continue;
                }

                if (inst->opcode == Operator::CALL)
                {
                    auto* call = static_cast<CallInst*>(inst);
                    if (!call || !isLikelyPureCall(call->funcName, pureFuncMap_))
                    {
                        loadEnv.clear();
                        callEnv.clear();
                        ++it;
                        continue;
                    }

                    if (!call->res || call->retType == DataType::VOID)
                    {
                        ++it;
                        continue;
                    }

                    CallKey key = buildCallKey(call);
                    auto foundCall = callEnv.find(key);
                    if (foundCall != callEnv.end())
                    {
                        replacements[call->res->getRegNum()] = foundCall->second.res;
                        delete inst;
                        it      = block->insts.erase(it);
                        changed = true;
                        continue;
                    }

                    CallInfo info;
                    info.res = call->res;
                    for (auto& arg : call->args)
                    {
                        if (arg.first != DataType::PTR) continue;
                        BaseInfo baseInfo = getPointerBaseInfo(arg.second, regDef);
                        if (baseInfo.kind == BaseKind::Unknown)
                        {
                            info.hasUnknownBase = true;
                            continue;
                        }
                        info.ptrBases.insert(baseInfo.key);
                    }
                    callEnv.emplace(std::move(key), std::move(info));
                    ++it;
                    continue;
                }

                if (inst->opcode == Operator::LOAD)
                {
                    auto* load = static_cast<LoadInst*>(inst);
                    std::string ptrKey = operandKey(load ? load->ptr : nullptr);
                    if (!ptrKey.empty() && ptrKey != "null" && load && load->res
                        && load->res->getType() == OperandType::REG)
                    {
                        auto found = loadEnv.find(ptrKey);
                        if (found != loadEnv.end())
                        {
                            replacements[load->res->getRegNum()] = found->second.res;
                            delete inst;
                            it      = block->insts.erase(it);
                            changed = true;
                            continue;
                        }
                        BaseInfo baseInfo = getPointerBaseInfo(load->ptr, regDef);
                        if (baseInfo.kind != BaseKind::Unknown)
                        {
                            loadEnv.emplace(ptrKey, LoadInfo{load->res, baseInfo.key});
                        }
                    }
                    ++it;
                    continue;
                }

                ++it;
            }

            if (blockId < static_cast<int>(domTree.size()))
            {
                for (int child : domTree[blockId])
                {
                    bool canPropagate = false;
                    if (child >= 0 && static_cast<size_t>(child) < cfg->invG_id.size())
                    {
                        const auto& preds = cfg->invG_id[child];
                        canPropagate = preds.size() == 1 && preds.front() == static_cast<size_t>(blockId);
                    }
                    processBlock(child, canPropagate ? loadEnv : LoadEnv{}, canPropagate ? callEnv : CallEnv{});
                }
            }
        };

        if (cfg->id2block.count(0)) processBlock(0, {}, {});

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
