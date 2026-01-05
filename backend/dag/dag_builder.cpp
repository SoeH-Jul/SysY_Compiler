/**
 * @file dag_builder.cpp
 * @brief DAGBuilder 的实现 - 将 LLVM IR 转换为 SelectionDAG
 *
 * 本文件实现了 DAGBuilder 类的所有 visit 方法，每个方法负责
 * 处理一种特定的 IR 指令，并创建相应的 DAG 节点。
 *
 * 核心设计：
 * 1. 值映射管理：通过 reg_value_map_ 维护 IR 虚拟寄存器到 DAG 节点的映射
 * 2. Chain 依赖管理：通过 currentChain_ 串联所有副作用操作
 * 3. 节点去重：所有节点创建都通过 SelectionDAG::getNode()，自动实现 CSE
 *
 * 关键方法：
 * - getValue(): 获取 IR 操作数对应的 DAG 节点
 * - setDef(): 记录 IR 指令的定义结果
 * - visit(XxxInst&): 为每种 IR 指令创建对应的 DAG 节点
 *
 * @brief 若有兴趣了解更多LLVM中DAG的具体内容，可参考
 * https://llvm.org/devmtg/2024-10/slides/tutorial/MacLean-Fargnoli-ABeginnersGuide-to-SelectionDAG.pdf
 * or
 * https://zhuanlan.zhihu.com/p/600170077
 */

#include <backend/dag/dag_builder.h>
#include <cstdint>
#include <debug.h>

namespace BE
{
    namespace DAG
    {
        static inline bool isFloatType(ME::DataType t) { return t == ME::DataType::F32 || t == ME::DataType::DOUBLE; }

        BE::DataType* DAGBuilder::mapType(ME::DataType t)
        {
            switch (t)
            {
                case ME::DataType::I1:
                case ME::DataType::I8:
                case ME::DataType::I32: return BE::I32;
                case ME::DataType::I64:
                case ME::DataType::PTR: return BE::I64;
                case ME::DataType::F32: return BE::F32;
                case ME::DataType::DOUBLE: return BE::F64;
                default: ERROR("Unsupported IR data type"); return BE::I32;
            }
        }

        void DAGBuilder::visit(ME::Module& module, SelectionDAG& dag)
        {
            // TODO(已实现): 遍历所有函数并构建 DAG
            for (auto* func : module.functions)
            {
                if (!func) continue;
                reg_value_map_.clear();
                apply(*this, *func, dag);
            }
        }
        void DAGBuilder::visit(ME::Function& func, SelectionDAG& dag)
        {
            // TODO(已实现): 依次遍历基本块，建立 Chain
            for (auto& [label, block] : func.blocks)
            {
                (void)label;
                if (!block) continue;
                apply(*this, *block, dag);
            }
        }

        SDValue DAGBuilder::getValue(ME::Operand* op, SelectionDAG& dag, BE::DataType* dtype)
        {
            if (!op) return SDValue();
            switch (op->getType())
            {
                case ME::OperandType::REG:
                {
                    ASSERT(dtype != nullptr && "dtype required for REG operands");

                    size_t id = op->getRegNum();
                    auto   it = reg_value_map_.find(id);
                    if (it != reg_value_map_.end()) return it->second;

                    SDValue v = dag.getRegNode(id, dtype);

                    reg_value_map_[id] = v;
                    return v;
                }
                case ME::OperandType::IMMEI32:
                {
                    auto imm = static_cast<ME::ImmeI32Operand*>(op)->value;
                    return dag.getConstantI64(imm, BE::I32);
                }
                case ME::OperandType::IMMEF32:
                {
                    auto imm = static_cast<ME::ImmeF32Operand*>(op)->value;
                    return dag.getConstantF32(imm, BE::F32);
                }
                case ME::OperandType::GLOBAL:
                {
                    // TODO(已实现): 将全局符号映射为 SYMBOL 节点并返回（参考原 TODO 提示）
                    auto* glob = static_cast<ME::GlobalOperand*>(op);
                    return dag.getSymNode(static_cast<unsigned>(ISD::SYMBOL), {BE::PTR}, {}, glob->name);
                }
                case ME::OperandType::LABEL:
                {
                    // TODO(已实现): 将标签操作数映射为 LABEL 节点（记录标签 id）
                    auto* label = static_cast<ME::LabelOperand*>(op);
                    return dag.getImmNode(static_cast<unsigned>(ISD::LABEL), {}, {},
                        static_cast<int64_t>(label->lnum));
                }
                default: ERROR("Unsupported IR operand in DAGBuilder"); return SDValue();
            }
        }

