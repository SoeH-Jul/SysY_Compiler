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
        BaseKind    baseKind{BaseKind::Unknown};
        Operand*    ptrOperand{nullptr};  // 保存原始指针操作数用于后续别名检测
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

    // 别名分析结果枚举
    enum class AliasResult
    {
        NoAlias,      // 指针绝对不别名
        MayAlias,     // 指针可能别名（保守结果）
        PartialAlias, // 指针可能部分别名
        MustAlias     // 指针必然别名
    };

    // ModRef 分析结果枚举
    enum class ModRefResult
    {
        NoModRef,  // 指令不读写该指针内存
        Ref,       // 指令读取该指针内存
        Mod,       // 指令写入该指针内存
        ModRef     // 指令既读又写该指针内存
    };

    // AliasAnalysis 类：用于分析指针别名关系和内存操作
    class AliasAnalysis
    {
      private:
        const std::unordered_map<size_t, Instruction*>& regDef;

        // 获取操作数的基地址信息
        BaseInfo getOperandBase(Operand* op) const
        {
            if (!op) return BaseInfo{BaseKind::Unknown, nullptr, "null"};
            if (op->getType() == OperandType::GLOBAL)
            {
                return BaseInfo{BaseKind::Global, op, operandKey(op)};
            }
            if (op->getType() == OperandType::REG)
            {
                return getPointerBaseInfo(op, regDef);
            }
            return BaseInfo{BaseKind::Unknown, op, operandKey(op)};
        }

      public:
        AliasAnalysis(const std::unordered_map<size_t, Instruction*>& rd) : regDef(rd) {}

        // 查询两个指针操作数是否别名
        // 返回 NoAlias：绝对不别名
        // 返回 MayAlias/MustAlias：可能别名或必然别名
        AliasResult QueryAlias(Operand* op1, Operand* op2) const
        {
            if (!op1 || !op2) return AliasResult::NoAlias;

            BaseInfo base1 = getOperandBase(op1);
            BaseInfo base2 = getOperandBase(op2);

            // 如果任一基址未知，保守假设可能别名
            if (base1.kind == BaseKind::Unknown || base2.kind == BaseKind::Unknown)
            {
                return AliasResult::MayAlias;
            }

            // 不同类型的基址不别名（全局变量 vs 栈上的数组）
            if (base1.kind != base2.kind)
            {
                return AliasResult::NoAlias;
            }

            // 相同基址（无论是 Global 还是 Alloca）可能别名
            // SysY 中数组是主要的指针来源，相同基址即相同数组
            if (base1.key == base2.key)
            {
                return AliasResult::MayAlias;  // 可能是同数组的不同位置
            }

            // 不同的基址，不别名
            return AliasResult::NoAlias;
        }

        // 查询指令 I 对指针操作数 op 的读写影响
        // 返回 NoModRef：指令不访问该指针内存
        // 返回 Ref：指令仅读取
        // 返回 Mod：指令仅写入
        // 返回 ModRef：指令既读又写
        ModRefResult QueryInstModRef(Instruction* inst, Operand* op) const
        {
            if (!inst || !op) return ModRefResult::NoModRef;

            ModRefResult result = ModRefResult::NoModRef;

            switch (inst->opcode)
            {
                case Operator::LOAD:
                {
                    // LOAD 读取 ptr 指向的内存
                    auto* load = static_cast<LoadInst*>(inst);
                    if (load && load->ptr)
                    {
                        AliasResult alias = QueryAlias(load->ptr, op);
                        if (alias != AliasResult::NoAlias)
                        {
                            result = ModRefResult::Ref;
                        }
                    }
                    break;
                }
                case Operator::STORE:
                {
                    // STORE 写入 ptr 指向的内存
                    auto* store = static_cast<StoreInst*>(inst);
                    if (store && store->ptr)
                    {
                        AliasResult alias = QueryAlias(store->ptr, op);
                        if (alias != AliasResult::NoAlias)
                        {
                            result = ModRefResult::Mod;
                        }
                    }
                    break;
                }
                case Operator::CALL:
                {
                    // CALL 的影响取决于参数中是否有指针别名
                    auto* call = static_cast<CallInst*>(inst);
                    if (!call) break;

                        bool reads = false;

                    for (auto& arg : call->args)
                    {
                        if (arg.first != DataType::PTR) continue;
                        AliasResult alias = QueryAlias(arg.second, op);
                        if (alias != AliasResult::NoAlias)
                        {
                            // 保守假设：纯函数对指针参数可能读取
                            reads = true;
                            // 非纯函数会在上层被全量清空，这里只处理纯函数
                        }
                    }

                    if (reads) result = ModRefResult::Ref;
                    break;
                }
                case Operator::GETELEMENTPTR:
                {
                    // GEP 不直接访问内存，仅计算地址
                    break;
                }
                default:
                {
                    // 其他指令（算术、比较等）不访问通过指针的内存
                    break;
                }
            }

            return result;
        }

        // 辅助函数：判定指令是否可能写入某个基址
        bool mayWriteToBase(Instruction* inst, const std::string& baseKey) const
        {
            if (!inst) return false;

            switch (inst->opcode)
            {
                case Operator::STORE:
                {
                    auto* store = static_cast<StoreInst*>(inst);
                    BaseInfo baseInfo = getOperandBase(store ? store->ptr : nullptr);
                    return baseInfo.key == baseKey || baseInfo.kind == BaseKind::Unknown;
                }
                case Operator::CALL:
                {
                    // 对于纯函数的 CALL，需要检查参数中是否有该基址的指针
                    auto* call = static_cast<CallInst*>(inst);
                    if (!call) return false;
                    for (auto& arg : call->args)
                    {
                        if (arg.first != DataType::PTR)
                        {
                            BaseInfo baseInfo = getOperandBase(arg.second);
                            if (baseInfo.key == baseKey) return true;
                        }
                    }
                    return false;
                }
                default:
                    return false;
            }
        }
    };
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

        // 基本块内完全冗余消除（FRE）的核心策略：
        // 1. 遍历每个基本块，维护当前块内观察到的 LOAD 和 CALL
        // 2. 当遇到相同的 LOAD（指针相同、基址一致）时，替换为之前的结果
        // 3. 当遇到相同的纯 CALL（函数名和参数相同）时，替换为之前的结果
        // 4. 当遇到 STORE 时，根据别名关系清理可能被影响的 LOAD 和 CALL 信息
        // 5. 当遇到非纯 CALL 时，保守地清空所有 LOAD 和 CALL 环境
        // 6. 利用支配树将状态向下传播，但仅在单一前驱的块处才传播状态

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

        // 构建别名分析器
        AliasAnalysis aliasAnalysis(regDef);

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
                    if (!store || !store->ptr) 
                    {
                        ++it;
                        continue;
                    }

                    // 使用别名分析清理受 STORE 影响的 LOAD 和 CALL
                    for (auto loadIt = loadEnv.begin(); loadIt != loadEnv.end();)
                    {
                        // 检查 STORE 是否可能影响该 LOAD
                        AliasResult alias = aliasAnalysis.QueryAlias(store->ptr, loadIt->second.ptrOperand);
                        if (alias != AliasResult::NoAlias)
                        {
                            // STORE 可能写入该 LOAD 读取的内存，必须清理
                            loadIt = loadEnv.erase(loadIt);
                        }
                        else
                        {
                            ++loadIt;
                        }
                    }

                    for (auto callIt = callEnv.begin(); callIt != callEnv.end();)
                    {
                        bool shouldErase = callIt->second.hasUnknownBase;
                        
                        if (!shouldErase)
                        {
                            // 检查 STORE 是否可能影响该 CALL 的参数
                            for (const auto& ptrBase : callIt->second.ptrBases)
                            {
                                // ptrBase 是基址的 key，需要重新构造 BaseInfo 来判定
                                BaseInfo storeBase{BaseKind::Unknown, nullptr, ptrBase};
                                BaseInfo callBase{BaseKind::Unknown, nullptr, ptrBase};
                                if (storeBase.key == callBase.key)
                                {
                                    shouldErase = true;
                                    break;
                                }
                            }
                        }
                        
                        if (shouldErase)
                        {
                            callIt = callEnv.erase(callIt);
                        }
                        else
                        {
                            ++callIt;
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
                        // 遇到非纯函数调用，清除所有之前的 LOAD/CALL 信息
                        // 因为该调用可能有副作用影响内存或全局状态
                        loadEnv.clear();
                        callEnv.clear();
                        ++it;
                        continue;
                    }

                    if (!call->res || call->retType == DataType::VOID)
                    {
                        // 返回值为 void，无法用来替换其他指令，跳过
                        ++it;
                        continue;
                    }

                    CallKey key = buildCallKey(call);
                    auto foundCall = callEnv.find(key);
                    if (foundCall != callEnv.end())
                    {
                        // 找到相同签名的之前 CALL，可以消除冗余
                        // 注意：这里假设相同的函数签名和参数不会引起额外的副作用
                        replacements[call->res->getRegNum()] = foundCall->second.res;
                        delete inst;
                        it      = block->insts.erase(it);
                        changed = true;
                        continue;
                    }

                    // 建立当前 CALL 的别名信息
                    CallInfo info;
                    info.res = call->res;
                    for (auto& arg : call->args)
                    {
                        if (arg.first != DataType::PTR) continue;
                        BaseInfo baseInfo = getPointerBaseInfo(arg.second, regDef);
                        if (baseInfo.kind == BaseKind::Unknown)
                        {
                            // 参数中有未知基址的指针，该 CALL 可能访问任意内存
                            info.hasUnknownBase = true;
                        }
                        else
                        {
                            info.ptrBases.insert(baseInfo.key);
                        }
                    }
                    callEnv.emplace(std::move(key), std::move(info));
                    ++it;
                    continue;
                }

                if (inst->opcode == Operator::LOAD)
                {
                    auto* load = static_cast<LoadInst*>(inst);
                    if (!load || !load->res || load->res->getType() != OperandType::REG)
                    {
                        ++it;
                        continue;
                    }

                    if (!load->ptr)
                    {
                        ++it;
                        continue;
                    }
                    
                    std::string ptrKey = operandKey(load->ptr);
                    if (ptrKey.empty() || ptrKey == "null")
                    {
                        ++it;
                        continue;
                    }

                    auto found = loadEnv.find(ptrKey);
                    if (found != loadEnv.end())
                    {
                        // 找到相同指针的之前 LOAD
                        // 使用别名分析精确验证是否可以安全替换
                        AliasResult alias = aliasAnalysis.QueryAlias(load->ptr, found->second.ptrOperand);
                        
                        if (alias == AliasResult::NoAlias)
                        {
                            // 指针绝对不别名，无法替换
                            ++it;
                            continue;
                        }

                        // 指针别名，可以消除冗余
                        replacements[load->res->getRegNum()] = found->second.res;
                        delete inst;
                        it      = block->insts.erase(it);
                        changed = true;
                        continue;
                    }

                    // 将该 LOAD 记录到环境中供后续使用
                    BaseInfo baseInfo = getPointerBaseInfo(load->ptr, regDef);
                    if (baseInfo.kind != BaseKind::Unknown)
                    {
                        loadEnv.emplace(ptrKey, LoadInfo{load->res, baseInfo.key, baseInfo.kind, load->ptr});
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
                    // 保守策略：仅当子块只有一个前驱（即当前块）时，才传播 LOAD 和 CALL 环境
                    // 这避免了在多前驱块处基于错误的假设进行替换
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
