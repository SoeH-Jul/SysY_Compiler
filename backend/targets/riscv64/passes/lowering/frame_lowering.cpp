#include "backend/targets/riscv64/rv64_defs.h"
#include <backend/targets/riscv64/passes/lowering/frame_lowering.h>
#include <debug.h>
#include <algorithm>

namespace BE::RV64::Passes::Lowering
{
    void FrameLoweringPass::runOnModule(BE::Module& module)
    {
        for (auto* func : module.functions) runOnFunction(func);
    }

    void FrameLoweringPass::runOnFunction(BE::Function* func)
    {
        // ============================================================================
        // TODO(已实现): Frame Lowering（参数搬运 + 初步栈布局）
        // ============================================================================
        if (!func || func->blocks.empty()) return;

        auto entryIt = func->blocks.begin();
        if (entryIt == func->blocks.end() || !entryIt->second) return;
        BE::Block* entryBlock = entryIt->second;

        const Register intArgRegs[8]   = {PR::a0, PR::a1, PR::a2, PR::a3, PR::a4, PR::a5, PR::a6, PR::a7};
        const Register floatArgRegs[8] = {PR::fa0, PR::fa1, PR::fa2, PR::fa3, PR::fa4, PR::fa5, PR::fa6, PR::fa7};

        size_t   intIdx       = 0;
        size_t   floatIdx     = 0;
        int      stackOffset  = 0;
        bool     hasStackArgs = false;
        Register stackBase    = PR::sp;  // updated to fp when we first spill args to stack

        std::vector<MInstruction*> argMoves;
        argMoves.reserve(func->params.size());

        auto emitStackLoad = [&](Register dst) {
            Operator loadOp;
            if (dst.dt == BE::F32)
                loadOp = Operator::FLW;
            else if (dst.dt == BE::F64)
                loadOp = Operator::FLD;
            else if (dst.dt == BE::I32)
                loadOp = Operator::LW;
            else
                loadOp = Operator::LD;

            argMoves.push_back(createIInst(loadOp, dst, stackBase, stackOffset));
            stackOffset += 8;
        };

        for (auto& vreg : func->params)
        {
            bool isFloat = (vreg.dt == BE::F32 || vreg.dt == BE::F64);
            if (isFloat)
            {
                if (floatIdx < 8)
                {
                    argMoves.push_back(createMove(new RegOperand(vreg), new RegOperand(floatArgRegs[floatIdx]), LOC_STR));
                    ++floatIdx;
                }
                else
                {
                    if (!hasStackArgs)
                    {
                        hasStackArgs = true;
                        stackBase    = PR::fp;  // use fp to access caller stack params; fp will be set in prologue
                    }
                    emitStackLoad(vreg);
                }
            }
            else
            {
                if (intIdx < 8)
                {
                    argMoves.push_back(createMove(new RegOperand(vreg), new RegOperand(intArgRegs[intIdx]), LOC_STR));
                    ++intIdx;
                }
                else
                {
                    if (!hasStackArgs)
                    {
                        hasStackArgs = true;
                        stackBase    = PR::fp;
                    }
                    emitStackLoad(vreg);
                }
            }
        }

        if (stackOffset > 0)
        {
            func->hasStackParam   = true;
        }

        for (auto it = argMoves.rbegin(); it != argMoves.rend(); ++it) entryBlock->insts.push_front(*it);

        func->stackSize = func->frameInfo.calculateOffsets();
    }

}  // namespace BE::RV64::Passes::Lowering
