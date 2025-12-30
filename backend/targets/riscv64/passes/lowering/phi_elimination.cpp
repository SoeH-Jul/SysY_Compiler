#include <backend/targets/riscv64/passes/lowering/phi_elimination.h>
#include <debug.h>
#include <algorithm>

namespace BE::RV64::Passes::Lowering
{
    using namespace BE;
    using namespace BE::RV64;

    void PhiEliminationPass::runOnModule(BE::Module& module, const BE::Targeting::TargetInstrAdapter* adapter)
    {
        if (module.functions.empty()) return;
        for (auto* func : module.functions) runOnFunction(func, adapter);
    }

    void PhiEliminationPass::runOnFunction(BE::Function* func, const BE::Targeting::TargetInstrAdapter* adapter)
    {
        using namespace BE::MIR;

        // 构建CFG
        CFGBuilder builder(adapter);
        CFG* cfg = builder.buildCFGForFunction(func);

        // 收集所有基本块中的Phi指令
        std::map<uint32_t, std::vector<PhiInst*>> blockPhis;
        for (auto& blockEntry : cfg->blocks)
        {
            auto blockId   = blockEntry.first;
            auto* block    = blockEntry.second;
            auto& phiInsts = blockPhis[blockId];

            for (auto* inst : block->insts)
            {
                if (inst->kind == InstKind::PHI)
                {
                    phiInsts.push_back(static_cast<PhiInst*>(inst));
                }
            }
        }

        // 为每个基本块中的Phi指令执行消除
        for (auto& blockEntry : cfg->blocks)
        {
            auto blockId   = blockEntry.first;
            auto* block    = blockEntry.second;
            auto& phiInsts = blockPhis[blockId];

            // 处理当前块中的所有Phi指令
            for (auto* phi : phiInsts)
            {
                // 为每个前驱块插入拷贝指令
                for (const auto& [predId, incomingVal] : phi->incomingVals)
                {
                    auto* predBlock = cfg->blocks[predId];

                    // 创建拷贝指令：将incomingVal拷贝到phi->resReg
                    // 需要将Register包装成RegOperand*
                    auto* destOperand = new RegOperand(phi->resReg);
                    // 明确指定使用BE命名空间下的createMove函数
                    auto* copyInst = BE::createMove(destOperand, incomingVal);

                    // 将拷贝指令插入到前驱块的末尾（在最后一条指令之前，通常是跳转指令）
                    if (!predBlock->insts.empty())
                    {
                        predBlock->insts.insert(--predBlock->insts.end(), copyInst);
                    }
                    else
                    {
                        predBlock->insts.push_back(copyInst);
                    }
                }
            }

            // 移除当前块中的所有Phi指令
            // 使用std::remove_if算法结合erase方法，因为deque没有remove_if成员函数
            block->insts.erase(
                std::remove_if(block->insts.begin(), block->insts.end(),
                    [](const MInstruction* inst) {
                        return inst->kind == InstKind::PHI;
                    }),
                block->insts.end());
        }

        // 清理CFG
        delete cfg;
    }
}  // namespace BE::RV64::Passes::Lowering