        void DAGBuilder::setDef(ME::Operand* res, const SDValue& val, SelectionDAG& dag)
        {
            if (!res || res->getType() != ME::OperandType::REG) return;
            if (!val.getNode()) return;

            size_t regId = res->getRegNum();
            auto*  node  = val.getNode();

            if (node->hasIRRegId() && node->getIRRegId() != regId)
            {
                auto  vt   = node->getNumValues() > 0 ? node->getValueType(0) : BE::I64;
                auto  copy = dag.getNodeNoCSE(static_cast<unsigned>(ISD::COPY), {vt}, {val});
                copy.getNode()->setIRRegId(regId);
                reg_value_map_[regId] = copy;
                return;
            }

            reg_value_map_[regId] = val;
            node->setIRRegId(regId);
        }

        uint32_t DAGBuilder::mapArithmeticOpcode(ME::Operator op, bool isFloat)
        {
            if (isFloat)
            {
                // TODO(已实现): 补全浮点算术到 ISD 的映射（FSUB、FMUL、FDIV 等）
                switch (op)
                {
                    case ME::Operator::FADD: return static_cast<uint32_t>(ISD::FADD);
                    case ME::Operator::FSUB: return static_cast<uint32_t>(ISD::FSUB);
                    case ME::Operator::FMUL: return static_cast<uint32_t>(ISD::FMUL);
                    case ME::Operator::FDIV: return static_cast<uint32_t>(ISD::FDIV);
                    default:
                        return static_cast<uint32_t>(ISD::FADD);
                }
            }
            // TODO(已实现): 补全整数算术到 ISD 的映射（SUB/MUL/DIV/MOD/SHL/ASHR/LSHR/AND/XOR 等）
            switch (op)
            {
                case ME::Operator::ADD: return static_cast<uint32_t>(ISD::ADD);
                case ME::Operator::SUB: return static_cast<uint32_t>(ISD::SUB);
                case ME::Operator::MUL: return static_cast<uint32_t>(ISD::MUL);
                case ME::Operator::DIV: return static_cast<uint32_t>(ISD::DIV);
                case ME::Operator::MOD: return static_cast<uint32_t>(ISD::MOD);
                case ME::Operator::SHL: return static_cast<uint32_t>(ISD::SHL);
                case ME::Operator::ASHR: return static_cast<uint32_t>(ISD::ASHR);
                case ME::Operator::LSHR: return static_cast<uint32_t>(ISD::LSHR);
                case ME::Operator::BITAND: return static_cast<uint32_t>(ISD::AND);
                case ME::Operator::BITXOR: return static_cast<uint32_t>(ISD::XOR);
                default:
                    // TODO(已实现): 之前提示的整数算术映射已覆盖常见 opcode
                    return static_cast<uint32_t>(ISD::ADD);
            }
        }

        void DAGBuilder::visit(ME::Block& block, SelectionDAG& dag)
        {
            currentChain_ = dag.getNode(static_cast<unsigned>(ISD::ENTRY_TOKEN), {BE::TOKEN}, {});
            for (auto* inst : block.insts) apply(*this, *inst, dag);
        }

        void DAGBuilder::visit(ME::RetInst& inst, SelectionDAG& dag)
        {
            std::vector<SDValue> ops;

            // 结合此处考虑 currentChain_ 的作用是什么
            ops.push_back(currentChain_);

            if (inst.res == nullptr)
            {
                dag.getNode(static_cast<unsigned>(ISD::RET), {}, ops);
                return;
            }

            if (inst.res->getType() == ME::OperandType::IMMEI32)
            {
                auto v = dag.getNode(static_cast<unsigned>(ISD::CONST_I32), {I32}, {});
                v.getNode()->setImmI64(static_cast<ME::ImmeI32Operand*>(inst.res)->value);
                ops.push_back(v);
            }
            else if (inst.res->getType() == ME::OperandType::IMMEF32)
            {
                auto v = dag.getNode(static_cast<unsigned>(ISD::CONST_F32), {F32}, {});
                v.getNode()->setImmF32(static_cast<ME::ImmeF32Operand*>(inst.res)->value);
                ops.push_back(v);
            }
            else if (inst.res->getType() == ME::OperandType::REG)
            {
                auto v = getValue(inst.res, dag, mapType(inst.rt));
                ops.push_back(v);
            }
            else
                ERROR("Unsupported return operand type in DAGBuilder");

            dag.getNode(static_cast<unsigned>(ISD::RET), {}, ops);
        }

