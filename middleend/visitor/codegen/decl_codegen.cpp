#include <middleend/visitor/codegen/ast_codegen.h>
#include <debug.h>
#include <frontend/ast/expr.h>
#include <functional>

namespace ME
{
    void ASTCodeGen::visit(FE::AST::Initializer& node, Module* m)
    {
        (void)m;
        ERROR("Initializer should not appear here, at line %d", node.line_num);
    }
    void ASTCodeGen::visit(FE::AST::InitializerList& node, Module* m)
    {
        (void)m;
        ERROR("InitializerList should not appear here, at line %d", node.line_num);
    }
    void ASTCodeGen::visit(FE::AST::VarDeclarator& node, Module* m)
    {
        (void)m;
        ERROR("VarDeclarator should not appear here, at line %d", node.line_num);
    }
    void ASTCodeGen::visit(FE::AST::ParamDeclarator& node, Module* m)
    {
        (void)m;
        ERROR("ParamDeclarator should not appear here, at line %d", node.line_num);
    }

    void ASTCodeGen::visit(FE::AST::VarDeclaration& node, Module* m)
    {
        // 处理变量声明：遍历所有声明符
        if (!node.decls) return;

        for (auto* declarator : *(node.decls))
        {
            if (!declarator) continue;

            // 获取左值表达式
            auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(declarator->lval);
            if (!lval || !lval->entry) continue;

            FE::Sym::Entry* entry = lval->entry;

            // 判断是全局变量还是局部变量
            // 如果在函数内部（curFunc != nullptr），则一定是局部变量
            // 全局变量只在 visit(Root&) 中处理
            bool isGlobal = (curFunc == nullptr) && (glbSymbols.find(entry) != glbSymbols.end());

            // 获取变量属性
            FE::AST::VarAttr attr;
            if (isGlobal)
            {
                attr = glbSymbols.at(entry);
            }
            else
            {
                // 局部变量：从node.type和lval->indices构建attr
                attr.type = node.type;
                attr.isConstDecl = node.isConstDecl;
                // 数组维度从lval->indices获取（语义分析时已验证为编译期常量）
                if (lval->indices)
                {
                    for (auto* idxExpr : *(lval->indices))
                    {
                        if (idxExpr && idxExpr->attr.val.isConstexpr)
                        {
                            attr.arrayDims.push_back(idxExpr->attr.val.value.getInt());
                        }
                    }
                }
            }

            DataType varType = convert(attr.type);
            std::string varName = entry->getName();

            if (isGlobal)
            {
                // 全局变量
                Operand* initOperand = nullptr;

                // 处理初始化
                if (declarator->init)
                {
                    if (auto* init = dynamic_cast<FE::AST::Initializer*>(declarator->init))
                    {
                        // 单个初始化表达式：必须是编译期常量
                        if (init->init_val && init->init_val->attr.val.isConstexpr)
                        {
                            auto& val = init->init_val->attr.val.value;
                            // 根据变量类型和初始化值类型进行类型转换
                            if (varType == DataType::I32)
                            {
                                // 变量类型是 int，需要将初始化值转换为 int
                                if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                    val.type == FE::AST::boolType)
                                {
                                    initOperand = getImmeI32Operand(val.getInt());
                                }
                                else if (val.type == FE::AST::floatType)
                                {
                                    // float 到 int 的转换
                                    int intValue = static_cast<int>(val.getFloat());
                                    initOperand = getImmeI32Operand(intValue);
                                }
                            }
                            else if (varType == DataType::F32)
                            {
                                // 变量类型是 float
                                if (val.type == FE::AST::floatType)
                                {
                                    initOperand = getImmeF32Operand(val.getFloat());
                                }
                                else if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                         val.type == FE::AST::boolType)
                                {
                                    // int 到 float 的转换
                                    float floatValue = static_cast<float>(val.getInt());
                                    initOperand = getImmeF32Operand(floatValue);
                                }
                            }
                            else
                            {
                                // 其他类型：保持原有逻辑
                                if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                    val.type == FE::AST::boolType)
                                {
                                    initOperand = getImmeI32Operand(val.getInt());
                                }
                                else if (val.type == FE::AST::floatType)
                                {
                                    initOperand = getImmeF32Operand(val.getFloat());
                                }
                            }
                        }
                    }
                    // 数组初始化列表：使用VarAttr的initList
                    // GlbVarDeclInst的构造函数支持VarAttr
                }

