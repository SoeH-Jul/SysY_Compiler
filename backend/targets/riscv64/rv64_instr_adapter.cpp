#include <backend/targets/riscv64/rv64_instr_adapter.h>
#include <backend/targets/riscv64/rv64_defs.h>
#include <algorithm>

namespace BE::Targeting::RV64
{
    using namespace BE::RV64;

    namespace
    {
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
    }  // namespace

    bool InstrAdapter::isCall(BE::MInstruction* inst) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst)) return ri->op == Operator::CALL;
        return false;
    }

    bool InstrAdapter::isReturn(BE::MInstruction* inst) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst)) return ri->op == Operator::JALR && ri->rs1 == PR::ra;
        return false;
    }

    bool InstrAdapter::isUncondBranch(BE::MInstruction* inst) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst)) return ri->op == Operator::JAL;
        return false;
    }

    bool InstrAdapter::isCondBranch(BE::MInstruction* inst) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            return ri->op == Operator::BEQ || ri->op == Operator::BNE || ri->op == Operator::BLT ||
                   ri->op == Operator::BGE || ri->op == Operator::BLTU || ri->op == Operator::BGEU;
        }
        return false;
    }

    int InstrAdapter::extractBranchTarget(BE::MInstruction* inst) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst)) return ri->label.jmp_label;
        return -1;
    }

    void InstrAdapter::enumUses(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            // 处理显式使用的寄存器
            if (ri->rs1.rId != 0 || ri->rs1.isVreg) out.push_back(ri->rs1);
            if (ri->rs2.rId != 0 || ri->rs2.isVreg) out.push_back(ri->rs2);

            // 如果是 CALL 指令，它隐式使用了参数寄存器 a0-a7 和 fa0-fa7
            if (ri->op == Operator::CALL)
            {
                static const Register argIntRegs[] = {PR::a0, PR::a1, PR::a2, PR::a3, PR::a4, PR::a5, PR::a6, PR::a7};
                static const Register argFloatRegs[] = {PR::fa0, PR::fa1, PR::fa2, PR::fa3, PR::fa4, PR::fa5, PR::fa6, PR::fa7};

                for (int i = 0; i < std::min(ri->call_ireg_cnt, 8); ++i) out.push_back(argIntRegs[i]);
                for (int i = 0; i < std::min(ri->call_freg_cnt, 8); ++i) out.push_back(argFloatRegs[i]);
            }
        }
        else if (auto* mi = dynamic_cast<BE::MoveInst*>(inst))
        {
            if (auto* regOp = dynamic_cast<BE::RegOperand*>(mi->src)) out.push_back(regOp->reg);
        }
        else if (auto* phi = dynamic_cast<BE::PhiInst*>(inst))
        {
            for (auto& [label, op] : phi->incomingVals)
            {
                auto* regOp = dynamic_cast<BE::RegOperand*>(op);
                if (regOp) out.push_back(regOp->reg);
            }
        }
    }

    void InstrAdapter::enumDefs(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            // 显式定义的寄存器 (注意排除 x0)
            if (ri->rd.rId != 0 || ri->rd.isVreg) out.push_back(ri->rd);

            // 如果是 CALL 指令，它会破坏所有调用者保存（Caller-saved）寄存器
            if (ri->op == Operator::CALL)
            {
                // ra is caller-saved in SysY ABI
                out.push_back(PR::ra);

                static const Register callerSavedInt[] = {PR::t0, PR::t1, PR::t2, PR::t3, PR::t4, PR::t5, PR::t6,
                                                          PR::a0, PR::a1, PR::a2, PR::a3, PR::a4, PR::a5, PR::a6, PR::a7};
                static const Register callerSavedFloat[] = {PR::ft0, PR::ft1, PR::ft2, PR::ft3, PR::ft4, PR::ft5, PR::ft6,
                                                            PR::ft7, PR::ft8, PR::ft9, PR::ft10, PR::ft11,
                                                            PR::fa0, PR::fa1, PR::fa2, PR::fa3, PR::fa4, PR::fa5, PR::fa6, PR::fa7};

                for (auto r : callerSavedInt) out.push_back(r);
                for (auto r : callerSavedFloat) out.push_back(r);
            }
        }
        else if (auto* mi = dynamic_cast<BE::MoveInst*>(inst))
        {
            if (auto* regOp = dynamic_cast<BE::RegOperand*>(mi->dest)) out.push_back(regOp->reg);
        }
        else if (auto* phi = dynamic_cast<BE::PhiInst*>(inst))
        {
            out.push_back(phi->resReg);
        }
    }

    static void replaceReg(BE::Register& r, const BE::Register& from, const BE::Register& to)
    {
        if (r.isVreg && r.rId == from.rId) r = to;
    }

    void InstrAdapter::replaceUse(BE::MInstruction* inst, const BE::Register& from, const BE::Register& to) const
    {
        if (auto* phi = dynamic_cast<BE::PhiInst*>(inst))
        {
            for (auto& [label, op] : phi->incomingVals)
            {
                auto* regOp = dynamic_cast<BE::RegOperand*>(op);
                if (regOp) replaceReg(regOp->reg, from, to);
            }
            return;
        }

        if (auto* mi = dynamic_cast<BE::MoveInst*>(inst))
        {
            if (auto* srcReg = dynamic_cast<BE::RegOperand*>(mi->src))
                replaceReg(srcReg->reg, from, to);
            return;
        }

        auto* ri = dynamic_cast<Instr*>(inst);
        if (!ri) return;
        replaceReg(ri->rs1, from, to);
        replaceReg(ri->rs2, from, to);
    }

    void InstrAdapter::replaceDef(BE::MInstruction* inst, const BE::Register& from, const BE::Register& to) const
    {
        if (auto* phi = dynamic_cast<BE::PhiInst*>(inst))
        {
            replaceReg(phi->resReg, from, to);
            return;
        }

        if (auto* mi = dynamic_cast<BE::MoveInst*>(inst))
        {
            if (auto* dstReg = dynamic_cast<BE::RegOperand*>(mi->dest))
                replaceReg(dstReg->reg, from, to);
            return;
        }

        auto* ri = dynamic_cast<Instr*>(inst);
        if (!ri) return;
        replaceReg(ri->rd, from, to);
    }

    void InstrAdapter::enumPhysRegs(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            auto append = [&](const BE::Register& r) {
                if (!r.isVreg && r.rId != 0) out.push_back(r);
            };
            append(ri->rd);
            append(ri->rs1);
            append(ri->rs2);
        }
    }

    void InstrAdapter::insertReloadBefore(
        BE::Block* block, std::deque<BE::MInstruction*>::iterator it, const BE::Register& physReg, int frameIndex) const
    {
        // Use a negative FrameIndex to mark spill slots and avoid collisions with local alloca ids.
        int spillIndex = -1 - frameIndex;
        auto* inst = createIInst(selectLoadOp(physReg.dt), physReg, PR::sp, new BE::FrameIndexOperand(spillIndex));
        block->insts.insert(it, inst);
    }

    void InstrAdapter::insertSpillAfter(
        BE::Block* block, std::deque<BE::MInstruction*>::iterator it, const BE::Register& physReg, int frameIndex) const
    {
        // Use a negative FrameIndex to mark spill slots and avoid collisions with local alloca ids.
        int spillIndex = -1 - frameIndex;
        auto* inst = createSInst(selectStoreOp(physReg.dt), physReg, PR::sp, new BE::FrameIndexOperand(spillIndex));
        block->insts.insert(std::next(it), inst);
    }
}  // namespace BE::Targeting::RV64
