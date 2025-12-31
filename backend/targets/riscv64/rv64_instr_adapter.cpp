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
            switch (ri->op)
            {
                case Operator::BEQ:
                case Operator::BNE:
                case Operator::BLT:
                case Operator::BGE:
                case Operator::BLTU:
                case Operator::BGEU:
                case Operator::BGT:
                case Operator::BLE:
                case Operator::BGTU:
                case Operator::BLEU: return true;
                default: break;
            }
        }
        return false;
    }

    int InstrAdapter::extractBranchTarget(BE::MInstruction* inst) const
    {
        auto* ri = dynamic_cast<Instr*>(inst);
        if (!ri) return -1;
        if (ri->use_label) return ri->label.jmp_label;
        return -1;
    }

    void InstrAdapter::enumUses(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            auto append = [&](const BE::Register& r) {
                if (r.dt != nullptr) out.push_back(r);
            };
            switch (ri->op)
            {
                case Operator::JALR:
                case Operator::ADDI:
                case Operator::ADDIW:
                case Operator::SLLI:
                case Operator::SRLI:
                case Operator::SRAI:
                case Operator::SLLIW:
                case Operator::SRLIW:
                case Operator::SRAIW:
                case Operator::ANDI:
                case Operator::ORI:
                case Operator::XORI:
                case Operator::SLTI:
                case Operator::SLTIU:
                case Operator::LW:
                case Operator::LD:
                case Operator::FLW:
                case Operator::FLD:
                case Operator::CALL:
                case Operator::RET: append(ri->rs1); break;
                case Operator::SW:
                case Operator::SD:
                case Operator::FSW:
                case Operator::FSD:
                case Operator::BEQ:
                case Operator::BNE:
                case Operator::BLT:
                case Operator::BGE:
                case Operator::BLTU:
                case Operator::BGEU:
                case Operator::BGT:
                case Operator::BLE:
                case Operator::BGTU:
                case Operator::BLEU:
                case Operator::ADD:
                case Operator::ADDW:
                case Operator::SUB:
                case Operator::SUBW:
                case Operator::MUL:
                case Operator::MULW:
                case Operator::DIV:
                case Operator::DIVW:
                case Operator::REM:
                case Operator::REMW:
                case Operator::SLL:
                case Operator::SRL:
                case Operator::SRA:
                case Operator::AND:
                case Operator::OR:
                case Operator::XOR:
                case Operator::SLT:
                case Operator::SLTU:
                case Operator::FADD_S:
                case Operator::FSUB_S:
                case Operator::FMUL_S:
                case Operator::FDIV_S:
                case Operator::FEQ_S:
                case Operator::FLT_S:
                case Operator::FLE_S:
                case Operator::FMIN_S:
                case Operator::FMAX_S:
                case Operator::FMV_X_W:
                case Operator::FCVT_S_W:
                case Operator::FCVT_W_S:
                case Operator::ZEXT_W:
                case Operator::FNEG_S:
                case Operator::FMV_S:
                case Operator::FMV_D:
                case Operator::FMV_W_X:
                    append(ri->rs1);
                    append(ri->rs2);
                    break;
                default: break;
            }
            if (ri->op == Operator::CALL)
            {
                static const Register argIntRegs[] =
                    {PR::a0, PR::a1, PR::a2, PR::a3, PR::a4, PR::a5, PR::a6, PR::a7};
                static const Register argFloatRegs[] =
                    {PR::fa0, PR::fa1, PR::fa2, PR::fa3, PR::fa4, PR::fa5, PR::fa6, PR::fa7};
                for (int i = 0; i < ri->call_ireg_cnt && i < 8; ++i) append(argIntRegs[i]);
                for (int i = 0; i < ri->call_freg_cnt && i < 8; ++i) append(argFloatRegs[i]);
            }
        }
    }

    void InstrAdapter::enumDefs(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            auto append = [&](const BE::Register& r) {
                if (r.dt != nullptr) out.push_back(r);
            };
            switch (ri->op)
            {
                case Operator::SW:
                case Operator::SD:
                case Operator::FSW:
                case Operator::FSD:
                case Operator::BEQ:
                case Operator::BNE:
                case Operator::BLT:
                case Operator::BGE:
                case Operator::BLTU:
                case Operator::BGEU:
                case Operator::BGT:
                case Operator::BLE:
                case Operator::BGTU:
                case Operator::BLEU:
                case Operator::RET:
                case Operator::JAL: break;
                case Operator::CALL:
                    // Call clobbers all caller-saved registers.
                    append(PR::ra);
                    append(PR::t0);
                    append(PR::t1);
                    append(PR::t2);
                    append(PR::t3);
                    append(PR::t4);
                    append(PR::t5);
                    append(PR::t6);
                    append(PR::a0);
                    append(PR::a1);
                    append(PR::a2);
                    append(PR::a3);
                    append(PR::a4);
                    append(PR::a5);
                    append(PR::a6);
                    append(PR::a7);
                    append(PR::ft0);
                    append(PR::ft1);
                    append(PR::ft2);
                    append(PR::ft3);
                    append(PR::ft4);
                    append(PR::ft5);
                    append(PR::ft6);
                    append(PR::ft7);
                    append(PR::ft8);
                    append(PR::ft9);
                    append(PR::ft10);
                    append(PR::ft11);
                    append(PR::fa0);
                    append(PR::fa1);
                    append(PR::fa2);
                    append(PR::fa3);
                    append(PR::fa4);
                    append(PR::fa5);
                    append(PR::fa6);
                    append(PR::fa7);
                    break;
                default: append(ri->rd); break;
            }
        }
    }

    static void replaceReg(BE::Register& slot, const BE::Register& from, const BE::Register& to)
    {
        if (slot == from) slot = to;
    }

    void InstrAdapter::replaceUse(BE::MInstruction* inst, const BE::Register& from, const BE::Register& to) const
    {
        auto* ri = dynamic_cast<Instr*>(inst);
        if (!ri) return;
        replaceReg(ri->rs1, from, to);
        replaceReg(ri->rs2, from, to);
    }

    void InstrAdapter::replaceDef(BE::MInstruction* inst, const BE::Register& from, const BE::Register& to) const
    {
        auto* ri = dynamic_cast<Instr*>(inst);
        if (!ri) return;
        replaceReg(ri->rd, from, to);
    }

    void InstrAdapter::enumPhysRegs(BE::MInstruction* inst, std::vector<BE::Register>& out) const
    {
        if (auto* ri = dynamic_cast<Instr*>(inst))
        {
            auto append = [&](const BE::Register& r) {
                if (!r.isVreg) out.push_back(r);
            };
            append(ri->rd);
            append(ri->rs1);
            append(ri->rs2);
        }
    }

    void InstrAdapter::insertReloadBefore(
        BE::Block* block, std::deque<BE::MInstruction*>::iterator it, const BE::Register& physReg, int frameIndex) const
    {
        auto* inst = createIInst(selectLoadOp(physReg.dt), physReg, PR::sp, frameIndex);
        block->insts.insert(it, inst);
    }

    void InstrAdapter::insertSpillAfter(
        BE::Block* block, std::deque<BE::MInstruction*>::iterator it, const BE::Register& physReg, int frameIndex) const
    {
        auto next = it;
        ++next;
        auto* inst = createSInst(selectStoreOp(physReg.dt), physReg, PR::sp, frameIndex);
        block->insts.insert(next, inst);
    }
}  // namespace BE::Targeting::RV64
