#include <backend/targets/riscv64/isel/rv64_dag_isel.h>
#include <backend/target/target.h>
#include <backend/dag/selection_dag.h>
#include <backend/dag/isd.h>
#include <backend/dag/dag_builder.h>
#include <backend/targets/riscv64/dag/rv64_dag_legalize.h>
#include <backend/targets/riscv64/rv64_defs.h>
#include <middleend/module/ir_instruction.h>
#include <middleend/module/ir_function.h>
#include <debug.h>
#include <transfer.h>
#include <queue>
#include <functional>
#include <unordered_set>
#include <algorithm>

namespace
{
    inline BE::DataType* mapMEType(ME::DataType t)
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
            default: return BE::I32;
        }
    }

    inline size_t mapMETypeSize(ME::DataType t)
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
}  // namespace

namespace BE::RV64
{
    [[maybe_unused]]static inline bool imm12(int imm) { return imm >= -2048 && imm <= 2047; }

    std::vector<const DAG::SDNode*> DAGIsel::scheduleDAG(const DAG::SelectionDAG& dag)
    {
        // ============================================================================
        // TODO(已实现): DAG 调度，生成拓扑序
        // ============================================================================
        std::vector<const DAG::SDNode*>         ordered;
        std::unordered_set<const DAG::SDNode*>  visited;
        std::function<void(const DAG::SDNode*)> dfs = [&](const DAG::SDNode* node) {
            if (!node || visited.count(node)) return;
            visited.insert(node);
            for (size_t i = 0; i < node->getNumOperands(); ++i)
            {
                DAG::SDValue operand = node->getOperand(i);
                dfs(operand.getNode());
            }
            ordered.push_back(node);
        };

        for (const auto* node : dag.getNodes()) dfs(node);
        return ordered;
    }

    void DAGIsel::allocateRegistersForNode(const DAG::SDNode* node)
    {
        // ============================================================================
        // 为调度后的 DAG 节点预分配虚拟寄存器
        // ============================================================================
        //
        // 为什么需要：
        // - 在指令选择前，先为每个计算结果分配虚拟寄存器
        // - 确保跨基本块的值（如 PHI 操作数）使用一致的寄存器映射
        // - 分离"分配"与"使用"两个阶段，简化后续的指令生成逻辑
        //
        // 策略：
        // - 若节点对应 IR 寄存器，复用 IR 寄存器映射
        // - 否则分配临时虚拟寄存器
        // - 常量、LABEL、SYMBOL 等叶子节点按需实例化，无需预分配

        if (node->getNumValues() == 0) return;

        auto opcode = static_cast<DAG::ISD>(node->getOpcode());

        if (opcode == DAG::ISD::LABEL || opcode == DAG::ISD::SYMBOL || opcode == DAG::ISD::CONST_I32 ||
            opcode == DAG::ISD::CONST_I64 || opcode == DAG::ISD::CONST_F32 || opcode == DAG::ISD::FRAME_INDEX)
            return;

        BE::DataType* dt = node->getValueType(0);
        Register      vreg;

        if (node->hasIRRegId())
            vreg = getOrCreateVReg(node->getIRRegId(), dt);
        else
            vreg = getVReg(dt);

        nodeToVReg_[node] = vreg;
    }

    Register DAGIsel::getOperandReg(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // 操作数获取：统一的实例化入口
        // ============================================================================
        //
        // 作用：为 DAG 节点返回或实例化对应的寄存器
        //
        // 为什么需要：
        // - 指令选择时，需要将 DAG 节点（抽象）映射到寄存器（具体）
        // - 常量、地址节点在首次使用时才生成指令，这可以避免为未使用的常量生成无用指令
        // - 统一处理已分配寄存器、IR 寄存器映射、按需实例化三种情况

        if (!node) ERROR("Cannot get register for null node");

        auto opcode = static_cast<DAG::ISD>(node->getOpcode());

        auto it = nodeToVReg_.find(node);
        if (it != nodeToVReg_.end()) return it->second;

        if (opcode == DAG::ISD::REG && node->hasIRRegId())
            return getOrCreateVReg(node->getIRRegId(), node->getNumValues() > 0 ? node->getValueType(0) : BE::I64);

        if (opcode == DAG::ISD::CONST_I32 || opcode == DAG::ISD::CONST_I64)
        {
            // IMPORTANT: the CONST opcode does not always match the value type.
            // After legalization, an i32 constant may appear as CONST_I64 with i32 VT.
            // Always materialize the constant in a register whose DataType matches the node VT.
            DataType* dt = (node->getNumValues() > 0 && node->getValueType(0))
                               ? node->getValueType(0)
                               : ((opcode == DAG::ISD::CONST_I32) ? BE::I32 : BE::I64);
            Register  destReg = getVReg(dt);
            int64_t   imm     = node->hasImmI64() ? node->getImmI64() : 0;

            m_block->insts.push_back(createMove(new RegOperand(destReg), static_cast<int>(imm), LOC_STR));

            nodeToVReg_[node] = destReg;
            return destReg;
        }

        if (opcode == DAG::ISD::CONST_F32)
        {
            Register destReg = getVReg(BE::F32);

            if (node->hasImmF32())
            {
                float    f_val = node->getImmF32();
                uint32_t bits;
                memcpy(&bits, &f_val, sizeof(float));
                Register tempReg = getVReg(BE::I32);
                m_block->insts.push_back(createMove(new RegOperand(tempReg), static_cast<int>(bits), LOC_STR));
                m_block->insts.push_back(createR2Inst(Operator::FMV_W_X, destReg, tempReg));
            }

            nodeToVReg_[node] = destReg;
            return destReg;
        }

        if (opcode == DAG::ISD::FRAME_INDEX || opcode == DAG::ISD::SYMBOL) return materializeAddress(node, m_block);

        ERROR("Node not scheduled or cannot be materialized: %s",
            DAG::toString(static_cast<DAG::ISD>(node->getOpcode())));
        return Register();
    }

