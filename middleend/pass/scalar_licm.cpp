#include <middleend/pass/scalar_licm.h>
#include <middleend/pass/analysis/analysis_manager.h>
#include <middleend/pass/analysis/cfg.h>
#include <middleend/pass/analysis/dominfo.h>
#include <middleend/module/ir_block.h>
#include <middleend/module/ir_function.h>
#include <middleend/module/ir_module.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_operand.h>
#include <algorithm>
#include <stack>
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

    bool isPureInstruction(Instruction* inst)
    {
        if (!inst) return false;
        switch (inst->opcode)
        {
            // Basic arithmetic/bitwise ops without potential traps
            case Operator::ADD:
            case Operator::SUB:
            case Operator::MUL:
            case Operator::DIV:
            case Operator::FADD:
            case Operator::FSUB:
            case Operator::FMUL:
            case Operator::FDIV:
            case Operator::BITXOR:
            case Operator::BITAND:
            case Operator::SHL:
            case Operator::ASHR:
            case Operator::LSHR:
            case Operator::MOD:
            case Operator::GETELEMENTPTR:
            case Operator::SITOFP:
            case Operator::FPTOSI:
            case Operator::ZEXT: return true;
            default: break;
        }
        return false;
    }

    struct LoopInfo
    {
        size_t                     headerId{};
        size_t                     preheaderId{};
        ME::Block*                 header{nullptr};
        ME::Block*                 preheader{nullptr};
        std::unordered_set<size_t> blocks;
    };

    bool dominates(size_t dom, size_t node, const std::vector<int>& immDom)
    {
        if (dom >= immDom.size() || node >= immDom.size()) return false;
        while (node != dom)
        {
            int parent = immDom[node];
            if (parent == node || parent < 0 || static_cast<size_t>(parent) >= immDom.size()) return false;
            node = static_cast<size_t>(parent);
        }
        return true;
    }

    std::vector<LoopInfo> collectLoops(
        ME::Analysis::CFG* cfg, const std::vector<int>& immDom, const std::unordered_map<size_t, Block*>& blocks)
    {
        std::vector<LoopInfo> loops;
        if (!cfg) return loops;

        auto gatherLoop = [&](size_t latch, size_t header) {
            LoopInfo info;
            info.headerId = header;
            info.header   = blocks.count(header) ? blocks.at(header) : nullptr;
            if (!info.header) return;

            std::unordered_set<size_t> loopNodes;
            std::stack<size_t>         worklist;
            loopNodes.insert(header);
            loopNodes.insert(latch);
            worklist.push(latch);

            while (!worklist.empty())
            {
                size_t node = worklist.top();
                worklist.pop();

                if (node >= cfg->invG_id.size()) continue;
                for (size_t pred : cfg->invG_id[node])
                {
                    if (!blocks.count(pred)) continue;
                    if (loopNodes.insert(pred).second) worklist.push(pred);
                }
            }

            if (!loopNodes.count(header)) return;

            std::vector<size_t> preheaders;
            if (header < cfg->invG_id.size())
            {
                for (size_t pred : cfg->invG_id[header])
                    if (!loopNodes.count(pred) && blocks.count(pred)) preheaders.push_back(pred);
            }

            if (preheaders.size() != 1) return;
            info.preheaderId = preheaders.front();
            info.preheader   = blocks.count(info.preheaderId) ? blocks.at(info.preheaderId) : nullptr;
            if (!info.preheader) return;

            info.blocks = std::move(loopNodes);
            loops.push_back(std::move(info));
        };

        const auto& id2block = cfg->id2block;

        for (auto& [blockId, block] : id2block)
        {
            (void)block;
            if (blockId >= cfg->G_id.size()) continue;
            for (size_t succ : cfg->G_id[blockId])
            {
                if (!id2block.count(succ)) continue;
                if (!dominates(succ, blockId, immDom)) continue;
                gatherLoop(blockId, succ);
            }
        }

        return loops;
    }

    void insertBeforeTerminator(Block* block, Instruction* inst)
    {
        if (!block || !inst) return;
        auto position = block->insts.end();
        if (!block->insts.empty() && block->insts.back()->isTerminator()) --position;
        block->insts.insert(position, inst);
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

    bool isImpureBuiltin(const std::string& name)
    {
        static const std::unordered_set<std::string> impure = {"getint", "getch", "getarray", "getfloat", "getfarray",
            "putint", "putch", "putarray", "putfloat", "putfarray", "_sysy_starttime", "_sysy_stoptime",
            "llvm.memset.p0.i32", "llvm.memcpy.p0.p0.i32"};
        return impure.count(name) > 0;
    }

    struct FunctionPuritySummary
    {
        bool                           readsGlobalOrUnknown{false};
        bool                           writesGlobalOrArgOrUnknown{false};
        bool                           callsImpureOrExternal{false};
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

    enum class PurityBaseKind
    {
        Global,
        Alloca,
        Arg,
        Unknown
    };

    PurityBaseKind getPointerBaseKindForPurity(Operand* ptr,
        const std::unordered_map<size_t, Instruction*>& regDef, const std::unordered_set<size_t>& argRegs)
    {
        Operand* base = getPointerBase(ptr, regDef);
        if (!base) return PurityBaseKind::Unknown;
        if (base->getType() == OperandType::GLOBAL) return PurityBaseKind::Global;
        if (base->getType() == OperandType::REG)
        {
            size_t reg = base->getRegNum();
            if (argRegs.count(reg) > 0) return PurityBaseKind::Arg;
            auto it = regDef.find(reg);
            if (it != regDef.end() && it->second && it->second->opcode == Operator::ALLOCA)
                return PurityBaseKind::Alloca;
        }
        return PurityBaseKind::Unknown;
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
                        PurityBaseKind kind =
                            getPointerBaseKindForPurity(load ? load->ptr : nullptr, regDef, argRegs);
                        if (kind == PurityBaseKind::Global || kind == PurityBaseKind::Unknown)
                            summary.readsGlobalOrUnknown = true;
                        break;
                    }
                    case Operator::STORE:
                    {
                        auto* store = static_cast<StoreInst*>(inst);
                        PurityBaseKind kind =
                            getPointerBaseKindForPurity(store ? store->ptr : nullptr, regDef, argRegs);
                        if (kind == PurityBaseKind::Global || kind == PurityBaseKind::Arg
                            || kind == PurityBaseKind::Unknown)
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
            case OperandType::GLOBAL: return operand->toString();
            default: return operand->toString();
        }
    }

    enum class BaseKind
    {
        Global,
        Alloca,
        Unknown
    };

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


    bool hoistLoop(const LoopInfo& loop, Analysis::CFG* cfg, const std::vector<int>& immDom,
        std::unordered_map<size_t, Block*>& blocks, std::unordered_map<size_t, Instruction*>& regDef,
        std::unordered_map<Instruction*, size_t>& instBlock, const std::unordered_map<std::string, bool>& pureFuncs)
    {
        if (!loop.header || !loop.preheader) return false;
        std::unordered_set<Instruction*> invariant;
        std::unordered_set<Instruction*> candidates;

        std::unordered_set<std::string> loopStoreBases;
        bool loopHasImpureCall = false;
        bool loopHasUnknownStore = false;
        for (size_t blockId : loop.blocks)
        {
            auto itBlk = blocks.find(blockId);
            if (itBlk == blocks.end()) continue;
            Block* block = itBlk->second;
            for (auto* inst : block->insts)
            {
                if (!inst) continue;
                if (inst->opcode == Operator::STORE)
                {
                    auto* store = static_cast<StoreInst*>(inst);
                    if (!store || !store->ptr) continue;
                    BaseInfo baseInfo = getPointerBaseInfo(store->ptr, regDef);
                    if (baseInfo.kind == BaseKind::Unknown)
                    {
                        loopHasUnknownStore = true;
                        continue;
                    }
                    loopStoreBases.insert(baseInfo.key);
                }
                else if (inst->opcode == Operator::CALL)
                {
                    auto* call = static_cast<CallInst*>(inst);
                    if (!call || !isLikelyPureCall(call->funcName, pureFuncs)) loopHasImpureCall = true;
                }
            }
        }


        std::vector<size_t> latchBlocks;
        if (cfg && loop.headerId < cfg->invG_id.size())
        {
            for (size_t pred : cfg->invG_id[loop.headerId])
                if (loop.blocks.count(pred)) latchBlocks.push_back(pred);
        }

        auto executesEveryIter = [&](size_t blkId) -> bool {
            if (!cfg || latchBlocks.empty()) return true;

            auto pathExistsWithout = [&](size_t target) -> bool {
                std::stack<size_t> work;
                std::unordered_set<size_t> visited;
                work.push(loop.headerId);
                visited.insert(loop.headerId);

                while (!work.empty())
                {
                    size_t node = work.top();
                    work.pop();

                    if (node == target) return true;
                    if (node >= cfg->G_id.size()) continue;

                    for (size_t succ : cfg->G_id[node])
                    {
                        if (!loop.blocks.count(succ)) continue;
                        if (succ == blkId) continue;
                        if (visited.insert(succ).second) work.push(succ);
                    }
                }
                return false;
            };

            for (size_t latch : latchBlocks)
            {
                if (pathExistsWithout(latch)) return false;
            }
            return true;
        };

        bool changed = false;

        bool progress = true;
        while (progress)
        {
            progress = false;
            for (size_t blockId : loop.blocks)
            {
                auto itBlk = blocks.find(blockId);
                if (itBlk == blocks.end()) continue;
                Block* block = itBlk->second;
                for (auto* inst : block->insts)
                {
                    if (!inst || inst->isTerminator()) continue;
                    if (inst->opcode == Operator::PHI || inst->opcode == Operator::STORE) continue;
                    bool isLoad = inst->opcode == Operator::LOAD;
                    bool isCall = inst->opcode == Operator::CALL;
                    if (!isLoad && !isCall && !isPureInstruction(inst)) continue;
                    if (invariant.count(inst)) continue;

                    if (!executesEveryIter(blockId)) continue;

                    bool ok = true;
                    forEachOperand(inst, [&](Operand* operand) {
                        if (!ok || !operand || operand->getType() != OperandType::REG) return;
                        size_t regNum = operand->getRegNum();
                        auto   defIt  = regDef.find(regNum);
                        if (defIt == regDef.end()) return;
                        Instruction* defInst = defIt->second;
                        auto         blockIt = instBlock.find(defInst);
                        if (blockIt == instBlock.end()) return;
                        size_t defBlockId = blockIt->second;
                        if (!loop.blocks.count(defBlockId))
                        {
                            return;
                        }
                        if (!invariant.count(defInst)) ok = false;
                    });

                    if (!ok) continue;
                    if (isLoad)
                    {
                        if (loopHasImpureCall) continue;
                        auto* load = static_cast<LoadInst*>(inst);
                        BaseInfo baseInfo = getPointerBaseInfo(load->ptr, regDef);
                        if (baseInfo.kind == BaseKind::Unknown) continue;
                        if (loopHasUnknownStore) continue;
                        if (loopStoreBases.count(baseInfo.key)) continue;
                    }
                    if (isCall)
                    {
                        auto* call = static_cast<CallInst*>(inst);
                        if (!call->res || call->retType == DataType::VOID) continue;
                        if (!isLikelyPureCall(call->funcName, pureFuncs)) continue;
                        if (loopHasImpureCall) continue;
                        if (loopHasUnknownStore) continue;
                        bool argsOk = true;
                        for (auto& arg : call->args)
                        {
                            if (!argsOk) break;
                            if (arg.first != DataType::PTR) continue;
                            BaseInfo baseInfo = getPointerBaseInfo(arg.second, regDef);
                            if (baseInfo.kind == BaseKind::Unknown || loopStoreBases.count(baseInfo.key)) argsOk = false;
                        }
                        if (!argsOk) continue;
                    }
                    invariant.insert(inst);
                    progress = true;
                }
            }
        }

        if (invariant.empty()) return false;

        std::vector<Instruction*> ordered;
        for (size_t blockId : loop.blocks)
        {
            auto itBlk = blocks.find(blockId);
            if (itBlk == blocks.end()) continue;
            Block* block = itBlk->second;
            for (auto* inst : block->insts)
                if (invariant.count(inst)) ordered.push_back(inst);
        }

        for (auto* inst : ordered)
        {
            size_t blockId = instBlock[inst];
            auto   itBlk   = blocks.find(blockId);
            if (itBlk == blocks.end()) continue;
            Block* block = itBlk->second;

            auto itPos = std::find(block->insts.begin(), block->insts.end(), inst);
            if (itPos != block->insts.end())
            {
                block->insts.erase(itPos);
                insertBeforeTerminator(loop.preheader, inst);
                instBlock[inst] = loop.preheaderId;
                changed         = true;
            }
        }

        return changed;
    }
}  // namespace

