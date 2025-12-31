#include <backend/targets/riscv64/passes/lowering/stack_lowering.h>
#include <backend/mir/m_function.h>
#include <backend/mir/m_instruction.h>
#include <backend/mir/m_defs.h>
#include <backend/targets/riscv64/rv64_defs.h>
#include <algorithm>
#include <set>
#include <debug.h>

namespace BE::RV64::Passes::Lowering
{
    namespace
    {
        inline int alignTo(int v, int a) { return (v + (a - 1)) & ~(a - 1); }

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
            int offset = func->frameInfo.getObjectOffset(frameIndex);
            if (offset < 0) offset = func->frameInfo.getSpillSlotOffset(frameIndex);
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
        for (auto& [bid, block] : func->blocks)
        {
            (void)bid;
            if (!block) continue;

            for (auto it = block->insts.begin(); it != block->insts.end(); ++it)
            {
                auto* targetInst = dynamic_cast<BE::RV64::Instr*>(*it);
                if (targetInst)
                {
                    considerReg(targetInst->rd);
                    considerReg(targetInst->rs1);
                    considerReg(targetInst->rs2);
                    if (targetInst->op == Operator::CALL) needsRASave = true;

                    if (targetInst->use_ops && targetInst->fiop)
                    {
                        int offset = resolveFrameOffset(func, static_cast<FrameIndexOperand*>(targetInst->fiop)->frameIndex);
                        targetInst->imme    = offset;
                        delete targetInst->fiop;
                        targetInst->fiop    = nullptr;
                        targetInst->use_ops = false;
                    }
                    continue;
                }

                if (auto* fiLoad = dynamic_cast<FILoadInst*>(*it))
                {
                    considerReg(fiLoad->dest);
                    int offset = resolveFrameOffset(func, fiLoad->frameIndex);
                    auto* inst = createIInst(selectLoadOp(fiLoad->dest.dt), fiLoad->dest, PR::sp, offset);
                    delete fiLoad;
                    *it = inst;
                    continue;
                }

                if (auto* fiStore = dynamic_cast<FIStoreInst*>(*it))
                {
                    considerReg(fiStore->src);
                    int offset = resolveFrameOffset(func, fiStore->frameIndex);
                    auto* inst = createSInst(selectStoreOp(fiStore->src.dt), fiStore->src, PR::sp, offset);
                    delete fiStore;
                    *it = inst;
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
            if (totalStack > 0) prologueSeq.push_back(createIInst(Operator::ADDI, PR::sp, PR::sp, -totalStack));
            for (auto& [reg, offset] : savedIntInfo)
                prologueSeq.push_back(createSInst(Operator::SD, reg, PR::sp, offset));
            for (auto& [reg, offset] : savedFloatInfo)
                prologueSeq.push_back(createSInst(Operator::FSD, reg, PR::sp, offset));

            for (auto it = prologueSeq.rbegin(); it != prologueSeq.rend(); ++it) entryBlock->insts.push_front(*it);
        }

        // Emit epilogues for each return.
        auto buildEpilogue = [&]() {
            std::vector<BE::MInstruction*> epilogue;
            for (auto it = savedFloatInfo.rbegin(); it != savedFloatInfo.rend(); ++it)
                epilogue.push_back(createIInst(Operator::FLD, it->first, PR::sp, it->second));
            for (auto it = savedIntInfo.rbegin(); it != savedIntInfo.rend(); ++it)
                epilogue.push_back(createIInst(Operator::LD, it->first, PR::sp, it->second));
            if (totalStack > 0) epilogue.push_back(createIInst(Operator::ADDI, PR::sp, PR::sp, totalStack));
            return epilogue;
        };

        for (auto& [bid, block] : func->blocks)
        {
            (void)bid;
            if (!block) continue;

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