    Register DAGIsel::materializeAddress(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // 地址实例化：使用者负责实例化
        // ============================================================================
        //
        // 作用：将地址节点（FRAME_INDEX/SYMBOL）实例化为寄存器
        //
        // 为什么需要：
        // - 地址节点本身不生成独立的指令，而是由使用者（LOAD/STORE/ADD）决定如何实例化
        // - FRAME_INDEX 需要生成抽象的 FrameIndexOperand，由后续 Pass 替换为实际偏移
        // - SYMBOL 需要生成 LA 伪指令加载全局变量地址

        if (!node) ERROR("Cannot materialize null address");

        auto opcode = static_cast<DAG::ISD>(node->getOpcode());

        if (opcode == DAG::ISD::FRAME_INDEX && node->hasFrameIndex())
        {
            Register addrReg = getVReg(BE::I64);

            Instr* addr_inst = createIInst(Operator::ADDI, addrReg, PR::sp, new FrameIndexOperand(node->getFrameIndex()));
            m_block->insts.push_back(addr_inst);

            return addrReg;
        }

        if (opcode == DAG::ISD::SYMBOL && node->hasSymbol())
        {
            Register addrReg = getVReg(BE::I64);
            // Check if symbol refers to a global variable and mangle it
            std::string symName = node->getSymbol();
            for (auto* gv : m_backend_module->globals)
            {
                if (gv->name == "_global_" + symName)
                {
                    symName = "_global_" + symName;
                    break;
                }
            }
            Label    symbolLabel(symName, false, true);
            m_block->insts.push_back(createUInst(Operator::LA, addrReg, symbolLabel));
            return addrReg;
        }

        auto it = nodeToVReg_.find(node);
        if (it != nodeToVReg_.end()) return it->second;

        if (opcode == DAG::ISD::REG && node->hasIRRegId())
            return getOrCreateVReg(node->getIRRegId(), node->getNumValues() > 0 ? node->getValueType(0) : BE::I64);

        ERROR("Cannot materialize address for opcode: %s", DAG::toString(opcode));
    }

    int DAGIsel::dataTypeSize(BE::DataType* dt)
    {
        if (dt == BE::I32 || dt == BE::F32) return 4;
        if (dt == BE::I64 || dt == BE::F64 || dt == BE::PTR) return 8;
        return 4;
    }

    Register DAGIsel::getOrCreateVReg(size_t ir_reg_id, BE::DataType* dt)
    {
        auto it = ctx_.vregMap.find(ir_reg_id);
        if (it != ctx_.vregMap.end())
        {
            if (it->second.dt == dt) return it->second;

            // 如果进入到这个分支，说明类型不匹配
            // 这个问题在 ARM 中需要插入类型转化
            // 但 RISC-V 中对寄存器宽度没有要求，所以这里直接返回也可以
            return it->second;
        }

        Register vreg           = getVReg(dt);
        ctx_.vregMap[ir_reg_id] = vreg;
        return vreg;
    }

    void DAGIsel::importGlobals()
    {
        // ============================================================================
        // TODO: 导入全局变量
        // ============================================================================
        //
        // 作用：
        // 将 IR 模块中的全局变量转换为后端的 GlobalVariable 对象。
        //
        // 为什么需要：
        // - 全局变量需在生成的汇编中声明和初始化
        // - 需转换类型（ME::DataType → BE::DataType）
        // - 需处理初始化值（标量 vs 数组）
        //
        // 关键点：
        // - 遍历 ir_module_->globalVars
        // - 创建 BE::GlobalVariable 对象
        // - 处理数组维度（arrayDims）与初始值（initList/init）
        // - 浮点数需位转换（FLOAT_TO_INT_BITS）

        // TODO(已实现): 遍历 IR 全局变量并转换到 BE::Module
        if (!ir_module_ || !m_backend_module) return;

        for (auto* gv : ir_module_->globalVars)
        {
            if (!gv) continue;

            auto* type   = mapMEType(gv->dt);
            // Mangle global variable names to avoid conflict with register names (e.g. a0, t0)
            auto* global = new BE::GlobalVariable(type, "_global_" + gv->name);

            global->dims = gv->initList.arrayDims;

            auto pushScalar = [&](int value) { global->initVals.push_back(value); };

            if (gv->init)
            {
                switch (gv->init->getType())
                {
                    case ME::OperandType::IMMEI32:
                    {
                        auto* imm = static_cast<ME::ImmeI32Operand*>(gv->init);
                        pushScalar(imm->value);
                        break;
                    }
                    case ME::OperandType::IMMEF32:
                    {
                        auto* imm = static_cast<ME::ImmeF32Operand*>(gv->init);
                        pushScalar(static_cast<int>(FLOAT_TO_INT_BITS(imm->value)));
                        break;
                    }
                    default: break;
                }
            }
            else if (!gv->initList.initList.empty())
            {
                bool isFloat = (gv->dt == ME::DataType::F32 || gv->dt == ME::DataType::DOUBLE);
                for (const auto& val : gv->initList.initList)
                {
                    if (isFloat)
                        pushScalar(static_cast<int>(FLOAT_TO_INT_BITS(val.getFloat())));
                    else
                        pushScalar(val.getInt());
                }
            }

            m_backend_module->globals.push_back(global);
        }
    }

    void DAGIsel::collectAllocas(ME::Function* ir_func)
    {
        // ============================================================================
        // TODO: 收集函数中的所有 alloca 并注册到 frameInfo
        // ============================================================================
        //
        // 作用：
        // 遍历函数的所有 IR 指令，找到所有 ALLOCA 指令，计算其需要的栈空间大小，
        // 并在函数级别的栈帧管理中为其分配槽位。

        // TODO(已实现): 遍历所有 ALLOCA 并登记 FrameIndex
        if (!ir_func || !ctx_.mfunc) return;

        for (auto& [label, block] : ir_func->blocks)
        {
            if (!block) continue;
            for (auto* inst : block->insts)
            {
                if (!inst || inst->opcode != ME::Operator::ALLOCA) continue;
                auto* allocaInst = static_cast<ME::AllocaInst*>(inst);
                if (!allocaInst->res) continue;

                size_t irRegId  = allocaInst->res->getRegNum();
                size_t totalSz  = mapMETypeSize(allocaInst->dt);
                for (int dim : allocaInst->dims)
                {
                    if (dim > 0) totalSz *= static_cast<size_t>(dim);
                }

                ctx_.mfunc->frameInfo.createLocalObject(irRegId, static_cast<int>(totalSz));
                ctx_.allocaFI[irRegId] = static_cast<int>(irRegId);
            }
        }
    }

    void DAGIsel::setupParameters(ME::Function* ir_func)
    {
        // ============================================================================
        // TODO: 为函数参数创建虚拟寄存器
        // ============================================================================
        //
        // 作用：
        // 遍历 IR 函数定义中的所有参数，为每个参数分配虚拟寄存器，并记录参数的虚拟寄存器映射关系

        // TODO(已实现): 记录函数参数的虚拟寄存器映射
        if (!ir_func || !ir_func->funcDef || !ctx_.mfunc) return;

        ctx_.mfunc->params.clear();

        for (auto& [type, operand] : ir_func->funcDef->argRegs)
        {
            if (!operand || operand->getType() != ME::OperandType::REG) continue;
            size_t irRegId = operand->getRegNum();
            BE::DataType* dt = mapMEType(type);
            Register      v  = getOrCreateVReg(irRegId, dt);
            ctx_.mfunc->params.push_back(v);
        }
    }

