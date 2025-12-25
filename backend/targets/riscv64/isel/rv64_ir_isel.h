#ifndef __BACKEND_TARGETS_RISCV64_ISEL_RV64_IR_ISEL_H__
#define __BACKEND_TARGETS_RISCV64_ISEL_RV64_IR_ISEL_H__

#include <backend/isel/isel_base.h>

namespace BE::Targeting
{
    class BackendTarget;
}

namespace BE::RV64
{
    class IRIsel : public BE::ISelBase<IRIsel>, public BE::IRIselBase
    {
        friend class BE::ISelBase<IRIsel>;

      public:
        IRIsel(ME::Module* ir_module, BE::Module* backend_module, BE::Targeting::BackendTarget* target)
            : BE::ISelBase<IRIsel>(backend_module), ir_module_(ir_module), target_(target)
        {}

      private:
        ME::Module*                   ir_module_;
        BE::Targeting::BackendTarget* target_;

        void runImpl();

      public:
        void visit(ME::Module& module) override;
        void visit(ME::Function& func) override;
        void visit(ME::Block& block) override;

        void visit(ME::LoadInst& inst) override;
        void visit(ME::StoreInst& inst) override;
        void visit(ME::ArithmeticInst& inst) override;
        void visit(ME::IcmpInst& inst) override;
        void visit(ME::FcmpInst& inst) override;
        void visit(ME::AllocaInst& inst) override;
        void visit(ME::BrCondInst& inst) override;
        void visit(ME::BrUncondInst& inst) override;
        void visit(ME::CallInst& inst) override;
        void visit(ME::RetInst& inst) override;
        void visit(ME::GEPInst& inst) override;
        void visit(ME::FP2SIInst& inst) override;
        void visit(ME::SI2FPInst& inst) override;
        void visit(ME::ZextInst& inst) override;
        void visit(ME::PhiInst& inst) override;

        void visit(ME::GlbVarDeclInst& inst) override;
        void visit(ME::FuncDeclInst& inst) override;
        void visit(ME::FuncDefInst& inst) override;
    };
}  // namespace BE::RV64

#endif