        void DAGBuilder::visit(ME::LoadInst& inst, SelectionDAG& dag)
        {
            auto    vt  = mapType(inst.dt);
            SDValue ptr = getValue(inst.ptr, dag, BE::PTR);
            // LOAD: (Chain, Address) -> (Value, Chain)
            SDValue node = dag.getNode(static_cast<unsigned>(ISD::LOAD), {vt, BE::TOKEN}, {currentChain_, ptr});
            setDef(inst.res, SDValue(node.getNode(), 0), dag);  // Value is result #0
            currentChain_ = SDValue(node.getNode(), 1);    // Chain is result #1
        }

        void DAGBuilder::visit(ME::StoreInst& inst, SelectionDAG& dag)
        {
            // 任务：生成 STORE 节点并维护 Chain
            // 要求：
            // 1) 计算 val 与 ptr 的 SDValue：val = getValue(..., mapType(inst.dt))，ptr = getValue(..., BE::PTR)
            // 2) 生成 STORE 节点：结果类型为 {TOKEN}，操作数顺序为 {currentChain_, val, ptr}
            // 3) 更新 currentChain_ = storeNode
            // TODO(已实现): 以下实现已按要求构建 STORE 节点并串联 Chain
            auto    vt  = mapType(inst.dt);
            SDValue val = getValue(inst.val, dag, vt);
            SDValue ptr = getValue(inst.ptr, dag, BE::PTR);

            SDValue node = dag.getNode(static_cast<unsigned>(ISD::STORE), {BE::TOKEN}, {currentChain_, val, ptr});
            currentChain_ = node;
        }

        void DAGBuilder::visit(ME::ArithmeticInst& inst, SelectionDAG& dag)
        {
            bool     f    = isFloatType(inst.dt);
            auto     vt   = mapType(inst.dt);
            SDValue  lhs  = getValue(inst.lhs, dag, vt);
            SDValue  rhs  = getValue(inst.rhs, dag, vt);
            uint32_t opc  = mapArithmeticOpcode(inst.opcode, f);
            SDValue  node = dag.getNode(opc, {vt}, {lhs, rhs});
            setDef(inst.res, node, dag);
        }

        void DAGBuilder::visit(ME::IcmpInst& inst, SelectionDAG& dag)
        {
            // 任务：生成 ICMP 节点，结果类型为 I32，携带比较条件 imm
            // 提示：lhs/rhs 用 I32 作为 dtype；setImmI64(static_cast<int64_t>(inst.cond))
            // TODO(已实现): 创建 ICMP 节点并记录条件
            auto    vt   = mapType(inst.dt);
            SDValue lhs  = getValue(inst.lhs, dag, vt);
            SDValue rhs  = getValue(inst.rhs, dag, vt);
            SDValue node = dag.getNode(static_cast<unsigned>(ISD::ICMP), {BE::I32}, {lhs, rhs});
            node.getNode()->setImmI64(static_cast<int64_t>(inst.cond));
            setDef(inst.res, node, dag);
        }

        void DAGBuilder::visit(ME::FcmpInst& inst, SelectionDAG& dag)
        {
            // 任务：生成 FCMP 节点，结果类型为 I32，携带浮点比较条件 imm
            // 提示：lhs/rhs 用 F32 作为 dtype
            // TODO(已实现): 映射到 ISD::FCMP 并记录比较条件
            auto    operandTy = mapType(inst.dt);
            SDValue lhs       = getValue(inst.lhs, dag, operandTy);
            SDValue rhs       = getValue(inst.rhs, dag, operandTy);
            SDValue node      = dag.getNode(static_cast<unsigned>(ISD::FCMP), {BE::I32}, {lhs, rhs});
            node.getNode()->setImmI64(static_cast<int64_t>(inst.cond));
            setDef(inst.res, node, dag);
        }