                // 创建全局变量声明
                GlbVarDeclInst* glbVar;
                if (attr.arrayDims.empty())
                {
                    // 标量变量
                    glbVar = new GlbVarDeclInst(varType, varName, initOperand);
                }
                else
                {
                    // 数组变量：使用VarAttr存储初始化列表
                    glbVar = new GlbVarDeclInst(varType, varName, attr);
                }

                m->globalVars.push_back(glbVar);
            }
            else
            {
                // 局部变量
                ASSERT(curBlock && "Current block is null for local variable declaration");
                ASSERT(curFunc && "Current function is null for local variable declaration");

                // 生成alloca指令
                size_t ptrReg = getNewRegId();
                AllocaInst* allocaInst;

                if (lval->indices && !lval->indices->empty())
                {
                    // 数组变量：需要维度信息
                    std::vector<int> dims;
                    for (auto* idxExpr : *(lval->indices))
                    {
                        if (idxExpr && idxExpr->attr.val.isConstexpr)
                        {
                            dims.push_back(idxExpr->attr.val.value.getInt());
                        }
                        else
                        {
                            ERROR("Array dimension must be constexpr");
                        }
                    }
                    allocaInst = createAllocaInst(varType, ptrReg, dims);
                }
                else
                {
                    // 标量变量
                    allocaInst = createAllocaInst(varType, ptrReg);
                }

                insert(allocaInst);

                // 将变量地址注册到符号表
                name2reg.addSymbol(entry, ptrReg);
                reg2attr[ptrReg] = attr;

                // 处理初始化
                if (declarator->init)
                {
                    if (auto* init = dynamic_cast<FE::AST::Initializer*>(declarator->init))
                    {
                        // 单个初始化表达式
                        if (init->init_val)
                        {
                            // 对于常量初始化，可以直接使用立即数
                            if (init->init_val->attr.val.isConstexpr)
                            {
                                auto& val = init->init_val->attr.val.value;
                                Operand* initVal;
                                if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                    val.type == FE::AST::boolType)
                                {
                                    initVal = getImmeI32Operand(val.getInt());
                                }
                                else if (val.type == FE::AST::floatType)
                                {
                                    initVal = getImmeF32Operand(val.getFloat());
                                }
                                else
                                {
                                    ERROR("Unsupported initialization type");
                                }
                                StoreInst* storeInst = createStoreInst(varType, initVal, getRegOperand(ptrReg));
                                insert(storeInst);
                            }
                            else
                            {
                                // 非常量初始化：访问表达式生成IR
                                // 这里假设表达式访问后，结果存储在最新分配的寄存器中
                                size_t regBefore = getMaxReg();
                                apply(*this, *(init->init_val), m);
                                size_t regAfter = getMaxReg();
                                
                                if (regAfter > regBefore)
                                {
                                    // 表达式生成了新寄存器，假设结果在最后一个寄存器
                                    size_t resultReg = regAfter;
                                    
                                    // 类型转换
                                    DataType exprType = convert(init->init_val->attr.val.value.type);
                                    if (exprType != varType)
                                    {
                                        auto convertInsts = createTypeConvertInst(exprType, varType, resultReg);
                                        for (auto* inst : convertInsts)
                                        {
                                            insert(inst);
                                        }
                                        // 转换后结果在最后一个寄存器
                                        resultReg = getMaxReg();
                                    }
                                    
                                    StoreInst* storeInst = createStoreInst(varType, resultReg, getRegOperand(ptrReg));
                                    insert(storeInst);
                                }
                                else
                                {
                                    // 表达式没有生成新寄存器
                                    ERROR("Expression did not generate result register");
                                }
                            }
                        }
                    }
                    else if (auto* initList = dynamic_cast<FE::AST::InitializerList*>(declarator->init))
                    {
                        // 数组初始化列表
                        // 对于局部数组，我们需要逐个元素初始化
                        if (initList->init_list)
                        {
                            // 计算数组维度
                            std::vector<int> dims;
                            if (lval->indices)
                            {
                                for (auto* idxExpr : *(lval->indices))
                                {
                                    if (idxExpr && idxExpr->attr.val.isConstexpr)
                                    {
                                        int dim = idxExpr->attr.val.value.getInt();
                                        dims.push_back(dim);
                                    }
                                }
                            }

                            // 检查是否是空初始化列表 {}
                            if (initList->init_list->empty())
                            {
                                // 空初始化列表：需要显式零初始化所有元素
                                // 计算数组总元素数
                                int totalElements = 1;
                                for (int dim : dims)
                                {
                                    totalElements *= dim;
                                }
                                
                                // 对于大数组（>100个元素），使用llvm.memset批量初始化
                                // 对于小数组，逐个初始化以避免不必要的函数调用开销
                                const int MEMSET_THRESHOLD = 100;
                                if (totalElements > MEMSET_THRESHOLD)
                                {
                                    // 使用llvm.memset批量零初始化
                                    // llvm.memset.p0.i32(ptr, i8 0, i32 size, i1 false)
                                    int elementSize = (varType == DataType::F32) ? 4 : 4; // i32和f32都是4字节
                                    int totalBytes = totalElements * elementSize;
                                    
                                    CallInst::argList args;
                                    args.push_back({DataType::PTR, getRegOperand(ptrReg)});
                                    args.push_back({DataType::I8, getImmeI32Operand(0)});
                                    args.push_back({DataType::I32, getImmeI32Operand(totalBytes)});
                                    args.push_back({DataType::I1, getImmeI32Operand(0)});
                                    
                                    CallInst* memsetCall = createCallInst(DataType::VOID, "llvm.memset.p0.i32", args);
                                    insert(memsetCall);
                                }
                                else
                                {
                                    // 小数组：逐个初始化
                                    Operand* zeroVal;
                                    if (varType == DataType::F32)
                                    {
                                        zeroVal = getImmeF32Operand(0.0f);
                                    }
                                    else
                                    {
                                        zeroVal = getImmeI32Operand(0);
                                    }
                                    
                                    // 使用循环零初始化所有元素
                                    for (int i = 0; i < totalElements; i++)
                                    {
                                        // 计算当前元素的索引（row-major顺序）
                                        std::vector<int> indices;
                                        int remaining = i;
                                        for (size_t dimIdx = 0; dimIdx < dims.size(); dimIdx++)
                                        {
                                            int stride = 1;
                                            for (size_t j = dimIdx + 1; j < dims.size(); j++)
                                            {
                                                stride *= dims[j];
                                            }
                                            int idx = remaining / stride;
                                            remaining %= stride;
                                            indices.push_back(idx);
                                        }
                                        
                                        // 生成GEP指令获取元素地址
                                        size_t elemPtrReg = getNewRegId();
                                        std::vector<Operand*> gepIndices;
                                        gepIndices.push_back(getImmeI32Operand(0));
                                        
                                        for (int idx : indices)
                                        {
                                            size_t idxReg = getNewRegId();
                                            ArithmeticInst* idxInst = 
                                                createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg);
                                            insert(idxInst);
                                            gepIndices.push_back(getRegOperand(idxReg));
                                        }
                                        
                                        GEPInst* gepInst = createGEP_I32Inst(varType, getRegOperand(ptrReg), dims, gepIndices, elemPtrReg);
                                        insert(gepInst);
                                        
                                        // 存储零值
                                        StoreInst* storeInst = createStoreInst(varType, zeroVal, getRegOperand(elemPtrReg));
                                        insert(storeInst);
                                    }
                                }
                            }
                            else
                            {
                                // 递归处理初始化列表的辅助函数
                            // 参数：初始化列表、数组维度、当前维度索引、当前各维度的索引值
                            std::function<void(FE::AST::InitializerList*, const std::vector<int>&, int, std::vector<int>&, int&)> 
                                processInitList = [&](FE::AST::InitializerList* list, 
                                                      const std::vector<int>& arrayDims, 
                                                      int dimIndex,
                                                      std::vector<int>& currentIndices,
                                                      int& flatIndex) {
                                if (!list || !list->init_list) return;
                                if (dimIndex >= static_cast<int>(arrayDims.size())) return;
                                
                                int currentDim = arrayDims[dimIndex];
                                int itemIndex = 0;
                                
                                for (auto* initItem : *(list->init_list))
                                {
                                    if (itemIndex >= currentDim) break;
                                    
                                    if (auto* singleInit = dynamic_cast<FE::AST::Initializer*>(initItem))
                                    {
                                        // 单个初始化值
                                        if (singleInit->init_val)
                                        {
                                            // 构建完整的索引列表
                                            std::vector<int> fullIndices;
                                            
                                            // 对于标量值，始终使用 row-major 顺序计算索引
                                            // 这样即使存在嵌套列表，标量也能正确填充
                                            int remainingFlatIndex = flatIndex;
                                            for (size_t i = 0; i < arrayDims.size(); i++)
                                            {
                                                int stride = 1;
                                                for (size_t j = i + 1; j < arrayDims.size(); j++)
                                                {
                                                    stride *= arrayDims[j];
                                                }
                                                int idx = remainingFlatIndex / stride;
                                                remainingFlatIndex %= stride;
                                                fullIndices.push_back(idx);
                                            }
                                            flatIndex++;
                                            
                                            // 生成GEP指令获取元素地址
                                            size_t elemPtrReg = getNewRegId();
                                            std::vector<Operand*> gepIndices;
                                            gepIndices.push_back(getImmeI32Operand(0));
                                            
                                            for (int idx : fullIndices)
                                            {
                                                size_t idxReg = getNewRegId();
                                                ArithmeticInst* idxInst = 
                                                    createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg);
                                                insert(idxInst);
                                                gepIndices.push_back(getRegOperand(idxReg));
                                            }
                                            
                                            GEPInst* gepInst = createGEP_I32Inst(varType, getRegOperand(ptrReg), arrayDims, gepIndices, elemPtrReg);
                                            insert(gepInst);
                                            
                                            // 处理初始化值
                                            if (singleInit->init_val->attr.val.isConstexpr)
                                            {
                                                auto& val = singleInit->init_val->attr.val.value;
                                                Operand* initVal;
                                                if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                                    val.type == FE::AST::boolType)
                                                {
                                                    initVal = getImmeI32Operand(val.getInt());
                                                }
                                                else if (val.type == FE::AST::floatType)
                                                {
                                                    initVal = getImmeF32Operand(val.getFloat());
                                                }
                                                else
                                                {
                                                    ERROR("Unsupported initialization type");
                                                }
                                                StoreInst* storeInst = createStoreInst(varType, initVal, getRegOperand(elemPtrReg));
                                                insert(storeInst);
                                            }
                                            else
                                            {
                                                size_t regBefore = getMaxReg();
                                                apply(*this, *(singleInit->init_val), m);
                                                size_t regAfter = getMaxReg();
                                                
                                                if (regAfter > regBefore)
                                                {
                                                    size_t resultReg = regAfter;
                                                    DataType exprType = convert(singleInit->init_val->attr.val.value.type);
                                                    if (exprType != varType)
                                                    {
                                                        auto convertInsts = createTypeConvertInst(exprType, varType, resultReg);
                                                        for (auto* inst : convertInsts)
                                                        {
                                                            insert(inst);
                                                        }
                                                        resultReg = getMaxReg();
                                                    }
                                                    StoreInst* storeInst = createStoreInst(varType, resultReg, getRegOperand(elemPtrReg));
                                                    insert(storeInst);
                                                }
                                                else
                                                {
                                                    ERROR("Expression did not generate result register");
                                                }
                                            }
                                        }
                                        // 对于标量值，无论是否有嵌套列表，都使用 flatIndex 跟踪位置
                                        // itemIndex 主要用于限制当前维度的处理范围
                                        // 当存在嵌套列表时，嵌套列表会自己递增 itemIndex
                                        // 标量值不递增 itemIndex，因为它们按 row-major 顺序填充
                                    }
                                    else if (auto* nestedList = dynamic_cast<FE::AST::InitializerList*>(initItem))
                                    {
                                        // 嵌套初始化列表：递归处理下一维
                                        std::vector<int> newIndices = currentIndices;
                                        
                                        // 对于混合格式（标量+嵌套列表），嵌套列表应该从当前 flatIndex 对应的行开始
                                        // 计算当前 flatIndex 对应的行索引
                                        int rowIndexForNestedList = itemIndex;
                                        if (dimIndex + 1 < static_cast<int>(arrayDims.size()))
                                        {
                                            int elementsInSubArray = 1;
                                            for (int i = dimIndex + 1; i < static_cast<int>(arrayDims.size()); i++)
                                            {
                                                elementsInSubArray *= arrayDims[i];
                                            }
                                            // 从 flatIndex 计算当前应该在第几行
                                            rowIndexForNestedList = flatIndex / elementsInSubArray;
                                        }
                                        newIndices.push_back(rowIndexForNestedList);
                                        itemIndex = rowIndexForNestedList + 1;
                                        
                                        // 检查是否是空初始化列表 {}
                                        if (!nestedList->init_list || nestedList->init_list->empty())
                                        {
                                            // 空初始化列表：将该子数组的所有元素初始化为0
                                            int elementsInSubArray = 1;
                                            for (int i = dimIndex + 1; i < static_cast<int>(arrayDims.size()); i++)
                                            {
                                                elementsInSubArray *= arrayDims[i];
                                            }
                                            
                                            Operand* zeroVal;
                                            if (varType == DataType::F32)
                                            {
                                                zeroVal = getImmeF32Operand(0.0f);
                                            }
                                            else
                                            {
                                                zeroVal = getImmeI32Operand(0);
                                            }
                                            
                                            // 零初始化该子数组的所有元素
                                            for (int i = 0; i < elementsInSubArray; i++)
                                            {
                                                // 计算当前元素在子数组中的索引
                                                std::vector<int> subIndices;
                                                int remaining = i;
                                                for (int subDimIdx = dimIndex + 1; subDimIdx < static_cast<int>(arrayDims.size()); subDimIdx++)
                                                {
                                                    int stride = 1;
                                                    for (int j = subDimIdx + 1; j < static_cast<int>(arrayDims.size()); j++)
                                                    {
                                                        stride *= arrayDims[j];
                                                    }
                                                    int idx = remaining / stride;
                                                    remaining %= stride;
                                                    subIndices.push_back(idx);
                                                }
                                                
                                                // 构建完整的索引列表
                                                std::vector<int> fullIndices = newIndices;
                                                fullIndices.insert(fullIndices.end(), subIndices.begin(), subIndices.end());
                                                
                                                // 生成GEP指令获取元素地址
                                                size_t elemPtrReg = getNewRegId();
                                                std::vector<Operand*> gepIndices;
                                                gepIndices.push_back(getImmeI32Operand(0));
                                                
                                                for (int idx : fullIndices)
                                                {
                                                    size_t idxReg = getNewRegId();
                                                    ArithmeticInst* idxInst = 
                                                        createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg);
                                                    insert(idxInst);
                                                    gepIndices.push_back(getRegOperand(idxReg));
                                                }
                                                
                                                GEPInst* gepInst = createGEP_I32Inst(varType, getRegOperand(ptrReg), arrayDims, gepIndices, elemPtrReg);
                                                insert(gepInst);
                                                
                                                // 存储零值
                                                StoreInst* storeInst = createStoreInst(varType, zeroVal, getRegOperand(elemPtrReg));
                                                insert(storeInst);
                                            }
                                            
                                            // 更新 flatIndex 指向该子数组结束后的下一个位置
                                            if (dimIndex + 1 < static_cast<int>(arrayDims.size()))
                                            {
                                                int rowStartFlatIndex = 0;
                                                if (!newIndices.empty())
                                                {
                                                    for (size_t i = 0; i < newIndices.size(); i++)
                                                    {
                                                        int stride = 1;
                                                        for (size_t j = i + 1; j < arrayDims.size(); j++)
                                                        {
                                                            stride *= arrayDims[j];
                                                        }
                                                        rowStartFlatIndex += newIndices[i] * stride;
                                                    }
                                                }
                                                int rowEndFlatIndex = rowStartFlatIndex + elementsInSubArray;
                                                flatIndex = rowEndFlatIndex;
                                            }
                                            continue;  // 跳过后续处理
                                        }
                                        
                                        // 检查下一维是否是倒数第二维，且嵌套列表包含标量值
                                        int nextDimIndex = dimIndex + 1;
                                        bool isSecondLastDim = (nextDimIndex == static_cast<int>(arrayDims.size()) - 2);
                                        bool containsScalars = false;
                                        if (isSecondLastDim && nestedList->init_list)
                                        {
                                            for (auto* nestedItem : *(nestedList->init_list))
                                            {
                                                if (dynamic_cast<FE::AST::Initializer*>(nestedItem))
                                                {
                                                    containsScalars = true;
                                                    break;
                                                }
                                            }
                                        }
                                        
                                        if (isSecondLastDim && containsScalars)
                                        {
                                            // 倒数第二维且包含标量值：处理每个标量值作为最后一维的初始值
                                            if (nestedList->init_list)
                                            {
                                                int lastDimIndex = 0;
                                                int lastDimSize = arrayDims.back();
                                                for (auto* nestedItem : *(nestedList->init_list))
                                                {
                                                    if (lastDimIndex >= lastDimSize) break;
                                                    
                                                    if (auto* nestedSingleInit = dynamic_cast<FE::AST::Initializer*>(nestedItem))
                                                    {
                                                        // 标量值：作为最后一维的初始值
                                                        if (nestedSingleInit->init_val)
                                                        {
                                                            std::vector<int> fullIndices = newIndices;
                                                            fullIndices.push_back(0);  // 当前维度的最后一个索引（对于[1]维度，总是0）
                                                            fullIndices.push_back(lastDimIndex);  // 最后一维的索引
                                                            
                                                            // 生成GEP指令
                                                            size_t elemPtrReg = getNewRegId();
                                                            std::vector<Operand*> gepIndices;
                                                            gepIndices.push_back(getImmeI32Operand(0));
                                                            
                                                            for (int idx : fullIndices)
                                                            {
                                                                size_t idxReg = getNewRegId();
                                                                ArithmeticInst* idxInst = 
                                                                    createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg);
                                                                insert(idxInst);
                                                                gepIndices.push_back(getRegOperand(idxReg));
                                                            }
                                                            
                                                            GEPInst* gepInst = createGEP_I32Inst(varType, getRegOperand(ptrReg), arrayDims, gepIndices, elemPtrReg);
                                                            insert(gepInst);
                                                            
                                                            // 处理初始化值
                                                            if (nestedSingleInit->init_val->attr.val.isConstexpr)
                                                            {
                                                                auto& val = nestedSingleInit->init_val->attr.val.value;
                                                                Operand* initVal;
                                                                if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                                                    val.type == FE::AST::boolType)
                                                                {
                                                                    initVal = getImmeI32Operand(val.getInt());
                                                                }
                                                                else if (val.type == FE::AST::floatType)
                                                                {
                                                                    initVal = getImmeF32Operand(val.getFloat());
                                                                }
                                                                else
                                                                {
                                                                    ERROR("Unsupported initialization type");
                                                                }
                                                                StoreInst* storeInst = createStoreInst(varType, initVal, getRegOperand(elemPtrReg));
                                                                insert(storeInst);
                                                            }
                                                            else
                                                            {
                                                                size_t regBefore = getMaxReg();
                                                                apply(*this, *(nestedSingleInit->init_val), m);
                                                                size_t regAfter = getMaxReg();
                                                                
                                                                if (regAfter > regBefore)
                                                                {
                                                                    size_t resultReg = regAfter;
                                                                    DataType exprType = convert(nestedSingleInit->init_val->attr.val.value.type);
                                                                    if (exprType != varType)
                                                                    {
                                                                        auto convertInsts = createTypeConvertInst(exprType, varType, resultReg);
                                                                        for (auto* inst : convertInsts)
                                                                        {
                                                                            insert(inst);
                                                                        }
                                                                        resultReg = getMaxReg();
                                                                    }
                                                                    StoreInst* storeInst = createStoreInst(varType, resultReg, getRegOperand(elemPtrReg));
                                                                    insert(storeInst);
                                                                }
                                                                else
                                                                {
                                                                    ERROR("Expression did not generate result register");
                                                                }
                                                            }
                                                        }
                                                    }
                                                    else if (auto* deeperNestedList = dynamic_cast<FE::AST::InitializerList*>(nestedItem))
                                                    {
                                                        // 更深层的嵌套列表：递归处理
                                                        processInitList(deeperNestedList, arrayDims, dimIndex + 1, newIndices, flatIndex);
                                                    }
                                                    lastDimIndex++;
                                                }
                                            }
                                        }
                                        else
                                        {
                                            // 正常递归处理嵌套列表
                                            // 嵌套列表使用递归索引（newIndices），不依赖 flatIndex
                                            // 保存处理前的 flatIndex，以便计算嵌套列表消耗的位置
                                            //int flatIndexBefore = flatIndex;
                                            processInitList(nestedList, arrayDims, dimIndex + 1, newIndices, flatIndex);
                                            
                                            // 嵌套列表代表一个行/子数组，处理完后需要更新 flatIndex
                                            // 使其指向该行/子数组结束后的下一个位置
                                            if (dimIndex + 1 < static_cast<int>(arrayDims.size()))
                                            {
                                                // 计算该嵌套列表代表的子数组有多少元素
                                                int elementsInSubArray = 1;
                                                for (int i = dimIndex + 1; i < static_cast<int>(arrayDims.size()); i++)
                                                {
                                                    elementsInSubArray *= arrayDims[i];
                                                }
                                                
                                                // 计算该嵌套列表在 row-major 顺序中的起始位置
                                                // 基于 newIndices（包含了 currentIndices + itemIndex-1）
                                                int rowStartFlatIndex = 0;
                                                if (!newIndices.empty())
                                                {
                                                    for (size_t i = 0; i < newIndices.size(); i++)
                                                    {
                                                        int stride = 1;
                                                        for (size_t j = i + 1; j < arrayDims.size(); j++)
                                                        {
                                                            stride *= arrayDims[j];
                                                        }
                                                        rowStartFlatIndex += newIndices[i] * stride;
                                                    }
                                                }
                                                
                                                // flatIndex 应该指向这个子数组的结束位置
                                                // 即使嵌套列表只初始化了部分元素，它仍然消耗整个子数组
                                                int rowEndFlatIndex = rowStartFlatIndex + elementsInSubArray;
                                                flatIndex = rowEndFlatIndex;
                                            }
                                        }
                                    }
                                }
                            };
                            
                            // 开始处理初始化列表
                            std::vector<int> startIndices;
                            int flatIndex = 0;
                            processInitList(initList, dims, 0, startIndices, flatIndex);
                            
                            // 计算数组总元素数
                            int totalElements = 1;
                            for (int dim : dims)
                            {
                                totalElements *= dim;
                            }
                            
                            // 对未初始化的元素进行零初始化
                            // 如果 flatIndex < totalElements，说明还有未初始化的元素
                            if (flatIndex < totalElements)
                            {
                                int uninitializedElements = totalElements - flatIndex;
                                const int MEMSET_THRESHOLD = 100;
                                
                                if (uninitializedElements > MEMSET_THRESHOLD)
                                {
                                    // 大数组：使用llvm.memset批量初始化
                                    // 需要计算未初始化区域的起始地址
                                    // 计算flatIndex对应的索引
                                    std::vector<int> startIndices;
                                    int remaining = flatIndex;
                                    for (size_t dimIdx = 0; dimIdx < dims.size(); dimIdx++)
                                    {
                                        int stride = 1;
                                        for (size_t j = dimIdx + 1; j < dims.size(); j++)
                                        {
                                            stride *= dims[j];
                                        }
                                        int idx = remaining / stride;
                                        remaining %= stride;
                                        startIndices.push_back(idx);
                                    }
                                    
                                    // 生成GEP指令获取未初始化区域的起始地址
                                    size_t startPtrReg = getNewRegId();
                                    std::vector<Operand*> gepIndices;
                                    gepIndices.push_back(getImmeI32Operand(0));
                                    for (int idx : startIndices)
                                    {
                                        size_t idxReg = getNewRegId();
                                        ArithmeticInst* idxInst = 
                                            createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg);
                                        insert(idxInst);
                                        gepIndices.push_back(getRegOperand(idxReg));
                                    }
                                    GEPInst* startGepInst = createGEP_I32Inst(varType, getRegOperand(ptrReg), dims, gepIndices, startPtrReg);
                                    insert(startGepInst);
                                    
                                    // 调用llvm.memset
                                    int elementSize = (varType == DataType::F32) ? 4 : 4;
                                    int totalBytes = uninitializedElements * elementSize;
                                    
                                    CallInst::argList args;
                                    args.push_back({DataType::PTR, getRegOperand(startPtrReg)});
                                    args.push_back({DataType::I8, getImmeI32Operand(0)});
                                    args.push_back({DataType::I32, getImmeI32Operand(totalBytes)});
                                    args.push_back({DataType::I1, getImmeI32Operand(0)});
                                    
                                    CallInst* memsetCall = createCallInst(DataType::VOID, "llvm.memset.p0.i32", args);
                                    insert(memsetCall);
                                }
                                else
                                {
                                    // 小数组：逐个初始化
                                    Operand* zeroVal;
                                    if (varType == DataType::F32)
                                    {
                                        zeroVal = getImmeF32Operand(0.0f);
                                    }
                                    else
                                    {
                                        zeroVal = getImmeI32Operand(0);
                                    }
                                    
                                    // 零初始化从 flatIndex 到 totalElements-1 的所有元素
                                    for (int i = flatIndex; i < totalElements; i++)
                                    {
                                        // 计算当前元素的索引（row-major顺序）
                                        std::vector<int> indices;
                                        int remaining = i;
                                        for (size_t dimIdx = 0; dimIdx < dims.size(); dimIdx++)
                                        {
                                            int stride = 1;
                                            for (size_t j = dimIdx + 1; j < dims.size(); j++)
                                            {
                                                stride *= dims[j];
                                            }
                                            int idx = remaining / stride;
                                            remaining %= stride;
                                            indices.push_back(idx);
                                        }
                                        
                                        // 生成GEP指令获取元素地址
                                        size_t elemPtrReg = getNewRegId();
                                        std::vector<Operand*> gepIndices;
                                        gepIndices.push_back(getImmeI32Operand(0));
                                        
                                        for (int idx : indices)
                                        {
                                            size_t idxReg = getNewRegId();
                                            ArithmeticInst* idxInst = 
                                                createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg);
                                            insert(idxInst);
                                            gepIndices.push_back(getRegOperand(idxReg));
                                        }
                                        
                                        GEPInst* gepInst = createGEP_I32Inst(varType, getRegOperand(ptrReg), dims, gepIndices, elemPtrReg);
                                        insert(gepInst);
                                        
                                        // 存储零值
                                        StoreInst* storeInst = createStoreInst(varType, zeroVal, getRegOperand(elemPtrReg));
                                        insert(storeInst);
                                    }
                                }
                            }
                            }
                        }
                    }
                }
                // 如果没有初始化，alloca已经分配了空间，LLVM会自动零初始化
            }
        }
    }
}  // namespace ME
