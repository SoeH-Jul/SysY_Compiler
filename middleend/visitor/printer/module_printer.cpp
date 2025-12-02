#include <middleend/visitor/printer/module_printer.h>
#include <middleend/module/ir_operand.h>
#include <set>

namespace ME
{
    void IRPrinter::visit(Module& module, std::ostream& os)
    {
        os << "; Function Declarations\n";
        for (auto& fdecl : module.funcDecls)
        {
            apply(*this, *fdecl, os);
            if (&fdecl != &module.funcDecls.back()) os << "\n";
        }
        os << "\n\n";

        os << "; Global Variable Declarations\n";
        for (auto& gdef : module.globalVars)
        {
            apply(*this, *gdef, os);
            if (&gdef != &module.globalVars.back()) os << "\n";
        }
        os << "\n\n";

        os << "; Function Definitions\n";
        for (auto& func : module.functions)
        {
            apply(*this, *func, os);
            if (&func != &module.functions.back()) os << "\n";
        }
    }
    void IRPrinter::visit(Function& func, std::ostream& os)
    {
        apply(*this, *func.funcDef, os);
        os << "\n{\n";
        
        // 收集所有被分支指令引用的块 ID
        std::set<size_t> referencedBlocks;
        for (auto& [id, block] : func.blocks)
        {
            for (auto* inst : block->insts)
            {
                if (inst->opcode == Operator::BR_COND)
                {
                    BrCondInst* brInst = static_cast<BrCondInst*>(inst);
                    if (brInst->trueTar->getType() == OperandType::LABEL)
                    {
                        LabelOperand* label = static_cast<LabelOperand*>(brInst->trueTar);
                        referencedBlocks.insert(label->lnum);
                    }
                    if (brInst->falseTar->getType() == OperandType::LABEL)
                    {
                        LabelOperand* label = static_cast<LabelOperand*>(brInst->falseTar);
                        referencedBlocks.insert(label->lnum);
                    }
                }
                else if (inst->opcode == Operator::BR_UNCOND)
                {
                    BrUncondInst* brInst = static_cast<BrUncondInst*>(inst);
                    if (brInst->target->getType() == OperandType::LABEL)
                    {
                        LabelOperand* label = static_cast<LabelOperand*>(brInst->target);
                        referencedBlocks.insert(label->lnum);
                    }
                }
                else if (inst->opcode == Operator::PHI)
                {
                    PhiInst* phiInst = static_cast<PhiInst*>(inst);
                    for (auto& [labelOp, valOp] : phiInst->incomingVals)
                    {
                        if (labelOp->getType() == OperandType::LABEL)
                        {
                            LabelOperand* label = static_cast<LabelOperand*>(labelOp);
                            referencedBlocks.insert(label->lnum);
                        }
                    }
                }
            }
        }
        
        // 打印所有块，如果块被引用但为空，至少打印块标签和ret指令
        for (auto& [id, block] : func.blocks)
        {
            if (block->insts.empty() && referencedBlocks.find(block->blockId) != referencedBlocks.end())
            {
                // 块被引用但为空，打印块标签和ret指令（LLVM IR要求基本块至少有一条指令）
                os << "Block" << block->blockId << ":" << block->getComment() << "\n";
                // 根据函数返回类型添加ret指令
                DataType retType = func.funcDef->retType;
                if (retType == DataType::VOID)
                {
                    os << "\tret void\n";
                }
                else if (retType == DataType::I32)
                {
                    os << "\tret i32 0\n";
                }
                else if (retType == DataType::F32)
                {
                    os << "\tret float 0.0\n";
                }
                else
                {
                    // 其他类型，默认返回0（i32）
                    os << "\tret i32 0\n";
                }
            }
            else
            {
                apply(*this, *block, os);
            }
        }
        os << "}\n";
    }
    void IRPrinter::visit(Block& block, std::ostream& os)
    {
        // 跳过空的基本块（没有指令的基本块会导致LLVM IR语法错误）
        // 但如果块被引用，会在 visit(Function&) 中处理
        if (block.insts.empty())
        {
            return;
        }
        os << "Block" << block.blockId << ":" << block.getComment() << "\n";
        for (auto& inst : block.insts)
        {
            os << "\t";
            apply(*this, *inst, os);
            os << "\n";
        }
    }
}  // namespace ME
