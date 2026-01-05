#include <middleend/visitor/codegen/ast_codegen.h>
#include <frontend/ast/expr.h>
#include <frontend/ast/stmt.h>
#include <middleend/module/ir_instruction.h>
#include <set>

namespace ME
{
    namespace
    {
        static DataType inferRegType(Function* func, size_t reg)
        {
            if (!func) return DataType::UNK;
            for (auto& [bid, blk] : func->blocks)
            {
                for (auto* inst : blk->insts)
                {
                    if (!inst) continue;
                    switch (inst->opcode)
                    {
                        case Operator::LOAD: {
                            auto* i = static_cast<LoadInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return i->dt;
                            break;
                        }
                        case Operator::ALLOCA: {
                            auto* i = static_cast<AllocaInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return DataType::PTR;
                            break;
                        }
                        case Operator::GETELEMENTPTR: {
                            auto* i = static_cast<GEPInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return DataType::PTR;
                            break;
                        }
                        case Operator::CALL: {
                            auto* i = static_cast<CallInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return i->retType;
                            break;
                        }
                        case Operator::ICMP:
                        case Operator::FCMP: {
                            auto* i = static_cast<IcmpInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return DataType::I1;
                            break;
                        }
                        case Operator::ZEXT: {
                            auto* i = static_cast<ZextInst*>(inst);
                            if (i->dest && i->dest->getType() == OperandType::REG && i->dest->getRegNum() == reg)
                                return i->to;
                            break;
                        }
                        case Operator::SITOFP: {
                            auto* i = static_cast<SI2FPInst*>(inst);
                            if (i->dest && i->dest->getType() == OperandType::REG && i->dest->getRegNum() == reg)
                                return DataType::F32;
                            break;
                        }
                        case Operator::FPTOSI: {
                            auto* i = static_cast<FP2SIInst*>(inst);
                            if (i->dest && i->dest->getType() == OperandType::REG && i->dest->getRegNum() == reg)
                                return DataType::I32;
                            break;
                        }
                        case Operator::PHI: {
                            auto* i = static_cast<PhiInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return i->dt;
                            break;
                        }
                        case Operator::ADD:
                        case Operator::SUB:
                        case Operator::MUL:
                        case Operator::DIV:
                        case Operator::MOD:
                        case Operator::FADD:
                        case Operator::FSUB:
                        case Operator::FMUL:
                        case Operator::FDIV: {
                            auto* i = static_cast<ArithmeticInst*>(inst);
                            if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg)
                                return i->dt;
                            break;
                        }
                        default: break;
                    }
                }
            }
            return DataType::UNK;
        }
    }  // namespace

    void ASTCodeGen::visit(FE::AST::LeftValExpr& node, Module* m)
    {
        (void)m;
        ASSERT(node.entry && "LeftValExpr has null entry");

        FE::Sym::Entry* entry = node.entry;
        std::string varName = entry->getName();

        // 判断是全局变量还是局部变量
        // 如果在函数内部，优先检查局部符号表
        // 如果局部符号表中找不到，再检查全局符号表
        bool isGlobal = false;
        if (curFunc != nullptr)
        {
            // 在函数内部：先检查局部符号表
            size_t ptrReg = name2reg.getReg(entry);
            if (ptrReg == static_cast<size_t>(-1))
            {
                // 局部符号表中找不到，检查全局符号表
                isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
            }
            else
            {
                // 在局部符号表中找到，是局部变量
                isGlobal = false;
            }
        }
        else
        {
            // 不在函数内部：只可能是全局变量
            isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
        }

        Operand* basePtr = nullptr;
        DataType varType;
        std::vector<int> arrayDims;

        if (isGlobal)
        {
            // 全局变量：使用GlobalOperand
            basePtr = getGlobalOperand(varName);
            FE::AST::VarAttr attr = glbSymbols.at(entry);
            varType = convert(attr.type);
            arrayDims = attr.arrayDims;
        }
        else
        {
            // 局部变量：从符号表获取寄存器
            size_t ptrReg = name2reg.getReg(entry);
            if (ptrReg == static_cast<size_t>(-1))
            {
                ERROR("Variable '%s' not found in symbol table", varName.c_str());
            }
            basePtr = getRegOperand(ptrReg);
            
            // 获取变量属性
            if (reg2attr.find(ptrReg) != reg2attr.end())
            {
                FE::AST::VarAttr attr = reg2attr[ptrReg];
                varType = convert(attr.type);
                arrayDims = attr.arrayDims;
            }
            else
            {
                ERROR("Variable '%s' attribute not found", varName.c_str());
            }
        }

        // 处理数组下标
        Operand* finalPtr = basePtr;
        if (node.indices && !node.indices->empty())
        {
            // 访问所有下标表达式
            std::vector<Operand*> indexOps;
            
            // 对于局部数组，需要区分数组参数和局部数组
            // 数组参数：alloca存储的是指针（PTR类型），需要先load
            // 局部数组：alloca直接分配数组
            bool isArrayParam = false;
            std::vector<int> paramKnownDims;
            if (!isGlobal && !arrayDims.empty())
            {
                // 检查arrayDims的第一个元素是否为-1，如果是，说明是数组参数
                isArrayParam = (arrayDims[0] == -1);
                if (isArrayParam)
                {
                    // 数组参数：需要先load指针
                    size_t loadedPtrReg = getNewRegId();
                    LoadInst* loadInst = createLoadInst(DataType::PTR, basePtr, loadedPtrReg);
                    insert(loadInst);
                    basePtr = getRegOperand(loadedPtrReg);
                    // 保存已知的维度信息（跳过第一个-1）
                    if (arrayDims.size() > 1)
                    {
                        paramKnownDims.assign(arrayDims.begin() + 1, arrayDims.end());
                    }
                }
            }
            
            // 对于数组参数，需要扁平化索引计算
            if (isArrayParam && node.indices && !node.indices->empty())
            {
                // 计算扁平索引：对于多维数组参数，需要计算 row-major 索引
                // 例如：对于 int a0[]，访问 a0[i] 需要计算 i（没有已知维度）
                // 对于 int b[][59]，访问 b[i][j] 需要计算 i * 59 + j
                // 对于 int c[][10][20]，访问 c[i][j][k] 需要计算 i * 10 * 20 + j * 20 + k
                // 注意：paramKnownDims 只包含已知维度，第一个维度（未知）的索引需要乘以所有已知维度的乘积
                
                size_t numKnownDims = paramKnownDims.size();
                
                // 计算所有已知维度的总乘积（用于第一个未知维度的索引）
                int totalKnownSize = 1;
                for (int dim : paramKnownDims)
                {
                    totalKnownSize *= dim;
                }
                
                size_t flatIdxReg = getNewRegId();
                // 初始化为0
                ArithmeticInst* initInst = createArithmeticI32Inst_ImmeAll(Operator::ADD, 0, 0, flatIdxReg);
                insert(initInst);
                
                auto it = node.indices->begin();
                size_t currentAccumReg = flatIdxReg;
                
                // 处理第一个索引（对应未知的第一维度）
                if (it != node.indices->end())
                {
                    apply(*this, **it, m);
                    size_t firstIdxReg = getMaxReg();
                    DataType firstIdxType = convert((*it)->attr.val.value.type);
                    if (firstIdxType != DataType::I32)
                    {
                        auto convertInsts = createTypeConvertInst(firstIdxType, DataType::I32, firstIdxReg);
                        for (auto* inst : convertInsts) insert(inst);
                        firstIdxReg = getMaxReg();
                    }
                    
                    // 第一个索引需要乘以所有已知维度的乘积
                    if (totalKnownSize > 1)
                    {
                        size_t mulReg = getNewRegId();
                        ArithmeticInst* mulInst = createArithmeticI32Inst_ImmeLeft(
                            Operator::MUL, totalKnownSize, firstIdxReg, mulReg);
                        insert(mulInst);
                        
                        size_t newAccumReg = getNewRegId();
                        ArithmeticInst* addInst = new ArithmeticInst(
                            Operator::ADD, DataType::I32,
                            getRegOperand(currentAccumReg), getRegOperand(mulReg),
                            getRegOperand(newAccumReg));
                        insert(addInst);
                        currentAccumReg = newAccumReg;
                    }
                    else
                    {
                        // 如果没有已知维度（一维数组参数）或只有一个已知维度且大小为1，直接加上索引
                        size_t newAccumReg = getNewRegId();
                        ArithmeticInst* addInst = new ArithmeticInst(
                            Operator::ADD, DataType::I32,
                            getRegOperand(currentAccumReg), getRegOperand(firstIdxReg),
                            getRegOperand(newAccumReg));
                        insert(addInst);
                        currentAccumReg = newAccumReg;
                    }
                    ++it;
                }
                
                // 处理后续索引（对应已知维度）
                for (size_t dimIdx = 0; dimIdx < numKnownDims && it != node.indices->end(); ++dimIdx, ++it)
                {
                    apply(*this, **it, m);
                    size_t idxReg = getMaxReg();
                    DataType idxType = convert((*it)->attr.val.value.type);
                    if (idxType != DataType::I32)
                    {
                        auto convertInsts = createTypeConvertInst(idxType, DataType::I32, idxReg);
                        for (auto* inst : convertInsts) insert(inst);
                        idxReg = getMaxReg();
                    }
                    
                    // 如果不是最后一个已知维度，需要乘以后续所有维度的大小的乘积
                    if (dimIdx < numKnownDims - 1)
                    {
                        // 计算后续维度的乘积
                        int stride = 1;
                        for (size_t i = dimIdx + 1; i < numKnownDims; ++i)
                        {
                            stride *= paramKnownDims[i];
                        }
                        
                        // 计算 idx * stride
                        size_t mulReg = getNewRegId();
                        ArithmeticInst* mulInst = createArithmeticI32Inst_ImmeLeft(
                            Operator::MUL, stride, idxReg, mulReg);
                        insert(mulInst);
                        
                        // 累加到 currentAccumReg
                        size_t newAccumReg = getNewRegId();
                        ArithmeticInst* addInst = new ArithmeticInst(
                            Operator::ADD, DataType::I32,
                            getRegOperand(currentAccumReg), getRegOperand(mulReg),
                            getRegOperand(newAccumReg));
                        insert(addInst);
                        currentAccumReg = newAccumReg;
                    }
                    else
                    {
                        // 最后一个已知维度，直接加上索引值
                        size_t newAccumReg = getNewRegId();
                        ArithmeticInst* addInst = new ArithmeticInst(
                            Operator::ADD, DataType::I32,
                            getRegOperand(currentAccumReg), getRegOperand(idxReg),
                            getRegOperand(newAccumReg));
                        insert(addInst);
                        currentAccumReg = newAccumReg;
                    }
                }
                
                // 使用扁平索引进行GEP（基类型是i32，无维度信息）
                size_t gepReg = getNewRegId();
                GEPInst* gepInst = createGEP_I32Inst(varType, basePtr, {}, {getRegOperand(currentAccumReg)}, gepReg);
                insert(gepInst);
                finalPtr = getRegOperand(gepReg);
            }
            else
            {
                // 普通情况：收集所有索引
                for (auto* idxExpr : *(node.indices))
                {
                    if (!idxExpr) continue;
                    apply(*this, *idxExpr, m);
                    
                    // 获取下标值（假设结果在最新寄存器中）
                    size_t idxReg = getMaxReg();
                    
                    // 类型转换：确保下标是i32
                    DataType idxType = convert(idxExpr->attr.val.value.type);
                    if (idxType != DataType::I32)
                    {
                        auto convertInsts = createTypeConvertInst(idxType, DataType::I32, idxReg);
                        for (auto* inst : convertInsts)
                        {
                            insert(inst);
                        }
                        idxReg = getMaxReg();
                    }
                    
                    indexOps.push_back(getRegOperand(idxReg));
                }

                // 使用GEP计算元素地址
                // 对于数组参数，arrayDims的第一个元素是-1，需要跳过它
                std::vector<int> gepDims = arrayDims;
                if (!gepDims.empty() && gepDims[0] == -1)
                {
                    gepDims.erase(gepDims.begin());
                }

                // 普通数组需要在最前面加上0，定位到当前对象内部
                if (!isArrayParam && !gepDims.empty())
                {
                    indexOps.insert(indexOps.begin(), getImmeI32Operand(0));
                }
                // 数组衰变：如果索引数量不足以落到标量元素，补一个末尾0获取该子数组的起始元素地址
                if (!node.isLval && !isArrayParam && !gepDims.empty() &&
                    indexOps.size() <= gepDims.size())
                {
                    indexOps.push_back(getImmeI32Operand(0));
                }

                size_t gepReg = getNewRegId();
                GEPInst* gepInst = createGEP_I32Inst(varType, basePtr, gepDims, indexOps, gepReg);
                insert(gepInst);
                finalPtr = getRegOperand(gepReg);
            }
        }

        // 如果是左值，保存指针到lval2ptr
        if (node.isLval)
        {
            lval2ptr[&node] = finalPtr;
            // 如果是左值且用于赋值，不需要load值，只需要地址
            // handleAssign会处理store操作
            return;
        }

        // Load值到寄存器（表达式需要值）
        size_t resultReg = getNewRegId();
        DataType loadType = varType;
        
        // 如果是数组访问，load的是元素类型
        // 对于数组参数，varType可能是PTR，需要获取基类型
        if (node.indices && !node.indices->empty())
        {
            // 获取变量属性以确定基类型
            FE::AST::Type* elementType = nullptr;
            if (isGlobal)
            {
                if (glbSymbols.find(entry) != glbSymbols.end())
                {
                    const FE::AST::VarAttr& attr = glbSymbols.at(entry);
                    elementType = attr.type;
                }
            }
            else
            {
                size_t ptrReg = name2reg.getReg(entry);
                if (reg2attr.find(ptrReg) != reg2attr.end())
                {
                    const FE::AST::VarAttr& attr = reg2attr[ptrReg];
                    elementType = attr.type;
                }
            }
            
            if (elementType && elementType->getTypeGroup() == FE::AST::TypeGroup::POINTER)
            {
                // 指针类型：获取基类型
                FE::AST::Type_t baseTypeEnum = elementType->getBaseType();
                FE::AST::Type* baseType = FE::AST::TypeFactory::getBasicType(baseTypeEnum);
                loadType = convert(baseType);
            }
        }
        
        LoadInst* loadInst = createLoadInst(loadType, finalPtr, resultReg);
        insert(loadInst);
    }

    void ASTCodeGen::visit(FE::AST::LiteralExpr& node, Module* m)
    {
        (void)m;

        size_t reg = getNewRegId();
        switch (node.literal.type->getBaseType())
        {
            case FE::AST::Type_t::INT:
            case FE::AST::Type_t::LL:  // treat as I32
            {
                int             val  = node.literal.getInt();
                ArithmeticInst* inst = createArithmeticI32Inst_ImmeAll(Operator::ADD, val, 0, reg);  // reg = val + 0
                insert(inst);
                break;
            }
            case FE::AST::Type_t::FLOAT:
            {
                float           val  = node.literal.getFloat();
                ArithmeticInst* inst = createArithmeticF32Inst_ImmeAll(Operator::FADD, val, 0, reg);  // reg = val + 0
                insert(inst);
                break;
            }
            default: ERROR("Unsupported literal type");
        }
    }

    void ASTCodeGen::visit(FE::AST::UnaryExpr& node, Module* m)
    {
        // 使用辅助函数处理一元运算
        if (node.expr)
        {
            handleUnaryCalc(*node.expr, node.op, curBlock, m);
        }
    }

    void ASTCodeGen::handleAssign(FE::AST::LeftValExpr& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        // 1. 访问右值表达式，生成IR
        apply(*this, rhs, m);
        size_t rhsReg = getMaxReg();
        DataType rhsType = convert(rhs.attr.val.value.type);
        
        // Check if rhs is a variable access (direct or through unary expression)
        // and use the variable's declared type instead of inferred type
        FE::AST::LeftValExpr* rhsLvalExpr = nullptr;
        if (auto* lvalExpr = dynamic_cast<FE::AST::LeftValExpr*>(&rhs))
        {
            rhsLvalExpr = lvalExpr;
        }
        else if (auto* unaryExpr = dynamic_cast<FE::AST::UnaryExpr*>(&rhs))
        {
            // For unary expressions, check if the operand is a variable access
            if (auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(unaryExpr->expr))
            {
                rhsLvalExpr = lval;
            }
        }
        
        if (rhsLvalExpr && rhsLvalExpr->entry)
        {
            FE::Sym::Entry* entry = rhsLvalExpr->entry;
            bool isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
            
            if (isGlobal && glbSymbols.find(entry) != glbSymbols.end())
            {
                FE::AST::VarAttr attr = glbSymbols.at(entry);
                rhsType = convert(attr.type);
            }
            else
            {
                size_t ptrReg = name2reg.getReg(entry);
                if (ptrReg != static_cast<size_t>(-1) && reg2attr.find(ptrReg) != reg2attr.end())
                {
                    FE::AST::VarAttr attr = reg2attr[ptrReg];
                    rhsType = convert(attr.type);
                }
            }
        }

        // 2. 获取左值地址
        // 先访问左值（但不load值，只获取地址）
        bool oldIsLval = lhs.isLval;
        lhs.isLval = true;
        apply(*this, lhs, m);
        lhs.isLval = oldIsLval;
        
        Operand* lhsPtr = nullptr;
        if (lval2ptr.find(&lhs) != lval2ptr.end())
        {
            lhsPtr = lval2ptr[&lhs];
        }
        else
        {
            ERROR("Left value pointer not found");
        }

        // 3. 获取左值类型
        FE::Sym::Entry* entry = lhs.entry;
        // 判断是全局变量还是局部变量（与LeftValExpr::visit中的逻辑一致）
        bool isGlobal = false;
        if (curFunc != nullptr)
        {
            // 在函数内部：先检查局部符号表
            size_t ptrReg = name2reg.getReg(entry);
            if (ptrReg == static_cast<size_t>(-1))
            {
                // 局部符号表中找不到，检查全局符号表
                isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
            }
            else
            {
                // 在局部符号表中找到，是局部变量
                isGlobal = false;
            }
        }
        else
        {
            // 不在函数内部：只可能是全局变量
            isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
        }
        DataType lhsType;
        
        if (isGlobal)
        {
            FE::AST::VarAttr attr = glbSymbols.at(entry);
            lhsType = convert(attr.type);
            // 如果是数组访问，需要元素类型
            if (lhs.indices && !lhs.indices->empty())
            {
                // 数组元素类型就是基类型
                // 如果type是指针类型，需要获取基类型
                if (attr.type->getTypeGroup() == FE::AST::TypeGroup::POINTER)
                {
                    // 从指针类型获取基类型：使用TypeFactory获取基类型Type对象
                    FE::AST::Type_t baseTypeEnum = attr.type->getBaseType();
                    FE::AST::Type* baseType = FE::AST::TypeFactory::getBasicType(baseTypeEnum);
                    lhsType = convert(baseType);
                }
            }
        }
        else
        {
            size_t ptrReg = name2reg.getReg(entry);
            if (reg2attr.find(ptrReg) != reg2attr.end())
            {
                FE::AST::VarAttr attr = reg2attr[ptrReg];
                lhsType = convert(attr.type);
                
                // 如果是数组访问，需要元素类型
                // 对于数组参数（arrayDims[0] == -1），type可能是指针类型，需要获取基类型
                if (lhs.indices && !lhs.indices->empty())
                {
                    if (attr.type->getTypeGroup() == FE::AST::TypeGroup::POINTER)
                    {
                        // 指针类型：获取基类型
                        FE::AST::Type_t baseTypeEnum = attr.type->getBaseType();
                        FE::AST::Type* baseType = FE::AST::TypeFactory::getBasicType(baseTypeEnum);
                        lhsType = convert(baseType);
                    }
                    // 否则lhsType已经是正确的基类型
                }
            }
            else
            {
                ERROR("Variable attribute not found");
    }
        }

        // 4. 类型转换（跳过PTR类型，因为createTypeConvertInst不支持PTR）
        // 语义上可能是 int，但比较/逻辑表达式在 IR 中产生 i1，需要在赋值到 i32 时显式 zext
        if (lhsType == DataType::I32 && rhsType == DataType::I32)
        {
            DataType produced = inferRegType(curFunc, rhsReg);
            if (produced == DataType::I1) rhsType = DataType::I1;
        }
        if (rhsType != lhsType)
        {
            // 如果任一类型是PTR，不能使用createTypeConvertInst
            if (rhsType == DataType::PTR || lhsType == DataType::PTR)
            {
                // PTR类型应该直接匹配，如果类型不匹配则报错
                if (rhsType != lhsType)
                {
                    ERROR("类型不匹配：无法在指针类型和非指针类型之间转换，位于第 %d 行", lhs.line_num);
                }
            }
            else
            {
                // 只有非PTR类型才进行转换
                auto convertInsts = createTypeConvertInst(rhsType, lhsType, rhsReg);
                for (auto* inst : convertInsts)
                {
                    insert(inst);
                }
                rhsReg = getMaxReg();
            }
        }

        // 5. Store到左值地址
        StoreInst* storeInst = createStoreInst(lhsType, rhsReg, lhsPtr);
        insert(storeInst);
    }

    void ASTCodeGen::handleLogicalAnd(
        FE::AST::BinaryExpr& node, FE::AST::ExprNode& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        // 短路与：lhs && rhs
        // 如果lhs为false，直接跳到false标签；否则继续计算rhs

        // 访问左操作数
        apply(*this, lhs, m);
        size_t lhsReg = getMaxReg();
        DataType lhsType = convert(lhs.attr.val.value.type);

        // 转换为i1类型（布尔值）
        size_t lhsBoolReg = lhsReg;
        if (lhsType != DataType::I1)
        {
            // PTR类型不能直接转换为I1，应该报错
            if (lhsType == DataType::PTR)
            {
                ERROR("Cannot use pointer type in logical operation at line %d", lhs.line_num);
            }
            auto convertInsts = createTypeConvertInst(lhsType, DataType::I1, lhsReg);
            for (auto* inst : convertInsts)
            {
                insert(inst);
            }
            lhsBoolReg = getMaxReg();
        }

        // 创建基本块
        Block* trueBlock = createBlock();
        size_t trueLabel = trueBlock->blockId;
        Block* falseBlock = createBlock();
        size_t falseLabel = node.falseTar != static_cast<size_t>(-1) ? node.falseTar : falseBlock->blockId;
        Block* endBlock = createBlock();
        size_t endLabel = node.trueTar != static_cast<size_t>(-1) ? node.trueTar : endBlock->blockId;

        // 条件分支：如果lhs为false，跳到falseLabel；否则继续
        BrCondInst* brInst = createBranchInst(lhsBoolReg, trueLabel, falseLabel);
        insert(brInst);

        // trueLabel: 计算rhs
        enterBlock(trueLabel);
        apply(*this, rhs, m);
        size_t rhsReg = getMaxReg();
        DataType rhsType = convert(rhs.attr.val.value.type);

        // 转换为i1
        size_t rhsBoolReg = rhsReg;
        if (rhsType != DataType::I1)
        {
            auto convertInsts = createTypeConvertInst(rhsType, DataType::I1, rhsReg);
            for (auto* inst : convertInsts)
            {
                insert(inst);
            }
            rhsBoolReg = getMaxReg();  // 转换后的寄存器
        }

        // 跳转到endLabel
        BrUncondInst* brEnd = createBranchInst(endLabel);
        insert(brEnd);

        // falseLabel: 直接跳到endLabel（结果已经是false）
        enterBlock(falseLabel);
        // 创建常量 false (0) - 使用立即数操作数，类型为 i1
        size_t falseReg = getNewRegId();
        ArithmeticInst* falseInst = new ArithmeticInst(
            Operator::ADD, DataType::I1, getImmeI32Operand(0), getImmeI32Operand(0), getRegOperand(falseReg));
        insert(falseInst);
        BrUncondInst* brFalse = createBranchInst(endLabel);
        insert(brFalse);

        // endLabel: 合并结果
        enterBlock(endLabel);
        // 使用phi指令合并结果
        size_t resultReg = getNewRegId();
        PhiInst* phiInst = new PhiInst(DataType::I1, getRegOperand(resultReg));
        // 从trueLabel来：结果是rhs的值（已经在rhsBoolReg中）
        phiInst->addIncoming(getRegOperand(rhsBoolReg), getLabelOperand(trueLabel));
        // 从falseLabel来：结果是false (0)
        phiInst->addIncoming(getRegOperand(falseReg), getLabelOperand(falseLabel));
        insert(phiInst);
    }

    void ASTCodeGen::handleLogicalOr(
        FE::AST::BinaryExpr& node, FE::AST::ExprNode& lhs, FE::AST::ExprNode& rhs, Module* m)
    {
        // 短路或：lhs || rhs
        // 如果lhs为true，直接跳到true标签；否则继续计算rhs

        // 访问左操作数
        apply(*this, lhs, m);
        size_t lhsReg = getMaxReg();
        DataType lhsType = convert(lhs.attr.val.value.type);

        // 转换为i1类型
        size_t lhsBoolReg = lhsReg;
        if (lhsType != DataType::I1)
        {
            // PTR类型不能直接转换为I1，应该报错
            if (lhsType == DataType::PTR)
            {
                ERROR("Cannot use pointer type in logical operation at line %d", lhs.line_num);
            }
            auto convertInsts = createTypeConvertInst(lhsType, DataType::I1, lhsReg);
            for (auto* inst : convertInsts)
            {
                insert(inst);
            }
            lhsBoolReg = getMaxReg();
        }

        // 创建基本块
        Block* falseBlock = createBlock();
        size_t falseLabel = falseBlock->blockId;
        Block* trueBlock = createBlock();
        size_t trueLabel = node.trueTar != static_cast<size_t>(-1) ? node.trueTar : trueBlock->blockId;
        Block* endBlock = createBlock();
        size_t endLabel = node.falseTar != static_cast<size_t>(-1) ? node.falseTar : endBlock->blockId;

        // 条件分支：如果lhs为true，跳到trueLabel；否则继续
        BrCondInst* brInst = createBranchInst(lhsBoolReg, trueLabel, falseLabel);
        insert(brInst);

        // falseLabel: 计算rhs
        enterBlock(falseLabel);
        Block* savedBlockBeforeRhs = curBlock;
        apply(*this, rhs, m);
        size_t rhsReg = getMaxReg();
        DataType rhsType = convert(rhs.attr.val.value.type);

        // 转换为i1
        size_t rhsBoolReg = rhsReg;
        if (rhsType != DataType::I1)
        {
            // PTR类型不能直接转换为I1，应该报错
            if (rhsType == DataType::PTR)
            {
                ERROR("Cannot use pointer type in logical operation at line %d", rhs.line_num);
            }
            auto convertInsts = createTypeConvertInst(rhsType, DataType::I1, rhsReg);
            for (auto* inst : convertInsts)
            {
                insert(inst);
            }
            rhsBoolReg = getMaxReg();  // 转换后的寄存器
        }

        // 检查当前块是否有终结指令
        // 如果rhs是逻辑AND/OR，它会有自己的基本块结构，可能已经跳转到endLabel
        // 注意：curBlock可能在apply之后已经改变（如果rhs是逻辑AND/OR）
        bool rhsHasTerminator = (curBlock && !curBlock->insts.empty() && curBlock->insts.back()->isTerminator());
        size_t rhsEndLabel = falseLabel;  // 默认从falseLabel接收值
        
        // 如果当前块已经不是falseLabel，说明rhs创建了自己的基本块结构
        // 当前块应该是rhs的endBlock，我们需要使用它作为rhsEndLabel
        if (curBlock != savedBlockBeforeRhs)
        {
            // 当前块是rhs的endBlock，使用它作为rhsEndLabel
            rhsEndLabel = curBlock->blockId;
            // 检查当前块是否已经跳转到endLabel
            if (rhsHasTerminator)
            {
                Instruction* lastInst = curBlock->insts.back();
                if (lastInst->opcode == Operator::BR_UNCOND)
                {
                    BrUncondInst* brInst = static_cast<BrUncondInst*>(lastInst);
                    if (brInst->target->getType() == OperandType::LABEL)
                    {
                        LabelOperand* label = static_cast<LabelOperand*>(brInst->target);
                        if (label->lnum != endLabel)
                        {
                            // 当前块跳转到其他块，需要确保那个块跳转到endLabel
                            size_t targetLabel = label->lnum;
                            Block* targetBlock = getBlock(targetLabel);
                            if (targetBlock && (targetBlock->insts.empty() || !targetBlock->insts.back()->isTerminator()))
                            {
                                Block* savedBlock = curBlock;
                                enterBlock(targetBlock);
                                BrUncondInst* brToEnd = createBranchInst(endLabel);
                                insert(brToEnd);
                                curBlock = savedBlock;
                            }
                        }
                        // 如果已经跳转到endLabel，不需要做任何事情，直接使用当前块作为rhsEndLabel
                    }
                }
            }
            else
            {
                // 当前块没有终结指令，添加跳转到endLabel
                BrUncondInst* brToEnd = createBranchInst(endLabel);
                insert(brToEnd);
            }
        }
        else if (rhsHasTerminator)
        {
            // rhs已经跳转到某个地方，我们需要找到它的endBlock
            // 检查最后一个指令是否是跳转到endLabel
            Instruction* lastInst = curBlock->insts.back();
            if (lastInst->opcode == Operator::BR_UNCOND)
            {
                BrUncondInst* brInst = static_cast<BrUncondInst*>(lastInst);
                if (brInst->target->getType() == OperandType::LABEL)
                {
                    LabelOperand* label = static_cast<LabelOperand*>(brInst->target);
                    if (label->lnum == endLabel)
                    {
                        // rhs已经跳转到endLabel，从当前块接收值
                        rhsEndLabel = curBlock->blockId;
                    }
                    else
                    {
                        // rhs跳转到其他块（比如逻辑AND/OR的endBlock），我们需要从那个块接收值
                        // 递归追踪直到找到最终跳转到endLabel的块，或者找到一个还没有跳转的块
                        size_t targetLabel = label->lnum;
                        std::set<size_t> visited;  // 防止循环
                        while (targetLabel != endLabel && visited.find(targetLabel) == visited.end())
                        {
                            visited.insert(targetLabel);
                            Block* targetBlock = getBlock(targetLabel);
                            if (targetBlock && !targetBlock->insts.empty() && targetBlock->insts.back()->isTerminator())
                            {
                                Instruction* termInst = targetBlock->insts.back();
                                if (termInst->opcode == Operator::BR_UNCOND)
                                {
                                    BrUncondInst* termBr = static_cast<BrUncondInst*>(termInst);
                                    if (termBr->target->getType() == OperandType::LABEL)
                                    {
                                        LabelOperand* termLabel = static_cast<LabelOperand*>(termBr->target);
                                        if (termLabel->lnum == endLabel)
                                        {
                                            // 找到了最终跳转到endLabel的块
                                            rhsEndLabel = targetLabel;
                                            break;
                                        }
                                        else
                                        {
                                            // 继续追踪
                                            targetLabel = termLabel->lnum;
                                            continue;
                                        }
                                    }
                                }
                            }
                            // 如果targetBlock没有终结指令或不是无条件跳转，使用它作为rhsEndLabel
                            rhsEndLabel = targetLabel;
                            // 确保它跳转到endLabel
                            Block* rhsEndBlock = getBlock(rhsEndLabel);
                            if (rhsEndBlock && (rhsEndBlock->insts.empty() || !rhsEndBlock->insts.back()->isTerminator()))
                            {
                                Block* savedBlock = curBlock;
                                enterBlock(rhsEndBlock);
                                BrUncondInst* brToEnd = createBranchInst(endLabel);
                                insert(brToEnd);
                                curBlock = savedBlock;
                            }
                            break;
                        }
                        // 如果循环结束但还没找到，使用最后一个targetLabel
                        if (rhsEndLabel == falseLabel && targetLabel != endLabel)
                        {
                            rhsEndLabel = targetLabel;
                            Block* rhsEndBlock = getBlock(rhsEndLabel);
                            if (rhsEndBlock && (rhsEndBlock->insts.empty() || !rhsEndBlock->insts.back()->isTerminator()))
                            {
                                Block* savedBlock = curBlock;
                                enterBlock(rhsEndBlock);
                                BrUncondInst* brToEnd = createBranchInst(endLabel);
                                insert(brToEnd);
                                curBlock = savedBlock;
                            }
                        }
                    }
                }
            }
            else if (lastInst->opcode == Operator::BR_COND)
            {
                // rhs是条件分支（比如逻辑AND/OR的开始），我们需要追踪它的endBlock
                // 这种情况比较复杂，因为逻辑AND/OR会创建多个基本块
                // 我们无法直接知道它的endBlock，所以创建一个新的endBlock
                // 但实际上，逻辑AND/OR应该已经创建了endBlock并跳转到它
                // 问题是我们不知道是哪个块
                // 最简单的方法：如果当前块是falseLabel且有条件分支，说明rhs是逻辑AND/OR
                // 我们需要等待rhs完成，然后从rhs的endBlock接收值
                // 但是rhs的endBlock可能还没有创建，或者我们已经离开了falseLabel
                // 实际上，当rhs是逻辑AND/OR时，它会在自己的endBlock中设置结果
                // 我们需要找到那个endBlock
                // 由于逻辑AND/OR的endBlock会跳转到endLabel（如果它被用作rhs），
                // 我们可以搜索所有跳转到endLabel的块，找到rhs的endBlock
                // 但这太复杂了
                // 更简单的方法：如果当前块是falseLabel且有条件分支，创建一个新的endBlock
                if (curBlock == savedBlockBeforeRhs)
                {
                    // 当前块仍然是falseLabel，说明rhs还没有完成
                    // 这不应该发生，但为了安全起见，创建一个新的endBlock
                    Block* rhsEndBlock = createBlock();
                    rhsEndLabel = rhsEndBlock->blockId;
                    enterBlock(rhsEndBlock);
                    BrUncondInst* brToEnd = createBranchInst(endLabel);
                    insert(brToEnd);
                }
                else
                {
                    // 当前块已经不是falseLabel，说明rhs创建了自己的基本块
                    // 使用当前块作为rhsEndLabel，但需要确保它跳转到endLabel
                    rhsEndLabel = curBlock->blockId;
                    if (!curBlock->insts.empty() && curBlock->insts.back()->isTerminator())
                    {
                        // 当前块已经有终结指令，检查它是否跳转到endLabel
                        Instruction* termInst = curBlock->insts.back();
                        if (termInst->opcode == Operator::BR_UNCOND)
                        {
                            BrUncondInst* termBr = static_cast<BrUncondInst*>(termInst);
                            if (termBr->target->getType() == OperandType::LABEL)
                            {
                                LabelOperand* termLabel = static_cast<LabelOperand*>(termBr->target);
                                if (termLabel->lnum != endLabel)
                                {
                                    // 跳转到其他块，需要追踪
                                    size_t targetLabel = termLabel->lnum;
                                    std::set<size_t> visited;
                                    while (targetLabel != endLabel && visited.find(targetLabel) == visited.end())
                                    {
                                        visited.insert(targetLabel);
                                        Block* targetBlock = getBlock(targetLabel);
                                        if (targetBlock && !targetBlock->insts.empty() && targetBlock->insts.back()->isTerminator())
                                        {
                                            Instruction* tInst = targetBlock->insts.back();
                                            if (tInst->opcode == Operator::BR_UNCOND)
                                            {
                                                BrUncondInst* tBr = static_cast<BrUncondInst*>(tInst);
                                                if (tBr->target->getType() == OperandType::LABEL)
                                                {
                                                    LabelOperand* tLabel = static_cast<LabelOperand*>(tBr->target);
                                                    if (tLabel->lnum == endLabel)
                                                    {
                                                        rhsEndLabel = targetLabel;
                                                        break;
                                                    }
                                                    else
                                                    {
                                                        targetLabel = tLabel->lnum;
                                                        continue;
                                                    }
                                                }
                                            }
                                        }
                                        rhsEndLabel = targetLabel;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    else
                    {
                        // 当前块没有终结指令，添加跳转到endLabel
                        BrUncondInst* brToEnd = createBranchInst(endLabel);
                        insert(brToEnd);
                    }
                }
            }
        }
        else
        {
            // rhs没有终结指令，跳转到endLabel
            BrUncondInst* brEnd = createBranchInst(endLabel);
            insert(brEnd);
        }

        // trueLabel: 直接跳到endLabel（结果已经是true）
        enterBlock(trueLabel);
        // 创建常量 true (1) - 使用立即数操作数，类型为 i1
        size_t trueReg = getNewRegId();
        ArithmeticInst* trueInst = new ArithmeticInst(
            Operator::ADD, DataType::I1, getImmeI32Operand(1), getImmeI32Operand(0), getRegOperand(trueReg));
        insert(trueInst);
        BrUncondInst* brTrue = createBranchInst(endLabel);
        insert(brTrue);

        // endLabel: 合并结果
        enterBlock(endLabel);
        // 使用phi指令合并结果
        size_t resultReg = getNewRegId();
        PhiInst* phiInst = new PhiInst(DataType::I1, getRegOperand(resultReg));
        // 从rhsEndLabel来：结果是rhs的值（已经在rhsBoolReg中）
        phiInst->addIncoming(getRegOperand(rhsBoolReg), getLabelOperand(rhsEndLabel));
        // 从trueLabel来：结果是true (1)
        phiInst->addIncoming(getRegOperand(trueReg), getLabelOperand(trueLabel));
        insert(phiInst);
    }

    void ASTCodeGen::visit(FE::AST::BinaryExpr& node, Module* m)
    {
        // 根据操作符类型分发
        if (node.op == FE::AST::Operator::ASSIGN)
        {
            // 赋值：左操作数必须是左值
            auto* lhs = dynamic_cast<FE::AST::LeftValExpr*>(node.lhs);
            if (!lhs)
            {
                ERROR("Left operand of assignment must be lvalue");
            }
            handleAssign(*lhs, *node.rhs, m);
        }
        else if (node.op == FE::AST::Operator::AND)
        {
            // 逻辑与（短路）
            handleLogicalAnd(node, *node.lhs, *node.rhs, m);
        }
        else if (node.op == FE::AST::Operator::OR)
        {
            // 逻辑或（短路）
            handleLogicalOr(node, *node.lhs, *node.rhs, m);
        }
        else
        {
            // 其他二元运算：算术、比较等
            handleBinaryCalc(*node.lhs, *node.rhs, node.op, curBlock, m);
        }
    }

    void ASTCodeGen::visit(FE::AST::CallExpr& node, Module* m)
    {
        (void)m;
        ASSERT(node.func && "CallExpr has null function entry");

        // 1. 查找函数声明
        auto it = funcDecls.find(node.func);
        if (it == funcDecls.end())
        {
            ERROR("Function '%s' not found", node.func->getName().c_str());
        }

        FE::AST::FuncDeclStmt* funcDecl = it->second;
        DataType retType = convert(funcDecl->retType);
        std::string funcName = node.func->getName();

        // 特殊处理：starttime() 和 stoptime() 需要转换为 _sysy_starttime(__LINE__) 和 _sysy_stoptime(__LINE__)
        if (funcName == "starttime" || funcName == "stoptime")
        {
            funcName = (funcName == "starttime") ? "_sysy_starttime" : "_sysy_stoptime";
            // 创建行号参数
            CallInst::argList args;
            size_t linenoReg = getNewRegId();
            ArithmeticInst* linenoInst = createArithmeticI32Inst_ImmeAll(Operator::ADD, node.line_num, 0, linenoReg);
            insert(linenoInst);
            args.push_back({DataType::I32, getRegOperand(linenoReg)});
            
            // 创建call指令
            CallInst* callInst = createCallInst(retType, funcName, args);
            insert(callInst);
            return;
        }

        // 2. 准备参数
        CallInst::argList args;
        if (node.args && funcDecl->params)
        {
            for (size_t i = 0; i < node.args->size() && i < funcDecl->params->size(); ++i)
            {
                FE::AST::ExprNode* argExpr = (*node.args)[i];
                FE::AST::ParamDeclarator* param = (*funcDecl->params)[i];

                // 检查参数是否为数组（需要特殊处理：数组名作为参数时应该传递指针）
                bool isArrayArg = false;
                Operand* arrayPtr = nullptr;
                
                if (auto* lvalArg = dynamic_cast<FE::AST::LeftValExpr*>(argExpr))
                {
                    // 如果是数组变量且没有下标，需要传递指针
                    if (lvalArg->entry)
                    {
                        FE::Sym::Entry* entry = lvalArg->entry;
                        bool isGlobal = false;
                        if (curFunc != nullptr)
                        {
                            size_t ptrReg = name2reg.getReg(entry);
                            if (ptrReg == static_cast<size_t>(-1))
                            {
                                isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
                            }
                        }
                        else
                        {
                            isGlobal = (glbSymbols.find(entry) != glbSymbols.end());
                        }
                        
                        // 检查是否为数组且没有索引，或者有部分索引（数组切片）
                        bool hasArrayDims = false;
                        std::vector<int> arrayDims;
                        if (isGlobal)
                        {
                            if (glbSymbols.find(entry) != glbSymbols.end())
                            {
                                FE::AST::VarAttr attr = glbSymbols.at(entry);
                                hasArrayDims = !attr.arrayDims.empty();
                                arrayDims = attr.arrayDims;
                            }
                        }
                        else
                        {
                            size_t ptrReg = name2reg.getReg(entry);
                            if (ptrReg != static_cast<size_t>(-1) && reg2attr.find(ptrReg) != reg2attr.end())
                            {
                                FE::AST::VarAttr attr = reg2attr[ptrReg];
                                hasArrayDims = !attr.arrayDims.empty();
                                arrayDims = attr.arrayDims;
                            }
                        }
                        
                        // 检查参数类型是否为数组类型或指针类型
                        bool paramIsArray = false;
                        bool paramIsPtr = false;
                        DataType paramType = convert(param->type);
                        
                        // 先检查类型是否为指针（数组参数在语义分析时会被转换为指针类型）
                        if (paramType == DataType::PTR)
                        {
                            paramIsPtr = true;
                        }
                        // 如果类型不是指针，再检查是否有维度信息（数组类型）
                        else if (param->dims && !param->dims->empty())
                        {
                            paramIsArray = true;
                        }
                        
                        // 如果实参是数组，且参数类型是数组或指针，需要检查索引数量
                        if (hasArrayDims && (paramIsArray || paramIsPtr))
                        {
                            size_t numIndices = (lvalArg->indices && !lvalArg->indices->empty()) ? lvalArg->indices->size() : 0;
                            size_t numDims = arrayDims.size();
                            
                            // 如果索引数量小于数组维度，说明是数组切片，应该传递指针
                            if (numIndices < numDims)
                            {
                                isArrayArg = true;
                                
                                // 获取数组基地址
                                if (isGlobal)
                                {
                                    std::string varName = entry->getName();
                                    arrayPtr = getGlobalOperand(varName);
                                    
                                    // 对于全局数组，需要GEP到指定元素
                                    if (glbSymbols.find(entry) != glbSymbols.end())
                                    {
                                        FE::AST::VarAttr attr = glbSymbols.at(entry);
                                        DataType varType = convert(attr.type);
                                        std::vector<int> dims = attr.arrayDims;
                                        if (!dims.empty())
                                        {
                                            size_t gepReg = getNewRegId();
                                            std::vector<Operand*> indexOps;
                                            // 先处理已有的索引
                                            if (lvalArg->indices && !lvalArg->indices->empty())
                                            {
                                                for (auto* idxExpr : *(lvalArg->indices))
                                                {
                                                    if (!idxExpr) continue;
                                                    apply(*this, *idxExpr, m);
                                                    size_t idxReg = getMaxReg();
                                                    DataType idxType = convert(idxExpr->attr.val.value.type);
                                                    if (idxType != DataType::I32)
                                                    {
                                                        auto convertInsts = createTypeConvertInst(idxType, DataType::I32, idxReg);
                                                        for (auto* inst : convertInsts)
                                                        {
                                                            insert(inst);
                                                        }
                                                        idxReg = getMaxReg();
                                                    }
                                                    indexOps.push_back(getRegOperand(idxReg));
                                                }
                                            }
                                            // 加上数组对象的起始索引0
                                            indexOps.insert(indexOps.begin(), getImmeI32Operand(0));
                                            // 如果索引数量仍不足以落到标量元素，补一个0实现数组衰变
                                            if (indexOps.size() <= dims.size())
                                            {
                                                indexOps.push_back(getImmeI32Operand(0));
                                            }
                                            
                                            GEPInst* gepInst = createGEP_I32Inst(varType, arrayPtr, dims, indexOps, gepReg);
                                            insert(gepInst);
                                            arrayPtr = getRegOperand(gepReg);
                                        }
                                    }
                                }
                                else
                                {
                                    size_t ptrReg = name2reg.getReg(entry);
                                    if (ptrReg != static_cast<size_t>(-1))
                                    {
                                        arrayPtr = getRegOperand(ptrReg);
                                        
                                    // 对于局部数组，需要GEP到指定元素
                                    if (reg2attr.find(ptrReg) != reg2attr.end())
                                    {
                                        FE::AST::VarAttr attr = reg2attr[ptrReg];
                                        DataType varType = convert(attr.type);
                                        std::vector<int> dims = attr.arrayDims;
                                        
                                        // 检查是否为数组参数（arrayDims[0] == -1）
                                        bool isArrayParam = (!dims.empty() && dims[0] == -1);
                                        
                                        if (!dims.empty() && !isArrayParam)
                                        {
                                            size_t gepReg = getNewRegId();
                                            std::vector<Operand*> indexOps;
                                            // 对于局部数组，第一个索引应该是0（从指针到数组的第一个元素）
                                            indexOps.push_back(getImmeI32Operand(0));
                                            
                                            // 先处理已有的索引
                                            if (lvalArg->indices && !lvalArg->indices->empty())
                                            {
                                                for (auto* idxExpr : *(lvalArg->indices))
                                                {
                                                    if (!idxExpr) continue;
                                                    apply(*this, *idxExpr, m);
                                                    size_t idxReg = getMaxReg();
                                                    DataType idxType = convert(idxExpr->attr.val.value.type);
                                                    if (idxType != DataType::I32)
                                                    {
                                                        auto convertInsts = createTypeConvertInst(idxType, DataType::I32, idxReg);
                                                        for (auto* inst : convertInsts)
                                                        {
                                                            insert(inst);
                                                        }
                                                        idxReg = getMaxReg();
                                                    }
                                                    indexOps.push_back(getRegOperand(idxReg));
                                                }
                                            }
                                            
                                            // 数组衰变：如果索引数量仍不足以落到标量元素，补一个0获取子数组起始元素地址
                                            if (indexOps.size() <= dims.size())
                                            {
                                                indexOps.push_back(getImmeI32Operand(0));
                                            }
                                            GEPInst* gepInst = createGEP_I32Inst(varType, arrayPtr, dims, indexOps, gepReg);
                                            insert(gepInst);
                                            arrayPtr = getRegOperand(gepReg);
                                        }
                                        // 对于数组参数（isArrayParam == true），需要先load指针值
                                        if (isArrayParam)
                                        {
                                            // arrayPtr指向alloca寄存器，需要load获取实际指针值
                                            size_t loadedPtrReg = getNewRegId();
                                            LoadInst* loadInst = createLoadInst(DataType::PTR, arrayPtr, loadedPtrReg);
                                            insert(loadInst);
                                            arrayPtr = getRegOperand(loadedPtrReg);
                                        }
                                    }
                                    }
                                }
                            }
                        }
                        // 如果实参是数组且没有索引，且参数类型是数组或指针，也需要传递指针
                        else if (hasArrayDims && (!lvalArg->indices || lvalArg->indices->empty()) && (paramIsArray || paramIsPtr))
                        {
                            // 数组名作为参数：需要获取指向第一个元素的指针
                            isArrayArg = true;
                            
                            // 获取数组基地址
                            if (isGlobal)
                            {
                                std::string varName = entry->getName();
                                arrayPtr = getGlobalOperand(varName);
                                
                                // 对于全局数组，需要GEP到第一个元素
                                if (glbSymbols.find(entry) != glbSymbols.end())
                                {
                                    FE::AST::VarAttr attr = glbSymbols.at(entry);
                                    DataType varType = convert(attr.type);
                                    std::vector<int> dims = attr.arrayDims;
                                        if (!dims.empty())
                                        {
                                            // 为每个维度添加0索引，额外再加一个0实现数组衰变到元素指针
                                            size_t gepReg = getNewRegId();
                                            std::vector<Operand*> indexOps;
                                            indexOps.push_back(getImmeI32Operand(0));  // 对象起点
                                            for (size_t i = 0; i < dims.size(); i++)
                                            {
                                                indexOps.push_back(getImmeI32Operand(0));
                                            }
                                            GEPInst* gepInst = createGEP_I32Inst(varType, arrayPtr, dims, indexOps, gepReg);
                                            insert(gepInst);
                                            arrayPtr = getRegOperand(gepReg);
                                        }
                                }
                            }
                            else
                            {
                                size_t ptrReg = name2reg.getReg(entry);
                                if (ptrReg != static_cast<size_t>(-1))
                                {
                                    arrayPtr = getRegOperand(ptrReg);
                                    
                                    // 对于局部数组，需要GEP到第一个元素
                                    if (reg2attr.find(ptrReg) != reg2attr.end())
                                    {
                                        FE::AST::VarAttr attr = reg2attr[ptrReg];
                                        DataType varType = convert(attr.type);
                                        std::vector<int> dims = attr.arrayDims;
                                        
                                        // 如果 reg2attr 中的 arrayDims 为空，尝试从 alloca 指令获取维度
                                        if (dims.empty() && curFunc)
                                        {
                                            // 查找对应的 alloca 指令
                                            for (auto& [bid, block] : curFunc->blocks)
                                            {
                                                for (auto* inst : block->insts)
                                                {
                                                    if (auto* allocaInst = dynamic_cast<AllocaInst*>(inst))
                                                    {
                                                        if (allocaInst->res->getType() == OperandType::REG)
                                                        {
                                                            RegOperand* regOp = static_cast<RegOperand*>(allocaInst->res);
                                                            if (regOp->regNum == ptrReg)
                                                            {
                                                                dims = allocaInst->dims;
                                                                break;
                                                            }
                                                        }
                                                    }
                                                }
                                                if (!dims.empty()) break;
                                            }
                                        }
                                        
                                        // 检查是否为数组参数（arrayDims[0] == -1）
                                        bool isArrayParam = (!dims.empty() && dims[0] == -1);
                                        
                                        if (!dims.empty() && !isArrayParam)
                                        {
                                            // 普通局部数组：需要GEP到第一个元素
                                            // 对于局部数组，第一个索引应该是0（从指针到数组的第一个元素）
                                            size_t gepReg = getNewRegId();
                                            std::vector<Operand*> indexOps;
                                            indexOps.push_back(getImmeI32Operand(0));
                                            // 对于多维数组，需要为每个维度添加0索引
                                            for (size_t i = 0; i < dims.size(); i++)
                                            {
                                                indexOps.push_back(getImmeI32Operand(0));
                                            }
                                            GEPInst* gepInst = createGEP_I32Inst(varType, arrayPtr, dims, indexOps, gepReg);
                                            insert(gepInst);
                                            arrayPtr = getRegOperand(gepReg);
                                        }
                                        // 对于数组参数（isArrayParam == true），需要先load指针值
                                        if (isArrayParam)
                                        {
                                            // arrayPtr指向alloca寄存器，需要load获取实际指针值
                                            size_t loadedPtrReg = getNewRegId();
                                            LoadInst* loadInst = createLoadInst(DataType::PTR, arrayPtr, loadedPtrReg);
                                            insert(loadInst);
                                            arrayPtr = getRegOperand(loadedPtrReg);
                                        }
                                    }
                                    else if (hasArrayDims)
                                    {
                                        // 如果 reg2attr 中没有找到，但 hasArrayDims 为 true，尝试从 alloca 指令获取维度
                                        std::vector<int> dims;
                                        if (curFunc)
                                        {
                                            // 查找对应的 alloca 指令
                                            for (auto& [bid, block] : curFunc->blocks)
                                            {
                                                for (auto* inst : block->insts)
                                                {
                                                    if (auto* allocaInst = dynamic_cast<AllocaInst*>(inst))
                                                    {
                                                        if (allocaInst->res->getType() == OperandType::REG)
                                                        {
                                                            RegOperand* regOp = static_cast<RegOperand*>(allocaInst->res);
                                                            if (regOp->regNum == ptrReg)
                                                            {
                                                                dims = allocaInst->dims;
                                                                break;
                                                            }
                                                        }
                                                    }
                                                }
                                                if (!dims.empty()) break;
                                            }
                                        }
                                        
                                        if (!dims.empty())
                                        {
                                            // 从 alloca 指令获取到了维度，生成 GEP
                                            // 对于局部数组，默认类型是 I32（int 数组）
                                            DataType varType = DataType::I32;
                                            size_t gepReg = getNewRegId();
                                            std::vector<Operand*> indexOps;
                                            indexOps.push_back(getImmeI32Operand(0));
                                            for (size_t i = 0; i < dims.size(); i++)
                                            {
                                                indexOps.push_back(getImmeI32Operand(0));
                                            }
                                            GEPInst* gepInst = createGEP_I32Inst(varType, arrayPtr, dims, indexOps, gepReg);
                                            insert(gepInst);
                                            arrayPtr = getRegOperand(gepReg);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                
                if (isArrayArg && arrayPtr)
                {
                    // 数组参数：直接使用指针
                    // 数组参数应该传递为PTR类型
                    args.push_back({DataType::PTR, arrayPtr});
                }
                else
                {
                    // 普通参数：访问表达式
                    apply(*this, *argExpr, m);
                    size_t argReg = getMaxReg();
                    DataType argType = convert(argExpr->attr.val.value.type);
                    DataType paramType = convert(param->type);

                    // 类型转换（跳过PTR类型，因为createTypeConvertInst不支持PTR）
                    if (argType != paramType)
                    {
                        // 如果任一类型是PTR，不能使用createTypeConvertInst
                        if (argType == DataType::PTR || paramType == DataType::PTR)
                        {
                            // PTR类型应该直接匹配，如果类型不匹配则报错
                            if (argType != paramType)
                            {
                                ERROR("类型不匹配：无法在指针类型和非指针类型之间转换，位于第 %d 行", node.line_num);
                            }
                        }
                        else
                        {
                            // 只有非PTR类型才进行转换
                            auto convertInsts = createTypeConvertInst(argType, paramType, argReg);
                            for (auto* inst : convertInsts)
                            {
                                insert(inst);
                            }
                            argReg = getMaxReg();
                        }
                    }

                    args.push_back({paramType, getRegOperand(argReg)});
                }
            }
        }

        // 3. 创建call指令
        if (retType != DataType::VOID)
        {
            size_t resultReg = getNewRegId();
            CallInst* callInst = createCallInst(retType, funcName, args, resultReg);
            insert(callInst);
        }
        else
        {
            CallInst* callInst = createCallInst(retType, funcName, args);
            insert(callInst);
        }
    }

    void ASTCodeGen::visit(FE::AST::CommaExpr& node, Module* m)
    {
        // 逗号表达式：依次访问所有子表达式，结果为最后一个表达式的值
        if (!node.exprs || node.exprs->empty())
        {
            ERROR("CommaExpr has empty expression list");
        }

        // 依次访问所有表达式
        for (auto* expr : *(node.exprs))
        {
            if (expr)
            {
                apply(*this, *expr, m);
            }
        }

        // 结果已经在最后一个表达式的寄存器中（getMaxReg()）
    }
}  // namespace ME
