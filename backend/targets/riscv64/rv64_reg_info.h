#ifndef __BACKEND_TARGETS_RISCV64_RV64_REG_INFO_H__
#define __BACKEND_TARGETS_RISCV64_RV64_REG_INFO_H__

#include <backend/target/target_reg_info.h>
#include <backend/targets/riscv64/rv64_defs.h>
#include <map>

namespace BE::Targeting::RV64
{
    class RegInfo : public TargetRegInfo
    {
      public:
        RegInfo() = default;

        int spRegId() const override { return static_cast<int>(BE::RV64::PR::sp.rId); }
        int raRegId() const override { return static_cast<int>(BE::RV64::PR::ra.rId); }
        int zeroRegId() const override { return static_cast<int>(BE::RV64::PR::x0.rId); }

        const std::vector<int>& intArgRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::a0.rId), static_cast<int>(BE::RV64::PR::a1.rId), static_cast<int>(BE::RV64::PR::a2.rId),
                static_cast<int>(BE::RV64::PR::a3.rId), static_cast<int>(BE::RV64::PR::a4.rId), static_cast<int>(BE::RV64::PR::a5.rId),
                static_cast<int>(BE::RV64::PR::a6.rId), static_cast<int>(BE::RV64::PR::a7.rId)};
            return regs;
        }

        const std::vector<int>& floatArgRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::fa0.rId), static_cast<int>(BE::RV64::PR::fa1.rId), static_cast<int>(BE::RV64::PR::fa2.rId),
                static_cast<int>(BE::RV64::PR::fa3.rId), static_cast<int>(BE::RV64::PR::fa4.rId), static_cast<int>(BE::RV64::PR::fa5.rId),
                static_cast<int>(BE::RV64::PR::fa6.rId), static_cast<int>(BE::RV64::PR::fa7.rId)};
            return regs;
        }

        const std::vector<int>& allocatableIntRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::t0.rId), static_cast<int>(BE::RV64::PR::t1.rId), static_cast<int>(BE::RV64::PR::t2.rId),
                static_cast<int>(BE::RV64::PR::t3.rId), static_cast<int>(BE::RV64::PR::t4.rId), static_cast<int>(BE::RV64::PR::t5.rId),
                /* t6 is reserved for stack lowering */ static_cast<int>(BE::RV64::PR::a0.rId), static_cast<int>(BE::RV64::PR::a1.rId),
                static_cast<int>(BE::RV64::PR::a2.rId), static_cast<int>(BE::RV64::PR::a3.rId), static_cast<int>(BE::RV64::PR::a4.rId),
                static_cast<int>(BE::RV64::PR::a5.rId), static_cast<int>(BE::RV64::PR::a6.rId), static_cast<int>(BE::RV64::PR::a7.rId),
                static_cast<int>(BE::RV64::PR::s1.rId), static_cast<int>(BE::RV64::PR::s2.rId), static_cast<int>(BE::RV64::PR::s3.rId),
                static_cast<int>(BE::RV64::PR::s4.rId), static_cast<int>(BE::RV64::PR::s5.rId), static_cast<int>(BE::RV64::PR::s6.rId),
                static_cast<int>(BE::RV64::PR::s7.rId), static_cast<int>(BE::RV64::PR::s8.rId), static_cast<int>(BE::RV64::PR::s9.rId),
                static_cast<int>(BE::RV64::PR::s10.rId), static_cast<int>(BE::RV64::PR::s11.rId)};
            return regs;
        }

        const std::vector<int>& allocatableFloatRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::ft0.rId), static_cast<int>(BE::RV64::PR::ft1.rId), static_cast<int>(BE::RV64::PR::ft2.rId),
                static_cast<int>(BE::RV64::PR::ft3.rId), static_cast<int>(BE::RV64::PR::ft4.rId), static_cast<int>(BE::RV64::PR::ft5.rId),
                static_cast<int>(BE::RV64::PR::ft6.rId), static_cast<int>(BE::RV64::PR::ft7.rId), static_cast<int>(BE::RV64::PR::fa0.rId),
                static_cast<int>(BE::RV64::PR::fa1.rId), static_cast<int>(BE::RV64::PR::fa2.rId), static_cast<int>(BE::RV64::PR::fa3.rId),
                static_cast<int>(BE::RV64::PR::fa4.rId), static_cast<int>(BE::RV64::PR::fa5.rId), static_cast<int>(BE::RV64::PR::fa6.rId),
                static_cast<int>(BE::RV64::PR::fa7.rId), static_cast<int>(BE::RV64::PR::fs1.rId), static_cast<int>(BE::RV64::PR::fs2.rId),
                static_cast<int>(BE::RV64::PR::fs3.rId), static_cast<int>(BE::RV64::PR::fs4.rId), static_cast<int>(BE::RV64::PR::fs5.rId),
                static_cast<int>(BE::RV64::PR::fs6.rId), static_cast<int>(BE::RV64::PR::fs7.rId), static_cast<int>(BE::RV64::PR::fs8.rId),
                static_cast<int>(BE::RV64::PR::fs9.rId), static_cast<int>(BE::RV64::PR::fs10.rId), static_cast<int>(BE::RV64::PR::fs11.rId),
                static_cast<int>(BE::RV64::PR::ft8.rId), static_cast<int>(BE::RV64::PR::ft9.rId), static_cast<int>(BE::RV64::PR::ft10.rId),
                static_cast<int>(BE::RV64::PR::ft11.rId)};
            return regs;
        }

        const std::vector<int>& callerSavedIntRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::ra.rId), static_cast<int>(BE::RV64::PR::t0.rId), static_cast<int>(BE::RV64::PR::t1.rId),
                static_cast<int>(BE::RV64::PR::t2.rId), static_cast<int>(BE::RV64::PR::t3.rId), static_cast<int>(BE::RV64::PR::t4.rId),
                static_cast<int>(BE::RV64::PR::t5.rId), static_cast<int>(BE::RV64::PR::a0.rId),
                static_cast<int>(BE::RV64::PR::a1.rId), static_cast<int>(BE::RV64::PR::a2.rId), static_cast<int>(BE::RV64::PR::a3.rId),
                static_cast<int>(BE::RV64::PR::a4.rId), static_cast<int>(BE::RV64::PR::a5.rId), static_cast<int>(BE::RV64::PR::a6.rId),
                static_cast<int>(BE::RV64::PR::a7.rId)};
            return regs;
        }

        const std::vector<int>& calleeSavedIntRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::fp.rId), static_cast<int>(BE::RV64::PR::s1.rId), static_cast<int>(BE::RV64::PR::s2.rId),
                static_cast<int>(BE::RV64::PR::s3.rId), static_cast<int>(BE::RV64::PR::s4.rId), static_cast<int>(BE::RV64::PR::s5.rId),
                static_cast<int>(BE::RV64::PR::s6.rId), static_cast<int>(BE::RV64::PR::s7.rId), static_cast<int>(BE::RV64::PR::s8.rId),
                static_cast<int>(BE::RV64::PR::s9.rId), static_cast<int>(BE::RV64::PR::s10.rId), static_cast<int>(BE::RV64::PR::s11.rId)};
            return regs;
        }

        const std::vector<int>& calleeSavedFloatRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::fs0.rId), static_cast<int>(BE::RV64::PR::fs1.rId), static_cast<int>(BE::RV64::PR::fs2.rId),
                static_cast<int>(BE::RV64::PR::fs3.rId), static_cast<int>(BE::RV64::PR::fs4.rId), static_cast<int>(BE::RV64::PR::fs5.rId),
                static_cast<int>(BE::RV64::PR::fs6.rId), static_cast<int>(BE::RV64::PR::fs7.rId), static_cast<int>(BE::RV64::PR::fs8.rId),
                static_cast<int>(BE::RV64::PR::fs9.rId), static_cast<int>(BE::RV64::PR::fs10.rId), static_cast<int>(BE::RV64::PR::fs11.rId)};
            return regs;
        }

        const std::vector<int>& reservedRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::x0.rId), static_cast<int>(BE::RV64::PR::ra.rId), static_cast<int>(BE::RV64::PR::sp.rId),
                static_cast<int>(BE::RV64::PR::gp.rId), static_cast<int>(BE::RV64::PR::tp.rId),
                static_cast<int>(BE::RV64::PR::t5.rId), static_cast<int>(BE::RV64::PR::t6.rId), static_cast<int>(BE::RV64::PR::fp.rId)};
            return regs;
        }

        const std::vector<int>& intRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::x0.rId),  static_cast<int>(BE::RV64::PR::ra.rId), static_cast<int>(BE::RV64::PR::sp.rId),
                static_cast<int>(BE::RV64::PR::gp.rId),  static_cast<int>(BE::RV64::PR::tp.rId), static_cast<int>(BE::RV64::PR::t0.rId),
                static_cast<int>(BE::RV64::PR::t1.rId),  static_cast<int>(BE::RV64::PR::t2.rId), static_cast<int>(BE::RV64::PR::fp.rId),
                static_cast<int>(BE::RV64::PR::s1.rId),  static_cast<int>(BE::RV64::PR::a0.rId), static_cast<int>(BE::RV64::PR::a1.rId),
                static_cast<int>(BE::RV64::PR::a2.rId),  static_cast<int>(BE::RV64::PR::a3.rId), static_cast<int>(BE::RV64::PR::a4.rId),
                static_cast<int>(BE::RV64::PR::a5.rId),  static_cast<int>(BE::RV64::PR::a6.rId), static_cast<int>(BE::RV64::PR::a7.rId),
                static_cast<int>(BE::RV64::PR::s2.rId),  static_cast<int>(BE::RV64::PR::s3.rId), static_cast<int>(BE::RV64::PR::s4.rId),
                static_cast<int>(BE::RV64::PR::s5.rId),  static_cast<int>(BE::RV64::PR::s6.rId), static_cast<int>(BE::RV64::PR::s7.rId),
                static_cast<int>(BE::RV64::PR::s8.rId),  static_cast<int>(BE::RV64::PR::s9.rId), static_cast<int>(BE::RV64::PR::s10.rId),
                static_cast<int>(BE::RV64::PR::s11.rId), static_cast<int>(BE::RV64::PR::t3.rId), static_cast<int>(BE::RV64::PR::t4.rId),
                static_cast<int>(BE::RV64::PR::t5.rId),  static_cast<int>(BE::RV64::PR::t6.rId)};
            return regs;
        }

        const std::vector<int>& floatRegs() const override
        {
            static const std::vector<int> regs = {
                static_cast<int>(BE::RV64::PR::ft0.rId), static_cast<int>(BE::RV64::PR::ft1.rId), static_cast<int>(BE::RV64::PR::ft2.rId),
                static_cast<int>(BE::RV64::PR::ft3.rId), static_cast<int>(BE::RV64::PR::ft4.rId), static_cast<int>(BE::RV64::PR::ft5.rId),
                static_cast<int>(BE::RV64::PR::ft6.rId), static_cast<int>(BE::RV64::PR::ft7.rId), static_cast<int>(BE::RV64::PR::fs0.rId),
                static_cast<int>(BE::RV64::PR::fs1.rId), static_cast<int>(BE::RV64::PR::fa0.rId), static_cast<int>(BE::RV64::PR::fa1.rId),
                static_cast<int>(BE::RV64::PR::fa2.rId), static_cast<int>(BE::RV64::PR::fa3.rId), static_cast<int>(BE::RV64::PR::fa4.rId),
                static_cast<int>(BE::RV64::PR::fa5.rId), static_cast<int>(BE::RV64::PR::fa6.rId), static_cast<int>(BE::RV64::PR::fa7.rId),
                static_cast<int>(BE::RV64::PR::fs2.rId), static_cast<int>(BE::RV64::PR::fs3.rId), static_cast<int>(BE::RV64::PR::fs4.rId),
                static_cast<int>(BE::RV64::PR::fs5.rId), static_cast<int>(BE::RV64::PR::fs6.rId), static_cast<int>(BE::RV64::PR::fs7.rId),
                static_cast<int>(BE::RV64::PR::fs8.rId), static_cast<int>(BE::RV64::PR::fs9.rId), static_cast<int>(BE::RV64::PR::fs10.rId),
                static_cast<int>(BE::RV64::PR::fs11.rId), static_cast<int>(BE::RV64::PR::ft8.rId), static_cast<int>(BE::RV64::PR::ft9.rId),
                static_cast<int>(BE::RV64::PR::ft10.rId), static_cast<int>(BE::RV64::PR::ft11.rId)};
            return regs;
        }
    };
}  // namespace BE::Targeting::RV64

#endif