    void DAGIsel::selectCopy(const DAG::SDNode* node, BE::Block* m_block)
    {
        if (node->getNumOperands() < 1) return;

        const DAG::SDNode* src = node->getOperand(0).getNode();
        if (!src) return;

        Register dst    = getOperandReg(node, m_block);
        Register srcReg = getOperandReg(src, m_block);

        m_block->insts.push_back(createMove(new RegOperand(dst), new RegOperand(srcReg), LOC_STR));
    }

    void DAGIsel::selectPhi(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择 PHI 节点
        // ============================================================================
        if (!node || !m_block) return;

        auto it = nodeToVReg_.find(node);
        if (it == nodeToVReg_.end()) return;
        Register dst = it->second;

        auto* phi = new PhiInst(dst);
        for (size_t i = 0; i + 1 < node->getNumOperands(); i += 2)
        {
            const DAG::SDNode* labelNode = node->getOperand(i).getNode();
            const DAG::SDNode* valueNode = node->getOperand(i + 1).getNode();
            if (!labelNode || !valueNode) continue;

            uint32_t labelId = labelNode->hasImmI64() ? static_cast<uint32_t>(labelNode->getImmI64()) : 0;

            Operand* valOp = nullptr;
            auto     valISD = static_cast<DAG::ISD>(valueNode->getOpcode());
            if ((valISD == DAG::ISD::CONST_I32 || valISD == DAG::ISD::CONST_I64) && valueNode->hasImmI64())
                valOp = new I32Operand(static_cast<int>(valueNode->getImmI64()));
            else if (valISD == DAG::ISD::CONST_F32 && valueNode->hasImmF32())
                valOp = new F32Operand(valueNode->getImmF32());
            else
                valOp = new RegOperand(getOperandReg(valueNode, m_block));

            phi->incomingVals[labelId] = valOp;
        }
        m_block->insts.push_back(phi);
    }

    void DAGIsel::selectBinary(const DAG::SDNode* node, BE::Block* m_block)
    {
        if (node->getNumOperands() < 2) return;

        auto opcode = static_cast<DAG::ISD>(node->getOpcode());

        Register dst = nodeToVReg_.at(node);

        const DAG::SDNode* lhs = node->getOperand(0).getNode();
        const DAG::SDNode* rhs = node->getOperand(1).getNode();

        Register lhsReg;
        auto     lhsOp = static_cast<DAG::ISD>(lhs->getOpcode());

        bool isAllocaReg = false;
        int  allocaFI    = -1;
        if (lhsOp == DAG::ISD::REG && lhs->hasIRRegId())
        {
            auto it = ctx_.allocaFI.find(lhs->getIRRegId());
            if (it != ctx_.allocaFI.end())
            {
                isAllocaReg = true;
                allocaFI    = it->second;
            }
        }

        if (lhsOp == DAG::ISD::SYMBOL)
            lhsReg = materializeAddress(lhs, m_block);
        else if (lhsOp == DAG::ISD::FRAME_INDEX || isAllocaReg)
        {
            lhsReg            = getVReg(BE::I64);
            int    fi         = isAllocaReg ? allocaFI : lhs->getFrameIndex();
            Instr* addrInst   = createIInst(Operator::ADDI, lhsReg, PR::sp, 0);
            addrInst->fiop    = new FrameIndexOperand(fi);
            addrInst->use_ops = true;
            m_block->insts.push_back(addrInst);
        }
        else
            lhsReg = getOperandReg(lhs, m_block);

        Register rhsReg;
        int      rhsImm     = 0;
        bool     isRhsConst = false;

        auto rhsOp = static_cast<DAG::ISD>(rhs->getOpcode());
        if (rhsOp == DAG::ISD::CONST_I32 && rhs->hasImmI64())
        {
            rhsImm     = static_cast<int>(rhs->getImmI64());
            isRhsConst = true;
        }
        else
            rhsReg = getOperandReg(rhs, m_block);

        Operator op;
        bool     isFloat =
            (node->getNumValues() > 0 && (node->getValueType(0) == BE::F32 || node->getValueType(0) == BE::F64));
        bool is32bit = (dst.dt == BE::I32);

        switch (opcode)
        {
            case DAG::ISD::ADD: op = isFloat ? Operator::FADD_S : (is32bit ? Operator::ADDW : Operator::ADD); break;
            case DAG::ISD::SUB: op = isFloat ? Operator::FSUB_S : (is32bit ? Operator::SUBW : Operator::SUB); break;
            case DAG::ISD::MUL: op = isFloat ? Operator::FMUL_S : (is32bit ? Operator::MULW : Operator::MUL); break;
            case DAG::ISD::DIV: op = isFloat ? Operator::FDIV_S : (is32bit ? Operator::DIVW : Operator::DIV); break;
            case DAG::ISD::FADD: op = Operator::FADD_S; break;
            case DAG::ISD::FSUB: op = Operator::FSUB_S; break;
            case DAG::ISD::FMUL: op = Operator::FMUL_S; break;
            case DAG::ISD::FDIV: op = Operator::FDIV_S; break;
            case DAG::ISD::MOD: op = is32bit ? Operator::REMW : Operator::REM; break;
            case DAG::ISD::AND: op = Operator::AND; break;
            case DAG::ISD::OR: op = Operator::OR; break;
            case DAG::ISD::XOR: op = Operator::XOR; break;
            case DAG::ISD::SHL: op = Operator::SLL; break;
            case DAG::ISD::ASHR: op = Operator::SRA; break;
            case DAG::ISD::LSHR: op = Operator::SRL; break;
            default: ERROR("Unsupported binary operator: %d", node->getOpcode()); return;
        }

        if (isRhsConst)
        {
            bool     is32bit = (dst.dt == BE::I32);
            Operator iop;
            bool     hasImmForm = true;

            switch (op)
            {
                case Operator::ADD: iop = is32bit ? Operator::ADDIW : Operator::ADDI; break;
                case Operator::AND: iop = Operator::ANDI; break;
                case Operator::OR: iop = Operator::ORI; break;
                case Operator::XOR: iop = Operator::XORI; break;
                case Operator::SLL: iop = is32bit ? Operator::SLLIW : Operator::SLLI; break;
                case Operator::SRA: iop = is32bit ? Operator::SRAIW : Operator::SRAI; break;
                case Operator::SRL: iop = is32bit ? Operator::SRLIW : Operator::SRLI; break;
                default: hasImmForm = false; break;
            }

            if (hasImmForm)
            {
                m_block->insts.push_back(createIInst(iop, dst, lhsReg, rhsImm));
                if (dst.dt == BE::I32 && (opcode == DAG::ISD::AND || opcode == DAG::ISD::OR || opcode == DAG::ISD::XOR))
                {
                    // RV64 has no ANDW/ORW/XORW; canonicalize to i32 after bitwise ops.
                    m_block->insts.push_back(createIInst(Operator::ADDIW, dst, dst, 0));
                }
            }
            else
            {
                Register tmpReg = getVReg(lhsReg.dt);
                m_block->insts.push_back(createMove(new RegOperand(tmpReg), rhsImm, LOC_STR));
                m_block->insts.push_back(createRInst(op, dst, lhsReg, tmpReg));
                if (dst.dt == BE::I32 && (opcode == DAG::ISD::AND || opcode == DAG::ISD::OR || opcode == DAG::ISD::XOR))
                {
                    m_block->insts.push_back(createIInst(Operator::ADDIW, dst, dst, 0));
                }
            }
        }
        else
        {
            // RV64 has no SLLW/SRLW/SRAW in our Operator set. For i32 register-shifts,
            // emulate correct 32-bit semantics:
            // - mask shamt to 0..31
            // - for LSHR: zero-extend lhs to 32-bit before SRL
            // - sign-extend result back to canonical i32 (addiw rd, rd, 0)
            if (dst.dt == BE::I32 && (opcode == DAG::ISD::SHL || opcode == DAG::ISD::ASHR || opcode == DAG::ISD::LSHR))
            {
                Register shamt = getVReg(BE::I64);
                m_block->insts.push_back(createIInst(Operator::ANDI, shamt, rhsReg, 31));

                if (opcode == DAG::ISD::SHL)
                {
                    m_block->insts.push_back(createRInst(Operator::SLL, dst, lhsReg, shamt));
                    m_block->insts.push_back(createIInst(Operator::ADDIW, dst, dst, 0));
                }
                else if (opcode == DAG::ISD::ASHR)
                {
                    Register sx = getVReg(BE::I64);
                    m_block->insts.push_back(createIInst(Operator::ADDIW, sx, lhsReg, 0));
                    m_block->insts.push_back(createRInst(Operator::SRA, dst, sx, shamt));
                    m_block->insts.push_back(createIInst(Operator::ADDIW, dst, dst, 0));
                }
                else // LSHR
                {
                    Register zx = getVReg(BE::I64);
                    // zero-extend i32 to i64: (x << 32) >> 32
                    m_block->insts.push_back(createIInst(Operator::SLLI, zx, lhsReg, 32));
                    m_block->insts.push_back(createIInst(Operator::SRLI, zx, zx, 32));
                    m_block->insts.push_back(createRInst(Operator::SRL, dst, zx, shamt));
                    // canonicalize to i32 (sign-extend bit31)
                    m_block->insts.push_back(createIInst(Operator::ADDIW, dst, dst, 0));
                }
            }
            else
            {
                m_block->insts.push_back(createRInst(op, dst, lhsReg, rhsReg));
                if (dst.dt == BE::I32 && (opcode == DAG::ISD::AND || opcode == DAG::ISD::OR || opcode == DAG::ISD::XOR))
                {
                    m_block->insts.push_back(createIInst(Operator::ADDIW, dst, dst, 0));
                }
            }
        }
    }

