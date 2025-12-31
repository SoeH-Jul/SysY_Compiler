#include <backend/targets/riscv64/rv64_target.h>
#include <backend/target/registry.h>

#include <backend/targets/riscv64/isel/rv64_dag_isel.h>
#include <backend/targets/riscv64/passes/lowering/frame_lowering.h>
#include <backend/targets/riscv64/passes/lowering/stack_lowering.h>
#include <backend/targets/riscv64/passes/lowering/phi_elimination.h>
#include <backend/targets/riscv64/passes/lowering/pseudo_inst_lowering.h>
#include <backend/targets/riscv64/rv64_codegen.h>

#include <backend/common/cfg_builder.h>
#include <backend/ra/linear_scan.h>
#include <backend/targets/riscv64/rv64_reg_info.h>
#include <backend/targets/riscv64/rv64_instr_adapter.h>
#include <backend/dag/dag_builder.h>
#include <backend/targets/riscv64/dag/rv64_dag_legalize.h>

#include <debug.h>

#include <map>
#include <vector>
namespace BE
{
    namespace RA
    {
        void setTargetInstrAdapter(const BE::Targeting::TargetInstrAdapter* adapter);
    }
}  // namespace BE

namespace BE::Targeting::RV64
{
    namespace
    {
        BackendTarget* createTargetInstance() { return new Target(); }

        struct AutoRegister
        {
            AutoRegister()
            {
                BE::Targeting::TargetRegistry::registerTargetFactory("riscv64", &createTargetInstance);
                BE::Targeting::TargetRegistry::registerTargetFactory("riscv", &createTargetInstance);
                BE::Targeting::TargetRegistry::registerTargetFactory("rv64", &createTargetInstance);
            }
        };

        [[maybe_unused]] static AutoRegister s_auto_register;
    }  // namespace

    namespace
    {
        static void runInstructionSelection(ME::Module* ir,
                                            BE::Module* backend,
                                            BE::Targeting::BackendTarget* target)
        {
            if (!ir || !backend) return;

            if (target) target->buildDAG(ir);

            BE::RV64::DAGIsel isel(ir, backend, target);
            isel.run();
        }

        static void runPreRAPasses(BE::Module& m, const BE::Targeting::TargetInstrAdapter* adapter)
        {
            BE::RV64::Passes::Lowering::FrameLoweringPass frameLowering;
            frameLowering.runOnModule(m);

            // 对实现了 mem2reg 优化的同学，还需完成 Phi Elimination
            BE::RV64::Passes::Lowering::PhiEliminationPass phiElim;
            phiElim.runOnModule(m, adapter);

            // 伪指令消解和移动合并
            BE::RV64::Passes::Lowering::PseudoInstLoweringPass pseudoLowering;
            pseudoLowering.runOnModule(m);
        }
        static void runRAPipeline(BE::Module& m, const BE::Targeting::RV64::RegInfo& regInfo)
        {
            BE::RA::LinearScanRA ls;
            ls.allocate(m, regInfo);
        }
        static void runPostRAPasses(BE::Module& m)
        {
            BE::RV64::Passes::Lowering::StackLoweringPass stackLowering;
            stackLowering.runOnModule(m);
        }
    }  // namespace

    void Target::runPipeline(ME::Module* ir, BE::Module* backend, std::ostream* out)
    {
        static BE::Targeting::RV64::InstrAdapter s_adapter;
        static BE::Targeting::RV64::RegInfo      s_regInfo;
        BE::Targeting::setTargetInstrAdapter(&s_adapter);

        runInstructionSelection(ir, backend, this);

        runPreRAPasses(*backend, &s_adapter);
        runRAPipeline(*backend, s_regInfo);
        runPostRAPasses(*backend);

        BE::RV64::CodeGen codegen(backend, *out);
        codegen.generateAssembly();
    }
}  // namespace BE::Targeting::RV64