        void DAGBuilder::visit(ME::AllocaInst& inst, SelectionDAG& dag)
        {
            size_t dest_id = static_cast<ME::RegOperand*>(inst.res)->getRegNum();

            DataType* ptr_ty = BE::I64;
            SDValue   v      = dag.getFrameIndexNode(static_cast<int>(dest_id), ptr_ty);

            v.getNode()->setIRRegId(dest_id);

            reg_value_map_[dest_id] = v;
        }

        void DAGBuilder::visit(ME::BrCondInst& inst, SelectionDAG& dag)
        {
            // 任务：生成 BRCOND 节点
            // 要求：操作数顺序 [cond(I32), trueLabel(LABEL), falseLabel(LABEL)]
            // 注意：LABEL 节点请通过 getValue(label, dag) 获取
            // TODO(已实现): 构造条件分支节点并串联 Chain
            SDValue cond = getValue(inst.cond, dag, BE::I32);
            SDValue tLbl = getValue(inst.trueTar, dag, nullptr);
            SDValue fLbl = getValue(inst.falseTar, dag, nullptr);
            dag.getNode(static_cast<unsigned>(ISD::BRCOND), {}, {cond, tLbl, fLbl});
        }

        void DAGBuilder::visit(ME::BrUncondInst& inst, SelectionDAG& dag)
        {
            // 任务：生成无条件分支 BR 节点，操作数为目标 LABEL
            // TODO(已实现): 生成 BR 节点并使用 LABEL 目标
            SDValue target = getValue(inst.target, dag, nullptr);
            dag.getNode(static_cast<unsigned>(ISD::BR), {}, {target});
        }

        void DAGBuilder::visit(ME::GlbVarDeclInst& inst, SelectionDAG& dag)
        {
            (void)inst;
            (void)dag;
            ERROR("GlbVarDeclInst should not appear in DAGBuilder");
        }

        void DAGBuilder::visit(ME::CallInst& inst, SelectionDAG& dag)
        {
            // 任务：生成 CALL 节点并维护 Chain
            // 步骤：
            // 1) ops 以 currentChain_ 开头 （考虑为什么？）
            // 2) 追加 callee 符号：dag.getSymNode(ISD::SYMBOL, {BE::PTR}, {}, inst.funcName)
            // 3) 依次追加所有参数（用 mapType 推导参数类型作为 dtype）
            // 4) 有返回值：结果类型为 vt，setDef，并更新 currentChain_ = node
            //    无返回值：结果类型为 {}，同样更新 currentChain_
            // TODO(已实现): 按上述步骤构建 CALL 节点
            std::vector<SDValue> ops;
            ops.push_back(currentChain_);
            ops.push_back(dag.getSymNode(static_cast<unsigned>(ISD::SYMBOL), {BE::PTR}, {}, inst.funcName));

            for (auto& [argType, argOp] : inst.args)
            {
                BE::DataType* vt = mapType(argType);
                ops.push_back(getValue(argOp, dag, vt));
            }

            if (inst.res)
            {
                auto    vt   = mapType(inst.retType);
                SDValue node = dag.getNode(static_cast<unsigned>(ISD::CALL), {vt, BE::TOKEN}, ops);
                setDef(inst.res, SDValue(node.getNode(), 0), dag);
                currentChain_ = SDValue(node.getNode(), 1);
            }
            else
            {
                SDValue node = dag.getNode(static_cast<unsigned>(ISD::CALL), {BE::TOKEN}, ops);
                currentChain_ = node;
            }
        }

        void DAGBuilder::visit(ME::FuncDeclInst& inst, SelectionDAG& dag)
        {
            (void)inst;
            (void)dag;
            ERROR("FuncDeclInst should not appear in DAGBuilder");
        }
        void DAGBuilder::visit(ME::FuncDefInst& inst, SelectionDAG& dag)
        {
            (void)inst;
            (void)dag;
            ERROR("FuncDefInst should not appear in DAGBuilder");
        }

        [[maybe_unused]]
        static inline int elemByteSize(ME::DataType t)
        {
            switch (t)
            {
                case ME::DataType::I1:
                case ME::DataType::I8:
                case ME::DataType::I32: return 4;
                case ME::DataType::I64:
                case ME::DataType::PTR: return 8;
                case ME::DataType::F32: return 4;
                case ME::DataType::DOUBLE: return 8;
                default: return 4;
            }
        }