    void DAGIsel::selectUnary(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(可选): 选择一元运算节点（NEG/NOT 等）
        // ============================================================================
        if (!node || !m_block) return;

        auto it = nodeToVReg_.find(node);
        if (it == nodeToVReg_.end()) return;
        Register dst = it->second;

        const auto* operand = node->getOperand(0).getNode();
        Register src       = getOperandReg(operand, m_block);

        switch (static_cast<DAG::ISD>(node->getOpcode()))
        {
            case DAG::ISD::SUB:
                m_block->insts.push_back(createRInst(dst.dt == BE::I32 ? Operator::SUBW : Operator::SUB, dst, PR::x0, src));
                break;
            default:
                // TODO(已实现): 这里仅示意 NEG，若有更多一元节点可继续扩展
                break;
        }
    }

    bool DAGIsel::selectAddress(const DAG::SDNode* addrNode, const DAG::SDNode*& baseNode, int64_t& offset)
    {
        if (!addrNode) return false;

        auto opcode = static_cast<DAG::ISD>(addrNode->getOpcode());

        if (opcode == DAG::ISD::FRAME_INDEX || opcode == DAG::ISD::SYMBOL)
        {
            baseNode = addrNode;
            offset   = 0;
            return true;
        }

        if (opcode == DAG::ISD::ADD)
        {
            const DAG::SDNode* lhs = addrNode->getOperand(0).getNode();
            const DAG::SDNode* rhs = addrNode->getOperand(1).getNode();

            const DAG::SDNode* lhsBase;
            int64_t            lhsOffset = 0;
            if (selectAddress(lhs, lhsBase, lhsOffset))
            {
                if ((static_cast<DAG::ISD>(rhs->getOpcode()) == DAG::ISD::CONST_I32 ||
                        static_cast<DAG::ISD>(rhs->getOpcode()) == DAG::ISD::CONST_I64) &&
                    rhs->hasImmI64())
                {
                    baseNode = lhsBase;
                    offset   = lhsOffset + rhs->getImmI64();
                    return true;
                }
                return false;
            }

            const DAG::SDNode* rhsBase;
            int64_t            rhsOffset = 0;
            if (selectAddress(rhs, rhsBase, rhsOffset))
            {
                if ((static_cast<DAG::ISD>(lhs->getOpcode()) == DAG::ISD::CONST_I32 ||
                        static_cast<DAG::ISD>(lhs->getOpcode()) == DAG::ISD::CONST_I64) &&
                    lhs->hasImmI64())
                {
                    baseNode = rhsBase;
                    offset   = rhsOffset + lhs->getImmI64();
                    return true;
                }
                return false;
            }

            return false;
        }

        return false;
    }

