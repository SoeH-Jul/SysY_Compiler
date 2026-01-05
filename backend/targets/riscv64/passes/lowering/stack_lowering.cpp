#include <backend/targets/riscv64/passes/lowering/stack_lowering.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_instruction.h>
#include <backend/mir/m_defs.h>
#include <backend/targets/riscv64/rv64_defs.h>
#include <algorithm>
#include <set>
#include <deque>
#include <debug.h>

namespace BE::RV64::Passes::Lowering
{
    namespace
    {
        inline int alignTo(int v, int a) { return (v + (a - 1)) & ~(a - 1); }
        inline bool isInt12(int v) { return v >= -2048 && v <= 2047; }

        Register getScratch(Register usedReg = PR::x0)
        {
            // If usedReg is t6, return t5. Otherwise return t6.
            if (usedReg.rId == PR::t6.rId) return PR::t5;
            return PR::t6;
        }

        const std::vector<Register>& getCalleeSavedInts()
        {
            static const std::vector<Register> regs = {
                PR::fp, PR::s1, PR::s2, PR::s3, PR::s4, PR::s5, PR::s6, PR::s7, PR::s8, PR::s9, PR::s10, PR::s11};
            return regs;
        }

        const std::vector<Register>& getCalleeSavedFloats()
        {
            static const std::vector<Register> regs = {
                PR::fs0, PR::fs1, PR::fs2, PR::fs3, PR::fs4, PR::fs5, PR::fs6, PR::fs7, PR::fs8, PR::fs9, PR::fs10, PR::fs11};
            return regs;
        }

        bool isCalleeSavedInt(int rId)
        {
            for (auto& reg : getCalleeSavedInts())
                if (reg.rId == static_cast<uint32_t>(rId)) return true;
            return false;
        }

        bool isCalleeSavedFloat(int rId)
        {
            for (auto& reg : getCalleeSavedFloats())
                if (reg.rId == static_cast<uint32_t>(rId)) return true;
            return false;
        }

        Operator selectLoadOp(BE::DataType* dt)
        {
            if (dt == BE::F32) return Operator::FLW;
            if (dt == BE::F64) return Operator::FLD;
            if (dt == BE::I32) return Operator::LW;
            return Operator::LD;
        }

        Operator selectStoreOp(BE::DataType* dt)
        {
            if (dt == BE::F32) return Operator::FSW;
            if (dt == BE::F64) return Operator::FSD;
            if (dt == BE::I32) return Operator::SW;
            return Operator::SD;
        }

        int resolveFrameOffset(BE::Function* func, int frameIndex)
        {
            // Negative frameIndex encodes spill slots to avoid collisions with local alloca ids.
            if (frameIndex < 0)
            {
                int spillIndex = -1 - frameIndex;
                int offset = func->frameInfo.getSpillSlotOffset(spillIndex);
                ASSERT(offset >= 0 && "Unknown spill slot during stack lowering");
                return offset;
            }

            int offset = func->frameInfo.getObjectOffset(frameIndex);
            if (offset < 0)
            {
                offset = func->frameInfo.getSpillSlotOffset(frameIndex);
            }
            ASSERT(offset >= 0 && "Unknown frame index during stack lowering");
            return offset;
        }
    }  // namespace

    void StackLoweringPass::runOnModule(BE::Module& module)
    {
        for (auto* func : module.functions) lowerFunction(func);
    }

