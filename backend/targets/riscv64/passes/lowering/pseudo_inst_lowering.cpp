#include <backend/targets/riscv64/passes/lowering/pseudo_inst_lowering.h>
#include <backend/mir/m_instruction.h>
#include <backend/targets/riscv64/rv64_defs.h>
#include <debug.h>
#include <algorithm>
#include <cstring>

namespace BE::RV64::Passes::Lowering
{
    namespace
    {
        inline bool imm12(int imm) { return imm >= -2048 && imm <= 2047; }
    }

    void PseudoInstLoweringPass::runOnModule(BE::Module& module)
    {
        for (auto* func : module.functions)
        {
            runOnFunction(func);
        }
    }

    void PseudoInstLoweringPass::runOnFunction(BE::Function* func)
    {
        if (!func || func->blocks.empty()) return;

        for (auto& [bid, block] : func->blocks)
        {
            if (!block) continue;

            // 先合并移动指令，减少需要消解的指令数量
            mergeMoves(block);

            // 然后消解伪指令
            lowerPseudoInsts(block);
        }
    }

    void PseudoInstLoweringPass::mergeMoves(BE::Block* block)
    {
        if (!block || block->insts.empty()) return;

        auto it = block->insts.begin();
        while (it != block->insts.end())
        {
            // 查找连续的移动指令链
            auto currentMove = dynamic_cast<BE::MoveInst*>(*it);
            if (!currentMove) {
                ++it;
                continue;
            }

            // 检查是否可以合并
            auto nextIt = std::next(it);
            while (nextIt != block->insts.end())
            {
                auto nextMove = dynamic_cast<BE::MoveInst*>(*nextIt);
                if (!nextMove) break;

                // 检查是否是同一寄存器的连续移动
                auto currentDest = dynamic_cast<BE::RegOperand*>(currentMove->dest);
                auto nextSrc = dynamic_cast<BE::RegOperand*>(nextMove->src);
                if (!currentDest || !nextSrc) break;

                if (currentDest->reg == nextSrc->reg)
                {
                    // 合并移动指令：将currentMove的源直接指向nextMove的目标
                    currentMove->dest = nextMove->dest;
                    
                    // 删除中间的移动指令
                    BE::MInstruction::delInst(*nextIt);
                    nextIt = block->insts.erase(nextIt);
                }
                else
                {
                    break;
                }
            }

            ++it;
        }
    }

    void PseudoInstLoweringPass::lowerPseudoInsts(BE::Block* block)
    {
        if (!block || block->insts.empty()) return;

        for (auto it = block->insts.begin(); it != block->insts.end();)
        {
            auto* inst = *it;

            // 处理移动伪指令
            if (auto* moveInst = dynamic_cast<BE::MoveInst*>(inst))
            {
                // 将MoveInst转换为RV64的实际指令
                auto* srcRegOp = dynamic_cast<BE::RegOperand*>(moveInst->src);
                auto* dstRegOp = dynamic_cast<BE::RegOperand*>(moveInst->dest);
                auto* srcImmI32 = dynamic_cast<BE::I32Operand*>(moveInst->src);
                auto* srcImmF32 = dynamic_cast<BE::F32Operand*>(moveInst->src);

                if (srcRegOp && dstRegOp)
                {
                    // 在RISC-V中，移动指令可以用ADDI指令实现（将源寄存器的值加上0）
                    auto* realMove = createIInst(BE::RV64::Operator::ADDI, dstRegOp->reg, srcRegOp->reg, 0);
                    
                    // 替换伪指令
                    BE::MInstruction::delInst(*it);
                    *it = realMove;
                    ++it;
                }
                else if (srcImmI32 && dstRegOp)
                {
                    int imm = srcImmI32->val;
                    BE::RV64::Instr* realMove = nullptr;
                    if (imm12(imm))
                        realMove = createIInst(BE::RV64::Operator::ADDI, dstRegOp->reg, PR::x0, imm);
                    else
                        realMove = createUInst(BE::RV64::Operator::LI, dstRegOp->reg, imm);

                    BE::MInstruction::delInst(*it);
                    *it = realMove;
                    ++it;
                }
                else if (srcImmF32 && dstRegOp)
                {
                    uint32_t bits = 0;
                    float    val  = srcImmF32->val;
                    memcpy(&bits, &val, sizeof(float));

                    Register tmp = getVReg(BE::I32);
                    auto* liInst = createUInst(BE::RV64::Operator::LI, tmp, static_cast<int>(bits));
                    auto* fmvInst = createR2Inst(BE::RV64::Operator::FMV_W_X, dstRegOp->reg, tmp);

                    BE::MInstruction::delInst(*it);
                    *it = liInst;
                    ++it;
                    it = block->insts.insert(it, fmvInst);
                    ++it;
                }
                else
                {
                    // 如果不是寄存器到寄存器的移动，暂时保留
                    ++it;
                }
            }
            else
            {
                // 其他类型的指令，直接跳过
                ++it;
            }
        }
    }
}