    void DAGIsel::selectLoad(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // 选择 LOAD 节点, 作为示例实现，仅供参考
        // ============================================================================
        //
        // 作用：
        // 为 LOAD 节点生成目标相关的访存指令（LW/LD/FLW/FLD）。
        //
        // 为什么需要地址选择：
        // - 地址可能是简单的 [base + offset]，也可能是复杂表达式
        // - 声明式地址选择（selectAddress）可将常见模式折叠到访存指令的立即数字段
        // - 若地址过于复杂，需先完整计算到寄存器

        if (node->getNumOperands() < 2) return;

        Register           dst  = nodeToVReg_.at(node);
        const DAG::SDNode* addr = node->getOperand(1).getNode();

        const DAG::SDNode* baseNode;
        int64_t            offset = 0;

        if (selectAddress(addr, baseNode, offset))
        {
            Register baseReg;

            if (static_cast<DAG::ISD>(baseNode->getOpcode()) == DAG::ISD::FRAME_INDEX)
            {
                int fi            = baseNode->getFrameIndex();
                baseReg           = getVReg(BE::I64);
                Instr* addrInst   = createIInst(Operator::ADDI, baseReg, PR::sp, 0);
                addrInst->fiop    = new FrameIndexOperand(fi);
                addrInst->use_ops = true;
                m_block->insts.push_back(addrInst);
            }
            else if (static_cast<DAG::ISD>(baseNode->getOpcode()) == DAG::ISD::SYMBOL && baseNode->hasSymbol())
            {
                std::string symbol = baseNode->getSymbol();
                // Check if symbol refers to a global variable and mangle it
                for (auto* gv : m_backend_module->globals)
                {
                    if (gv->name == "_global_" + symbol)
                    {
                        symbol = "_global_" + symbol;
                        break;
                    }
                }
                baseReg            = getVReg(BE::I64);
                Label symbolLabel(symbol, false, true);
                m_block->insts.push_back(createUInst(Operator::LA, baseReg, symbolLabel));
            }
            else
                baseReg = getOperandReg(baseNode, m_block);

            Operator loadOp;
            if (dst.dt == BE::F32)
                loadOp = Operator::FLW;
            else if (dst.dt == BE::F64)
                loadOp = Operator::FLD;
            else if (dst.dt == BE::I64 || dst.dt == BE::PTR)
                loadOp = Operator::LD;
            else
                loadOp = Operator::LW;

            if (offset < -2048 || offset > 2047)
            {
                Register offsetReg = getVReg(BE::I64);
                m_block->insts.push_back(createMove(new RegOperand(offsetReg), static_cast<int>(offset), LOC_STR));
                Register finalBase = getVReg(BE::I64);
                m_block->insts.push_back(createRInst(Operator::ADD, finalBase, baseReg, offsetReg));
                m_block->insts.push_back(createIInst(loadOp, dst, finalBase, 0));
            }
            else
                m_block->insts.push_back(createIInst(loadOp, dst, baseReg, static_cast<int>(offset)));
        }
        else
        {
            Register addrReg = getOperandReg(addr, m_block);
            Operator loadOp;
            if (dst.dt == BE::F32)
                loadOp = Operator::FLW;
            else if (dst.dt == BE::F64)
                loadOp = Operator::FLD;
            else if (dst.dt == BE::I64 || dst.dt == BE::PTR)
                loadOp = Operator::LD;
            else
                loadOp = Operator::LW;
            m_block->insts.push_back(createIInst(loadOp, dst, addrReg, 0));
        }
    }

    void DAGIsel::selectStore(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择 STORE 节点（地址折叠 + 生成目标存储指令）
        // ============================================================================
        if (!node || node->getNumOperands() < 3) return;

        const DAG::SDNode* valueNode = node->getOperand(1).getNode();
        const DAG::SDNode* addrNode  = node->getOperand(2).getNode();
        if (!valueNode || !addrNode) return;

        Register valueReg = getOperandReg(valueNode, m_block);
        Operator storeOp;
        if (valueReg.dt == BE::F32)
            storeOp = Operator::FSW;
        else if (valueReg.dt == BE::F64)
            storeOp = Operator::FSD;
        else if (valueReg.dt == BE::I64 || valueReg.dt == BE::PTR)
            storeOp = Operator::SD;
        else
            storeOp = Operator::SW;

        auto emitStore = [&](Register base, int64_t offset) {
            if (imm12(static_cast<int>(offset)))
            {
                m_block->insts.push_back(createSInst(storeOp, valueReg, base, static_cast<int>(offset)));
                return;
            }

            Register offsetReg = getVReg(BE::I64);
            m_block->insts.push_back(createMove(new RegOperand(offsetReg), static_cast<int>(offset), LOC_STR));
            Register finalBase = getVReg(BE::I64);
            m_block->insts.push_back(createRInst(Operator::ADD, finalBase, base, offsetReg));
            m_block->insts.push_back(createSInst(storeOp, valueReg, finalBase, 0));
        };

        const DAG::SDNode* baseNode;
        int64_t            offset = 0;
        if (selectAddress(addrNode, baseNode, offset))
        {
            Register baseReg;
            if (static_cast<DAG::ISD>(baseNode->getOpcode()) == DAG::ISD::FRAME_INDEX)
            {
                int fi          = baseNode->getFrameIndex();
                baseReg         = getVReg(BE::I64);
                Instr* addrInst = createIInst(Operator::ADDI, baseReg, PR::sp, 0);
                addrInst->fiop  = new FrameIndexOperand(fi);
                addrInst->use_ops = true;
                m_block->insts.push_back(addrInst);
            }
            else if (static_cast<DAG::ISD>(baseNode->getOpcode()) == DAG::ISD::SYMBOL && baseNode->hasSymbol())
            {
                std::string symbol = baseNode->getSymbol();
                // Check if symbol refers to a global variable and mangle it
                for (auto* gv : m_backend_module->globals)
                {
                    if (gv->name == "_global_" + symbol)
                    {
                        symbol = "_global_" + symbol;
                        break;
                    }
                }
                baseReg            = getVReg(BE::I64);
                Label symbolLabel(symbol, false, true);
                m_block->insts.push_back(createUInst(Operator::LA, baseReg, symbolLabel));
            }
            else
                baseReg = getOperandReg(baseNode, m_block);

            emitStore(baseReg, offset);
        }
        else
        {
            Register addrReg = getOperandReg(addrNode, m_block);
            emitStore(addrReg, 0);
        }
    }