    void StackLoweringPass::lowerFunction(BE::Function* func)
    {
        if (!func || func->blocks.empty()) return;

        auto entryIt = func->blocks.begin();
        if (entryIt == func->blocks.end() || !entryIt->second) return;
        BE::Block* entryBlock = entryIt->second;

        auto& frameInfo = func->frameInfo;
        int    localArea = frameInfo.calculateOffsets();

        std::set<int> usedIntRegs;
        std::set<int> usedFloatRegs;
        bool          needsRASave = false;

        auto considerReg = [&](const Register& reg) {
            if (reg.isVreg) return;
            if (isCalleeSavedInt(static_cast<int>(reg.rId))) usedIntRegs.insert(static_cast<int>(reg.rId));
            if (isCalleeSavedFloat(static_cast<int>(reg.rId))) usedFloatRegs.insert(static_cast<int>(reg.rId));
        };

        // Expand FILoad/FIStore, resolve FrameIndex operands, and collect register usage info.
        auto isInt12 = [](int v) { return v >= -2048 && v <= 2047; };

        for (auto& [bid, block] : func->blocks)
        {
            (void)bid;
            if (!block) continue;

            for (size_t i = 0; i < block->insts.size(); ++i)
            {
                auto* inst = block->insts[i];
                auto* targetInst = dynamic_cast<BE::RV64::Instr*>(inst);
                if (targetInst)
                {
                    considerReg(targetInst->rd);
                    considerReg(targetInst->rs1);
                    considerReg(targetInst->rs2);
                    if (targetInst->op == Operator::CALL) needsRASave = true;

                    if (targetInst->use_ops && targetInst->fiop)
                    {
                        int offset = resolveFrameOffset(func, static_cast<FrameIndexOperand*>(targetInst->fiop)->frameIndex);
                        
                        if (isInt12(offset))
                        {
                            targetInst->imme    = offset;
                            delete targetInst->fiop;
                            targetInst->fiop    = nullptr;
                            targetInst->use_ops = false;
                        }
                        else
                        {
                            // Large offset: expand to sequence
                            delete targetInst->fiop;
                            targetInst->fiop = nullptr;
                            targetInst->use_ops = false;

                            if (targetInst->op == Operator::ADDI || targetInst->op == Operator::ADDIW)
                            {
                                Register scratch = targetInst->rd;
                                if (targetInst->rd.rId == targetInst->rs1.rId) scratch = getScratch(targetInst->rd);

                                auto* li = createUInst(Operator::LI, scratch, offset);
                                auto* add = createRInst(Operator::ADD, targetInst->rd, targetInst->rs1, scratch);
                                
                                block->insts[i] = li;
                                block->insts.insert(block->insts.begin() + i + 1, add);
                                i += 1;
                                delete targetInst;
                            }
                            else if (targetInst->op == Operator::LW || targetInst->op == Operator::LD || 
                                     targetInst->op == Operator::FLW || targetInst->op == Operator::FLD ||
                                     targetInst->op == Operator::LB || targetInst->op == Operator::LBU ||
                                     targetInst->op == Operator::LH || targetInst->op == Operator::LHU ||
                                     targetInst->op == Operator::LWU)
                            {
                                Register scratch;
                                if (targetInst->rd.isVreg || targetInst->rd.dt->dt == BE::DataType::Type::FLOAT) scratch = getScratch();
                                else scratch = targetInst->rd;
                                
                                auto* li = createUInst(Operator::LI, scratch, offset);
                                auto* add = createRInst(Operator::ADD, scratch, targetInst->rs1, scratch);
                                auto* load = createIInst(targetInst->op, targetInst->rd, scratch, 0);
                                
                                block->insts[i] = li;
                                block->insts.insert(block->insts.begin() + i + 1, add);
                                block->insts.insert(block->insts.begin() + i + 2, load);
                                i += 2;
                                delete targetInst;
                            }
                            else if (targetInst->op == Operator::SW || targetInst->op == Operator::SD || 
                                     targetInst->op == Operator::FSW || targetInst->op == Operator::FSD ||
                                     targetInst->op == Operator::SB || targetInst->op == Operator::SH)
                            {
                                Register scratch = getScratch(targetInst->rs1);
                                auto* li = createUInst(Operator::LI, scratch, offset);
                                auto* add = createRInst(Operator::ADD, scratch, targetInst->rs2, scratch);
                                auto* store = createSInst(targetInst->op, targetInst->rs1, scratch, 0);
                                
                                block->insts[i] = li;
                                block->insts.insert(block->insts.begin() + i + 1, add);
                                block->insts.insert(block->insts.begin() + i + 2, store);
                                i += 2;
                                delete targetInst;
                            }
                        }
                    }

                    // Also expand plain immediates that don't go through FrameIndex lowering.
                    // This is needed for very large stack frames / incoming stack args accessed via `fp`.
                    if (!targetInst->use_ops && !targetInst->use_label && !isInt12(targetInst->imme))
                    {
                        int offset = targetInst->imme;

                        if (targetInst->op == Operator::ADDI || targetInst->op == Operator::ADDIW)
                        {
                            Register scratch = targetInst->rd;
                            if (targetInst->rd.rId == targetInst->rs1.rId) scratch = getScratch(targetInst->rd);

                            auto* li  = createUInst(Operator::LI, scratch, offset);
                            auto* add = createRInst(Operator::ADD, targetInst->rd, targetInst->rs1, scratch);

                            block->insts[i] = li;
                            block->insts.insert(block->insts.begin() + i + 1, add);
                            i += 1;
                            delete targetInst;
                            continue;
                        }

                        if (targetInst->op == Operator::LW || targetInst->op == Operator::LD ||
                            targetInst->op == Operator::FLW || targetInst->op == Operator::FLD ||
                            targetInst->op == Operator::LB || targetInst->op == Operator::LBU ||
                            targetInst->op == Operator::LH || targetInst->op == Operator::LHU ||
                            targetInst->op == Operator::LWU)
                        {
                            Register scratch;
                            if (targetInst->rd.isVreg || targetInst->rd.dt->dt == BE::DataType::Type::FLOAT)
                                scratch = getScratch();
                            else
                                scratch = targetInst->rd;

                            // If the chosen scratch aliases the base, pick the other scratch temp.
                            if (scratch.rId == targetInst->rs1.rId) scratch = getScratch(scratch);

                            auto* li   = createUInst(Operator::LI, scratch, offset);
                            auto* add  = createRInst(Operator::ADD, scratch, targetInst->rs1, scratch);
                            auto* load = createIInst(targetInst->op, targetInst->rd, scratch, 0);

                            block->insts[i] = li;
                            block->insts.insert(block->insts.begin() + i + 1, add);
                            block->insts.insert(block->insts.begin() + i + 2, load);
                            i += 2;
                            delete targetInst;
                            continue;
                        }

                        if (targetInst->op == Operator::SW || targetInst->op == Operator::SD ||
                            targetInst->op == Operator::FSW || targetInst->op == Operator::FSD ||
                            targetInst->op == Operator::SB || targetInst->op == Operator::SH)
                        {
                            Register scratch = getScratch(targetInst->rs1);
                            if (scratch.rId == targetInst->rs2.rId) scratch = getScratch(scratch);

                            auto* li    = createUInst(Operator::LI, scratch, offset);
                            auto* add   = createRInst(Operator::ADD, scratch, targetInst->rs2, scratch);
                            auto* store = createSInst(targetInst->op, targetInst->rs1, scratch, 0);

                            block->insts[i] = li;
                            block->insts.insert(block->insts.begin() + i + 1, add);
                            block->insts.insert(block->insts.begin() + i + 2, store);
                            i += 2;
                            delete targetInst;
                            continue;
                        }
                    }

                    continue;
                }

                if (auto* fiLoad = dynamic_cast<FILoadInst*>(inst))
                {
                    considerReg(fiLoad->dest);
                    int offset = resolveFrameOffset(func, fiLoad->frameIndex);
                    
                    if (isInt12(offset))
                    {
                        auto* inst = createIInst(selectLoadOp(fiLoad->dest.dt), fiLoad->dest, PR::sp, offset);
                        delete fiLoad;
                        block->insts[i] = inst;
                    }
                    else
                    {
                        Register scratch;
                        if (fiLoad->dest.isVreg || fiLoad->dest.dt->dt == BE::DataType::Type::FLOAT) scratch = getScratch();
                        else scratch = fiLoad->dest;

                        auto* li = createUInst(Operator::LI, scratch, offset);
                        auto* add = createRInst(Operator::ADD, scratch, PR::sp, scratch);
                        auto* load = createIInst(selectLoadOp(fiLoad->dest.dt), fiLoad->dest, scratch, 0);
                        
                        delete fiLoad;
                        block->insts[i] = li;
                        block->insts.insert(block->insts.begin() + i + 1, add);
                        block->insts.insert(block->insts.begin() + i + 2, load);
                        i += 2;
                    }
                    continue;
                }

                if (auto* fiStore = dynamic_cast<FIStoreInst*>(inst))
                {
                    considerReg(fiStore->src);
                    int offset = resolveFrameOffset(func, fiStore->frameIndex);
                    
                    if (isInt12(offset))
                    {
                        auto* inst = createSInst(selectStoreOp(fiStore->src.dt), fiStore->src, PR::sp, offset);
                        delete fiStore;
                        block->insts[i] = inst;
                    }
                    else
                    {
                        Register scratch = getScratch(fiStore->src);
                        auto* li = createUInst(Operator::LI, scratch, offset);
                        auto* add = createRInst(Operator::ADD, scratch, PR::sp, scratch);
                        auto* store = createSInst(selectStoreOp(fiStore->src.dt), fiStore->src, scratch, 0);
                        
                        delete fiStore;
                        block->insts[i] = li;
                        block->insts.insert(block->insts.begin() + i + 1, add);
                        block->insts.insert(block->insts.begin() + i + 2, store);
                        i += 2;
                    }
                }
            }
        }

        std::vector<Register> savedIntRegs;
        for (auto& reg : getCalleeSavedInts())
            if (usedIntRegs.count(static_cast<int>(reg.rId))) savedIntRegs.push_back(reg);

        std::vector<Register> savedFloatRegs;
        for (auto& reg : getCalleeSavedFloats())
            if (usedFloatRegs.count(static_cast<int>(reg.rId))) savedFloatRegs.push_back(reg);

        bool saveRA = needsRASave;

        int savedOffsetBase = localArea;
        int currentOffset   = savedOffsetBase;

        std::vector<std::pair<Register, int>> savedIntInfo;
        if (saveRA)
        {
            savedIntInfo.emplace_back(PR::ra, currentOffset);
            currentOffset += 8;
        }

        for (auto& reg : savedIntRegs)
        {
            savedIntInfo.emplace_back(reg, currentOffset);
            currentOffset += 8;
        }

        std::vector<std::pair<Register, int>> savedFloatInfo;
        for (auto& reg : savedFloatRegs)
        {
            savedFloatInfo.emplace_back(reg, currentOffset);
            currentOffset += 8;
        }

        int totalStack = alignTo(currentOffset, 16);
        func->stackSize = totalStack;

        // Emit prologue.
        if (entryBlock)
        {
            std::vector<BE::MInstruction*> prologueSeq;
            if (totalStack > 0)
            {
                if (isInt12(-totalStack))
                    prologueSeq.push_back(createIInst(Operator::ADDI, PR::sp, PR::sp, -totalStack));
                else
                {
                    prologueSeq.push_back(createUInst(Operator::LI, PR::t0, -totalStack));
                    prologueSeq.push_back(createRInst(Operator::ADD, PR::sp, PR::sp, PR::t0));
                }
            }
            
            for (auto& [reg, offset] : savedIntInfo)
            {
                if (isInt12(offset))
                    prologueSeq.push_back(createSInst(Operator::SD, reg, PR::sp, offset));
                else
                {
                    prologueSeq.push_back(createUInst(Operator::LI, PR::t0, offset));
                    prologueSeq.push_back(createRInst(Operator::ADD, PR::t0, PR::sp, PR::t0));
                    prologueSeq.push_back(createSInst(Operator::SD, reg, PR::t0, 0));
                }
            }

            for (auto& [reg, offset] : savedFloatInfo)
            {
                if (isInt12(offset))
                    prologueSeq.push_back(createSInst(Operator::FSD, reg, PR::sp, offset));
                else
                {
                    prologueSeq.push_back(createUInst(Operator::LI, PR::t0, offset));
                    prologueSeq.push_back(createRInst(Operator::ADD, PR::t0, PR::sp, PR::t0));
                    prologueSeq.push_back(createSInst(Operator::FSD, reg, PR::t0, 0));
                }
            }

            // Set up frame pointer for accessing incoming stack args: fp = sp + totalStack (original sp)
            if (func->hasStackParam)
            {
                if (isInt12(totalStack))
                    prologueSeq.push_back(createIInst(Operator::ADDI, PR::fp, PR::sp, totalStack));
                else
                {
                    prologueSeq.push_back(createUInst(Operator::LI, PR::t0, totalStack));
                    prologueSeq.push_back(createRInst(Operator::ADD, PR::fp, PR::sp, PR::t0));
                }
            }

            for (auto it = prologueSeq.rbegin(); it != prologueSeq.rend(); ++it) entryBlock->insts.push_front(*it);
        }

        // Emit epilogues for each return.
        auto buildEpilogue = [&]() {
            std::vector<BE::MInstruction*> epilogue;
            for (auto it = savedFloatInfo.rbegin(); it != savedFloatInfo.rend(); ++it)
            {
                if (isInt12(it->second))
                    epilogue.push_back(createIInst(Operator::FLD, it->first, PR::sp, it->second));
                else
                {
                    epilogue.push_back(createUInst(Operator::LI, PR::t0, it->second));
                    epilogue.push_back(createRInst(Operator::ADD, PR::t0, PR::sp, PR::t0));
                    epilogue.push_back(createIInst(Operator::FLD, it->first, PR::t0, 0));
                }
            }
            
            for (auto it = savedIntInfo.rbegin(); it != savedIntInfo.rend(); ++it)
            {
                if (isInt12(it->second))
                    epilogue.push_back(createIInst(Operator::LD, it->first, PR::sp, it->second));
                else
                {
                    epilogue.push_back(createUInst(Operator::LI, PR::t0, it->second));
                    epilogue.push_back(createRInst(Operator::ADD, PR::t0, PR::sp, PR::t0));
                    epilogue.push_back(createIInst(Operator::LD, it->first, PR::t0, 0));
                }
            }
            
            if (totalStack > 0)
            {
                if (isInt12(totalStack))
                    epilogue.push_back(createIInst(Operator::ADDI, PR::sp, PR::sp, totalStack));
                else
                {
                    epilogue.push_back(createUInst(Operator::LI, PR::t0, totalStack));
                    epilogue.push_back(createRInst(Operator::ADD, PR::sp, PR::sp, PR::t0));
                }
            }
            return epilogue;
        };

        for (auto& [bid, block] : func->blocks)
        {
            (void)bid;
            if (!block) continue;

            // Ensure return (JALR ra) stays at block end so instructions after it don't become unreachable.
            for (size_t idx = 0; idx < block->insts.size(); ++idx)
            {
                auto* instr = dynamic_cast<BE::RV64::Instr*>(block->insts[idx]);
                if (!instr) continue;
                if (instr->op != Operator::JALR || instr->rs1.rId != PR::ra.rId) continue;

                if (idx + 1 < block->insts.size())
                {
                    auto* retInst = block->insts[idx];
                    std::deque<BE::MInstruction*> tail(block->insts.begin() +
                                                           static_cast<std::deque<BE::MInstruction*>::difference_type>(idx + 1),
                        block->insts.end());

                    block->insts.erase(block->insts.begin() +
                                        static_cast<std::deque<BE::MInstruction*>::difference_type>(idx),
                        block->insts.end());
                    block->insts.insert(block->insts.end(), tail.begin(), tail.end());
                    block->insts.push_back(retInst);
                }
                break;  // Only one return per block is expected
            }

            std::vector<size_t> retPositions;
            size_t              idx = 0;
            for (auto* inst : block->insts)
            {
                auto* instr = dynamic_cast<BE::RV64::Instr*>(inst);
                if (!instr) continue;
                if (instr->op == Operator::JALR && instr->rs1.rId == PR::ra.rId)
                {
                    retPositions.push_back(idx);
                }
                ++idx;
            }
            if (retPositions.empty()) continue;

            for (auto it = retPositions.rbegin(); it != retPositions.rend(); ++it)
            {
                auto insertIt = block->insts.begin() +
                    static_cast<std::deque<BE::MInstruction*>::difference_type>(*it);
                auto epilogue = buildEpilogue();
                block->insts.insert(insertIt, epilogue.begin(), epilogue.end());
            }
        }
    }
}  // namespace BE::RV64::Passes::Lowering
