#include <backend/targets/riscv64/passes/lowering/phi_elimination.h>
#include <debug.h>
#include <algorithm>
#include <set>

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
        if (!cfg) return;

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

        struct Copy {
            Register dst;
            Operand* src;
        };

        std::map<std::pair<uint32_t, uint32_t>, std::vector<Copy>> edgeCopies;

        for (auto& [blockId, phiInsts] : blockPhis)
        {
            for (auto* phi : phiInsts)
            {
                for (const auto& [predId, incomingVal] : phi->incomingVals)
                {
                    edgeCopies[{predId, blockId}].push_back(Copy{phi->resReg, incomingVal});
                }
            }
        }

        auto cloneOperand = [](Operand* op) -> Operand* {
            if (!op) return op;
            if (auto* regOp = dynamic_cast<RegOperand*>(op)) return new RegOperand(regOp->reg);
            if (auto* i32Op = dynamic_cast<I32Operand*>(op)) return new I32Operand(i32Op->val);
            if (auto* f32Op = dynamic_cast<F32Operand*>(op)) return new F32Operand(f32Op->val);
            return op;
        };

        auto emitCopies = [&](BE::Block* block, std::deque<MInstruction*>::iterator insertPos,
                              const std::vector<Copy>& copies) {
            std::map<Register, Register> regCopies;

            for (const auto& c : copies)
            {
                if (auto* srcReg = dynamic_cast<RegOperand*>(c.src))
                {
                    if (srcReg->reg == c.dst) continue;
                    regCopies[c.dst] = srcReg->reg;
                }
                else
                {
                    auto* destOperand = new RegOperand(c.dst);
                    auto* srcOperand  = cloneOperand(c.src);
                    auto* copyInst    = BE::createMove(destOperand, srcOperand);
                    insertPos = block->insts.insert(insertPos, copyInst);
                    ++insertPos;
                }
            }

            while (!regCopies.empty())
            {
                std::set<Register> srcSet;
                for (const auto& [dst, src] : regCopies) srcSet.insert(src);

                auto it = regCopies.begin();
                for (; it != regCopies.end(); ++it)
                {
                    // Safe to emit when dst is not needed as a source later.
                    if (!srcSet.count(it->first)) break;
                }

                if (it == regCopies.end())
                {
                    auto cycle = regCopies.begin();
                    Register dst = cycle->first;
                    Register temp = getVReg(dst.dt);

                    auto* tmpDest = new RegOperand(temp);
                    // Save the old value of dst to break cycles safely.
                    auto* tmpSrc  = new RegOperand(dst);
                    auto* tmpMove = BE::createMove(tmpDest, tmpSrc);
                    insertPos = block->insts.insert(insertPos, tmpMove);
                    ++insertPos;

                    for (auto& [d, s] : regCopies)
                        if (s == dst) s = temp;
                }
                else
                {
                    Register dst = it->first;
                    Register src = it->second;
                    auto* destOperand = new RegOperand(dst);
                    auto* srcOperand  = new RegOperand(src);
                    auto* copyInst    = BE::createMove(destOperand, srcOperand);
                    insertPos = block->insts.insert(insertPos, copyInst);
                    ++insertPos;
                    regCopies.erase(it);
                }
            }
        };

        for (auto& [edge, copies] : edgeCopies)
        {
            uint32_t predId = edge.first;
            uint32_t succId = edge.second;
            auto* predBlock = cfg->blocks[predId];
            auto* succBlock = cfg->blocks[succId];
            if (!predBlock || !succBlock) continue;

            bool splitEdge = (predId < cfg->graph_id.size() && cfg->graph_id[predId].size() > 1);
            if (splitEdge)
            {
                uint32_t newId = cfg->max_label + 1;
                while (func->blocks.count(newId)) ++newId;
                cfg->max_label = newId;

                auto* newBlock = new BE::Block(newId);
                emitCopies(newBlock, newBlock->insts.end(), copies);
                newBlock->insts.push_back(createJInst(Operator::JAL, PR::x0, Label(static_cast<int>(succId), false)));
                func->blocks[newId] = newBlock;

                for (auto* inst : predBlock->insts)
                {
                    auto* ri = dynamic_cast<Instr*>(inst);
                    if (!ri || !ri->use_label) continue;
                    if (ri->label.jmp_label == static_cast<int>(succId))
                        ri->label = Label(static_cast<int>(newId), false);
                }
            }
            else
            {
                auto insertPos = predBlock->insts.end();
                if (!predBlock->insts.empty())
                {
                    // Insert copies at the end of the predecessor block, but before the
                    // terminator if there is one. For fallthrough blocks (no terminator),
                    // inserting before the last non-terminator instruction is incorrect.
                    auto* lastInst = predBlock->insts.back();
                    if (adapter->isUncondBranch(lastInst) || adapter->isCondBranch(lastInst) || adapter->isReturn(lastInst))
                        insertPos = std::prev(predBlock->insts.end());
                }
                emitCopies(predBlock, insertPos, copies);
            }
        }

        // 移除当前块中的所有Phi指令
        for (auto& [blockId, block] : cfg->blocks)
        {
            if (!block) continue;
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