    void DAGIsel::selectICmp(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择整数比较节点（ICMP）
        // ============================================================================
        if (!node || node->getNumOperands() < 2) return;
        auto it = nodeToVReg_.find(node);
        if (it == nodeToVReg_.end()) return;

        Register dst = it->second;
        Register lhs = getOperandReg(node->getOperand(0).getNode(), m_block);
        Register rhs = getOperandReg(node->getOperand(1).getNode(), m_block);

        auto cond = node->hasImmI64() ? static_cast<ME::ICmpOp>(node->getImmI64()) : ME::ICmpOp::EQ;

        auto invertResult = [&](Register reg) {
            m_block->insts.push_back(createIInst(Operator::XORI, reg, reg, 1));
        };

        switch (cond)
        {
            case ME::ICmpOp::EQ:
            {
                Register tmp = getVReg(BE::I64);
                m_block->insts.push_back(createRInst(Operator::XOR, tmp, lhs, rhs));
                m_block->insts.push_back(createIInst(Operator::SLTIU, dst, tmp, 1));
                break;
            }
            case ME::ICmpOp::NE:
            {
                Register tmp = getVReg(BE::I64);
                m_block->insts.push_back(createRInst(Operator::XOR, tmp, lhs, rhs));
                m_block->insts.push_back(createRInst(Operator::SLTU, dst, PR::x0, tmp));
                break;
            }
            case ME::ICmpOp::ULT: m_block->insts.push_back(createRInst(Operator::SLTU, dst, lhs, rhs)); break;
            case ME::ICmpOp::ULE:
                m_block->insts.push_back(createRInst(Operator::SLTU, dst, rhs, lhs));
                invertResult(dst);
                break;
            case ME::ICmpOp::UGT:
                m_block->insts.push_back(createRInst(Operator::SLTU, dst, rhs, lhs));
                break;
            case ME::ICmpOp::UGE:
                m_block->insts.push_back(createRInst(Operator::SLTU, dst, lhs, rhs));
                invertResult(dst);
                break;
            case ME::ICmpOp::SLT: m_block->insts.push_back(createRInst(Operator::SLT, dst, lhs, rhs)); break;
            case ME::ICmpOp::SLE:
                m_block->insts.push_back(createRInst(Operator::SLT, dst, rhs, lhs));
                invertResult(dst);
                break;
            case ME::ICmpOp::SGT:
                m_block->insts.push_back(createRInst(Operator::SLT, dst, rhs, lhs));
                break;
            case ME::ICmpOp::SGE:
                m_block->insts.push_back(createRInst(Operator::SLT, dst, lhs, rhs));
                invertResult(dst);
                break;
            default: ERROR("Unsupported ICmp condition");
        }
    }

    void DAGIsel::selectFCmp(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择浮点比较节点（FCMP）
        // ============================================================================
        if (!node || node->getNumOperands() < 2) return;
        auto it = nodeToVReg_.find(node);
        if (it == nodeToVReg_.end()) return;

        Register dst = it->second;
        Register lhs = getOperandReg(node->getOperand(0).getNode(), m_block);
        Register rhs = getOperandReg(node->getOperand(1).getNode(), m_block);

        auto emitCmp = [&](Operator op, Register a, Register b) {
            m_block->insts.push_back(createRInst(op, dst, a, b));
        };

        auto cond = node->hasImmI64() ? static_cast<ME::FCmpOp>(node->getImmI64()) : ME::FCmpOp::OEQ;
        switch (cond)
        {
            case ME::FCmpOp::OEQ:
            case ME::FCmpOp::UEQ: emitCmp(Operator::FEQ_S, lhs, rhs); break;
            case ME::FCmpOp::ONE:
            case ME::FCmpOp::UNE:
                emitCmp(Operator::FEQ_S, lhs, rhs);
                m_block->insts.push_back(createIInst(Operator::XORI, dst, dst, 1));
                break;
            case ME::FCmpOp::OLT:
            case ME::FCmpOp::ULT: emitCmp(Operator::FLT_S, lhs, rhs); break;
            case ME::FCmpOp::OGT:
            case ME::FCmpOp::UGT: emitCmp(Operator::FLT_S, rhs, lhs); break;
            case ME::FCmpOp::OLE:
            case ME::FCmpOp::ULE: emitCmp(Operator::FLE_S, lhs, rhs); break;
            case ME::FCmpOp::OGE:
            case ME::FCmpOp::UGE: emitCmp(Operator::FLE_S, rhs, lhs); break;
            default: ERROR("Unsupported FCmp condition");
        }
    }

    void DAGIsel::selectBranch(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择分支节点（BR / BRCOND）
        // ============================================================================
        if (!node || node->getNumOperands() == 0) return;

        auto opcode = static_cast<DAG::ISD>(node->getOpcode());
        if (opcode == DAG::ISD::BR)
        {
            const DAG::SDNode* target = node->getOperand(0).getNode();
            if (!target || !target->hasImmI64()) return;
            Label label(static_cast<int>(target->getImmI64()), false);
            m_block->insts.push_back(createJInst(Operator::JAL, PR::x0, label));
            return;
        }

        if (opcode == DAG::ISD::BRCOND)
        {
            if (node->getNumOperands() < 3) return;
            Register condReg = getOperandReg(node->getOperand(0).getNode(), m_block);
            const DAG::SDNode* trueNode  = node->getOperand(1).getNode();
            const DAG::SDNode* falseNode = node->getOperand(2).getNode();
            if (!trueNode || !falseNode || !trueNode->hasImmI64() || !falseNode->hasImmI64()) return;

            Label trueLabel(static_cast<int>(trueNode->getImmI64()), false);
            Label falseLabel(static_cast<int>(falseNode->getImmI64()), false);

            m_block->insts.push_back(createBInst(Operator::BNE, condReg, PR::x0, trueLabel));
            m_block->insts.push_back(createJInst(Operator::JAL, PR::x0, falseLabel));
            return;
        }
    }