namespace ME
{
    void ScalarLICMPass::runOnModule(Module& module)
    {
        pureFuncMap_ = buildPureFunctionMap(module);
        for (auto* function : module.functions)
        {
            if (function) runOnFunction(*function);
        }
    }

    void ScalarLICMPass::runOnFunction(Function& function)
    {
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

        std::unordered_map<size_t, Block*> blocks;
        for (auto& [blockId, block] : function.blocks) blocks[blockId] = block;
        auto loops = collectLoops(cfg, domInfo->getImmDom(), blocks);
        if (loops.empty()) return;

        std::unordered_map<size_t, Instruction*> regDef;
        std::unordered_map<Instruction*, size_t> instBlock;
        for (auto& [blockId, block] : function.blocks)
        {
            for (auto* inst : block->insts)
            {
                instBlock[inst] = blockId;
                if (auto* def = getDefinedRegOperand(inst))
                {
                    if (def->getType() == OperandType::REG) regDef[def->getRegNum()] = inst;
                }
            }
        }

        bool changed = false;
        for (auto& loop : loops)
        {
            if (hoistLoop(loop, cfg, domInfo->getImmDom(), blocks, regDef, instBlock, pureFuncMap_)) changed = true;
        }

        if (changed) Analysis::AM.invalidate(function);
    }
}  // namespace ME