        void DAGBuilder::visit(ME::GEPInst& inst, SelectionDAG& dag)
        {
            // 任务：实现 GEP 到地址计算 DAG 的转换
            // 要求：
            // 1) 取 base 指针（BE::PTR）
            // 2) 将各维度下标组合为元素偏移（必要时做 ZEXT 到 I64），再乘以元素字节大小，最后与基址相加
            // 3) 产出 BE::PTR 类型的地址结果并 setDef
            // TODO(已实现): 按上述要求构造 base + scaled offset
            SDValue base = getValue(inst.basePtr, dag, BE::PTR);
            SDValue addr = base;

            int64_t stride = elemByteSize(inst.dt);
            for (int dim : inst.dims)
                if (dim > 0) stride *= dim;

            for (size_t i = 0; i < inst.idxs.size(); ++i)
            {
                ME::Operand* idxOp = inst.idxs[i];
                if (!idxOp) continue;

                SDValue idxVal;
                if (idxOp->getType() == ME::OperandType::IMMEI32)
                {
                    int imm = static_cast<ME::ImmeI32Operand*>(idxOp)->value;
                    idxVal  = dag.getConstantI64(static_cast<int64_t>(imm), BE::I64);
                }
                else
                {
                    idxVal = getValue(idxOp, dag, BE::I64);
                }

                SDValue strideVal = dag.getConstantI64(stride, BE::I64);
                SDValue offset    = dag.getNode(static_cast<unsigned>(ISD::MUL), {BE::I64}, {idxVal, strideVal});
                addr              = dag.getNode(static_cast<unsigned>(ISD::ADD), {BE::PTR}, {addr, offset});

                if (i < inst.dims.size() && inst.dims[i] > 0)
                    stride /= inst.dims[i];
            }

            setDef(inst.res, addr, dag);
        }

        void DAGBuilder::visit(ME::ZextInst& inst, SelectionDAG& dag)
        {
            // 任务：实现零扩展 ZEXT（from -> to）
            // 提示：结果类型用 mapType(inst.to)
            // TODO(已实现): 根据原先提示生成 ZEXT 节点
            auto    dstTy = mapType(inst.to);
            auto    srcTy = mapType(inst.from);
            SDValue val   = getValue(inst.src, dag, srcTy);
            SDValue node  = dag.getNode(static_cast<unsigned>(ISD::ZEXT), {dstTy}, {val});
            setDef(inst.dest, node, dag);
        }

        void DAGBuilder::visit(ME::SI2FPInst& inst, SelectionDAG& dag)
        {
            // 任务：实现 SITOFP（有符号整型到浮点）
            // TODO(已实现): 将整数转换为浮点（SysY 中约定 I32 -> F32）
            auto    dstTy = BE::F32;
            auto    srcTy = BE::I32;
            SDValue val   = getValue(inst.src, dag, srcTy);
            SDValue node  = dag.getNode(static_cast<unsigned>(ISD::SITOFP), {dstTy}, {val});
            setDef(inst.dest, node, dag);
        }

        void DAGBuilder::visit(ME::FP2SIInst& inst, SelectionDAG& dag)
        {
            // 任务：实现 FPTOSI（浮点到有符号整型）
            // TODO(已实现): 将浮点值转换为整型（SysY 中约定 F32 -> I32）
            auto    dstTy = BE::I32;
            auto    srcTy = BE::F32;
            SDValue val   = getValue(inst.src, dag, srcTy);
            SDValue node  = dag.getNode(static_cast<unsigned>(ISD::FPTOSI), {dstTy}, {val});
            setDef(inst.dest, node, dag);
        }

        void DAGBuilder::visit(ME::PhiInst& inst, SelectionDAG& dag)
        {
            // 任务：为 PHI 构造操作数列表（成对的 LABEL 与 VALUE），结果类型为 mapType(inst.dt)
            // 提示：ops 形如 [LABEL0, VAL0, LABEL1, VAL1, ...]
            // TODO(已实现): 构建 PHI 节点并 setDef
            auto vt = mapType(inst.dt);
            std::vector<SDValue> ops;
            for (auto& [labelOp, valOp] : inst.incomingVals)
            {
                SDValue label = getValue(labelOp, dag, nullptr);
                SDValue value = getValue(valOp, dag, vt);
                ops.push_back(label);
                ops.push_back(value);
            }
            SDValue node = dag.getNode(static_cast<unsigned>(ISD::PHI), {vt}, ops);
            setDef(inst.res, node, dag);
        }

    }  // namespace DAG
}  // namespace BE