    void DAGIsel::selectCall(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择 CALL 节点（参数传递 + 调用 + 返回值处理）
        // ============================================================================
        if (!node || node->getNumOperands() < 2) return;

        const DAG::SDNode* symNode = node->getOperand(1).getNode();
        if (!symNode || !symNode->hasSymbol()) return;
        std::string callee = symNode->getSymbol();

        if (callee.find("llvm.memset") == 0) callee = "memset";
        else if (callee.find("llvm.memcpy") == 0) callee = "memcpy";

        struct ArgInfo
        {
            Register   reg;
            bool       isFloat;
        };
        std::vector<ArgInfo> args;
        for (size_t i = 2; i < node->getNumOperands(); ++i)
        {
            const DAG::SDNode* argNode = node->getOperand(i).getNode();
            if (!argNode) continue;
            Register argReg = getOperandReg(argNode, m_block);
            bool     isFloat =
                (argReg.dt == BE::F32 || argReg.dt == BE::F64);
            args.push_back({argReg, isFloat});
        }

        const Register intRegs[8]   = {PR::a0, PR::a1, PR::a2, PR::a3, PR::a4, PR::a5, PR::a6, PR::a7};
        const Register floatRegs[8] = {PR::fa0, PR::fa1, PR::fa2, PR::fa3, PR::fa4, PR::fa5, PR::fa6, PR::fa7};

        // NOTE:
        // Argument values may be allocated into a0-a7/fa0-fa7 by RA.
        // Emitting naive sequential moves into fixed arg registers can clobber sources.
        // To keep semantics correct, we materialize register-passed args into a temporary
        // outgoing stack area first, then reload into the arg registers.
        int intIdx   = 0;
        int floatIdx = 0;

        struct RegAssign
        {
            Register phys;
            ArgInfo  src;
            int      tmpOffset;
        };
        struct StackAssign
        {
            ArgInfo src;
            int     offset;
        };

        std::vector<RegAssign>   regAssigns;
        std::vector<StackAssign> stackAssigns;
        int                      stackArgsSize = 0;

        auto stackStore = [&](const ArgInfo& info, int offset) {
            Operator op;
            if (info.isFloat)
                op = (info.reg.dt == BE::F64) ? Operator::FSD : Operator::FSW;
            else
                op = (info.reg.dt == BE::I64 || info.reg.dt == BE::PTR) ? Operator::SD : Operator::SW;

            if (imm12(offset))
            {
                m_block->insts.push_back(createSInst(op, info.reg, PR::sp, offset));
            }
            else
            {
                Register offReg = getVReg(BE::I64);
                m_block->insts.push_back(createMove(new RegOperand(offReg), offset, LOC_STR));
                Register addrReg = getVReg(BE::I64);
                m_block->insts.push_back(createRInst(Operator::ADD, addrReg, PR::sp, offReg));
                m_block->insts.push_back(createSInst(op, info.reg, addrReg, 0));
            }
        };

        auto stackLoad = [&](Register dst, const ArgInfo& info, int offset) {
            Operator op;
            if (info.isFloat)
                op = (info.reg.dt == BE::F64) ? Operator::FLD : Operator::FLW;
            else
                op = (info.reg.dt == BE::I64 || info.reg.dt == BE::PTR) ? Operator::LD : Operator::LW;

            if (imm12(offset))
            {
                m_block->insts.push_back(createIInst(op, dst, PR::sp, offset));
            }
            else
            {
                Register offReg = getVReg(BE::I64);
                m_block->insts.push_back(createMove(new RegOperand(offReg), offset, LOC_STR));
                Register addrReg = getVReg(BE::I64);
                m_block->insts.push_back(createRInst(Operator::ADD, addrReg, PR::sp, offReg));
                m_block->insts.push_back(createIInst(op, dst, addrReg, 0));
            }
        };

        // Pass 1: decide which args go in regs vs outgoing stack.
        for (auto& arg : args)
        {
            if (arg.isFloat)
            {
                if (floatIdx < 8)
                {
                    regAssigns.push_back({floatRegs[floatIdx], arg, 0});
                    ++floatIdx;
                }
                else
                {
                    stackAssigns.push_back({arg, stackArgsSize});
                    stackArgsSize += 8;
                }
            }
            else
            {
                if (intIdx < 8)
                {
                    regAssigns.push_back({intRegs[intIdx], arg, 0});
                    ++intIdx;
                }
                else
                {
                    stackAssigns.push_back({arg, stackArgsSize});
                    stackArgsSize += 8;
                }
            }
        }

        // Assign temp offsets for register-passed args after the true outgoing stack args.
        int tmpBase      = stackArgsSize;
        int tempAreaSize = static_cast<int>(regAssigns.size()) * 8;
        for (size_t i = 0; i < regAssigns.size(); ++i)
        {
            regAssigns[i].tmpOffset = tmpBase + static_cast<int>(i) * 8;
        }

        // Pass 2: emit stack args stores.
        for (auto& st : stackAssigns)
        {
            stackStore(st.src, st.offset);
        }

        // Pass 3: store each register arg into a temporary slot, then reload into aX/faX.
        for (auto& ra : regAssigns)
        {
            stackStore(ra.src, ra.tmpOffset);
        }
        for (auto& ra : regAssigns)
        {
            stackLoad(ra.phys, ra.src, ra.tmpOffset);
        }

        if (ctx_.mfunc)
        {
            int currentParamArea = ctx_.mfunc->frameInfo.getParamAreaSize();
            int outgoingArea     = stackArgsSize + tempAreaSize;
            ctx_.mfunc->frameInfo.setParamAreaSize(std::max(currentParamArea, outgoingArea));
            ctx_.mfunc->paramSize = std::max(ctx_.mfunc->paramSize, outgoingArea);
        }

        m_block->insts.push_back(createCallInst(Operator::CALL, callee, intIdx, floatIdx));

        bool hasRet = node->getNumValues() > 0 && node->getValueType(0) != BE::TOKEN;
        if (hasRet)
        {
            auto it = nodeToVReg_.find(node);
            if (it != nodeToVReg_.end())
            {
                Register dst    = it->second;
                bool     isFloat = (dst.dt == BE::F32 || dst.dt == BE::F64);
                Register src     = isFloat ? PR::fa0 : PR::a0;
                m_block->insts.push_back(createMove(new RegOperand(dst), new RegOperand(src), LOC_STR));
            }
        }
    }

    void DAGIsel::selectRet(const DAG::SDNode* node, BE::Block* m_block)
    {
        // 操作数 0 是 Chain（保证副作用顺序），操作数 1 是实际返回值
        // 如有返回值，则将返回值移动到 a0 / fa0
        if (node->getNumOperands() > 1)
        {
            const DAG::SDNode* retValNode = node->getOperand(1).getNode();

            Register retReg = getOperandReg(retValNode, m_block);

            DataType* retType = retValNode->getNumValues() > 0 ? retValNode->getValueType(0) : BE::I32;
            Register  destReg = (retType == BE::F32 || retType == BE::F64) ? PR::fa0 : PR::a0;

            m_block->insts.push_back(createMove(new RegOperand(destReg), new RegOperand(retReg), LOC_STR));
        }

        m_block->insts.push_back(createIInst(Operator::JALR, PR::x0, PR::ra, 0));
    }

    void DAGIsel::selectCast(const DAG::SDNode* node, BE::Block* m_block)
    {
        // ============================================================================
        // TODO(已实现): 选择类型转换节点（ZEXT / SITOFP / FPTOSI）
        // ============================================================================
        if (!node || node->getNumOperands() < 1) return;

        auto it = nodeToVReg_.find(node);
        if (it == nodeToVReg_.end()) return;
        Register dst = it->second;

        const DAG::SDNode* srcNode = node->getOperand(0).getNode();
        if (!srcNode) return;

        Register      src    = getOperandReg(srcNode, m_block);
        auto          opcode = static_cast<DAG::ISD>(node->getOpcode());
        const auto    emitMove = [&] { m_block->insts.push_back(createMove(new RegOperand(dst), new RegOperand(src), LOC_STR)); };

        switch (opcode)
        {
            case DAG::ISD::ZEXT:
            {
                if (dst.dt == BE::I64 && src.dt == BE::I32)
                    m_block->insts.push_back(createR2Inst(Operator::ZEXT_W, dst, src));
                else
                    emitMove();
                break;
            }
            case DAG::ISD::SITOFP:
            {
                Operator cvtOp = Operator::FCVT_S_W;
                m_block->insts.push_back(createR2Inst(cvtOp, dst, src));
                break;
            }
            case DAG::ISD::FPTOSI:
            {
                Operator cvtOp = Operator::FCVT_W_S;
                m_block->insts.push_back(createR2Inst(cvtOp, dst, src));
                break;
            }
            default: break;
        }
    }

    void DAGIsel::selectNode(const DAG::SDNode* node, BE::Block* m_block)
    {
        if (!node) return;

        auto opcode = static_cast<DAG::ISD>(node->getOpcode());

        switch (opcode)
        {
            case DAG::ISD::FRAME_INDEX:
            case DAG::ISD::CONST_I32:
            case DAG::ISD::CONST_I64:
            case DAG::ISD::CONST_F32:
            case DAG::ISD::REG:
            case DAG::ISD::LABEL:
            case DAG::ISD::SYMBOL:
            case DAG::ISD::ENTRY_TOKEN:
            case DAG::ISD::TOKEN_FACTOR: break;
            case DAG::ISD::COPY: selectCopy(node, m_block); break;
            case DAG::ISD::PHI: selectPhi(node, m_block); break;
            case DAG::ISD::ADD:
            case DAG::ISD::SUB:
            case DAG::ISD::MUL:
            case DAG::ISD::DIV:
            case DAG::ISD::MOD:
            case DAG::ISD::AND:
            case DAG::ISD::OR:
            case DAG::ISD::XOR:
            case DAG::ISD::SHL:
            case DAG::ISD::ASHR:
            case DAG::ISD::LSHR:
            case DAG::ISD::FADD:
            case DAG::ISD::FSUB:
            case DAG::ISD::FMUL:
            case DAG::ISD::FDIV: selectBinary(node, m_block); break;
            case DAG::ISD::LOAD: selectLoad(node, m_block); break;
            case DAG::ISD::STORE: selectStore(node, m_block); break;
            case DAG::ISD::ICMP: selectICmp(node, m_block); break;
            case DAG::ISD::FCMP: selectFCmp(node, m_block); break;
            case DAG::ISD::BR:
            case DAG::ISD::BRCOND: selectBranch(node, m_block); break;
            case DAG::ISD::CALL: selectCall(node, m_block); break;
            case DAG::ISD::RET: selectRet(node, m_block); break;
            case DAG::ISD::ZEXT:
            case DAG::ISD::SITOFP:
            case DAG::ISD::FPTOSI: selectCast(node, m_block); break;

            default: ERROR("Unsupported DAG node: %s", DAG::toString(static_cast<DAG::ISD>(node->getOpcode())));
        }
    }

    void DAGIsel::selectBlock(ME::Block* ir_block, const DAG::SelectionDAG& dag)
    {
        // ============================================================================
        // TODO(已实现): 选择基本块的所有指令（调度 + 分配寄存器 + Select）
        // ============================================================================
        if (!ir_block || !ctx_.mfunc) return;

        nodeToVReg_.clear();
        selected_.clear();

        uint32_t blockId = static_cast<uint32_t>(ir_block->blockId);
        BE::Block* m_block = nullptr;
        auto       it      = ctx_.mfunc->blocks.find(blockId);
        if (it != ctx_.mfunc->blocks.end())
            m_block = it->second;
        else
        {
            m_block                    = new BE::Block(blockId);
            ctx_.mfunc->blocks[blockId] = m_block;
        }

        auto orderedNodes = scheduleDAG(dag);
        for (auto* node : orderedNodes) allocateRegistersForNode(node);

        for (auto* node : orderedNodes)
        {
            if (selected_.count(node)) continue;
            selectNode(node, m_block);
            selected_.insert(node);
        }
    }

    void DAGIsel::selectFunction(ME::Function* ir_func)
    {
        // ============================================================================
        // TODO(已实现): 选择函数的所有指令（初始化上下文 + 栈帧管理 + 逐块选择）
        // ============================================================================
        if (!ir_func || !m_backend_module) return;

        ctx_.vregMap.clear();
        ctx_.allocaFI.clear();
        nodeToVReg_.clear();
        selected_.clear();

        std::string funcName = (ir_func->funcDef) ? ir_func->funcDef->funcName : "func";
        ctx_.mfunc           = new BE::Function(funcName);
        m_backend_module->functions.push_back(ctx_.mfunc);

        ctx_.mfunc->paramSize = 0;
        ctx_.mfunc->frameInfo.setParamAreaSize(0);

        collectAllocas(ir_func);

        for (auto& [bid, block] : ir_func->blocks)
        {
            (void)bid;
            if (!block) continue;
            uint32_t bid32 = static_cast<uint32_t>(block->blockId);
            if (!ctx_.mfunc->blocks.count(bid32)) ctx_.mfunc->blocks[bid32] = new BE::Block(bid32);
        }

        setupParameters(ir_func);

        for (auto& [bid, block] : ir_func->blocks)
        {
            if (!block) continue;
            auto dagIt = target_->block_dags.find(block);
            if (dagIt == target_->block_dags.end() || !dagIt->second) continue;
            selectBlock(block, *dagIt->second);
        }

        ctx_.mfunc = nullptr;
    }

    void DAGIsel::runImpl()
    {
        importGlobals();

        target_->buildDAG(ir_module_);

        for (auto* f : ir_module_->functions) selectFunction(f);
    }

}  // namespace BE::RV64
