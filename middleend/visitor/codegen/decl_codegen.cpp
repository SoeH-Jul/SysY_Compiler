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

                bool initialized = false;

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
                                initialized = true;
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
                                    initialized = true;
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
                        // 数组初始化列表：先整体清零，再按行优先顺序写入显式初始化项
                        if (initList->init_list)
                        {
                            initialized = true;
                            std::vector<int> dims;
                            if (lval->indices)
                            {
                                for (auto* idxExpr : *(lval->indices))
                                {
                                    if (idxExpr && idxExpr->attr.val.isConstexpr)
                                    {
                                        dims.push_back(idxExpr->attr.val.value.getInt());
                                    }
                                }
                            }

                            int totalElements = 1;
                            for (int dim : dims) totalElements *= dim;

                            // 先将数组全部置零，保证未显式赋值的元素符合默认初始化规则
                            if (totalElements > 0)
                            {
                                int elementSize = (varType == DataType::F32) ? 4 : 4;
                                int totalBytes  = totalElements * elementSize;

                                CallInst::argList args;
                                args.push_back({DataType::PTR, getRegOperand(ptrReg)});
                                args.push_back({DataType::I8, getImmeI32Operand(0)});
                                args.push_back({DataType::I32, getImmeI32Operand(totalBytes)});
                                args.push_back({DataType::I1, getImmeI32Operand(0)});
                                insert(createCallInst(DataType::VOID, "llvm.memset.p0.i32", args));
                            }

                            // 辅助：将行优先下标展开为各维度索引
                            auto flatToIndices = [&](int flat) {
                                std::vector<int> indices;
                                int remaining = flat;
                                for (size_t dimIdx = 0; dimIdx < dims.size(); ++dimIdx)
                                {
                                    int stride = 1;
                                    for (size_t j = dimIdx + 1; j < dims.size(); ++j) stride *= dims[j];
                                    int idx = (stride == 0) ? 0 : remaining / stride;
                                    remaining = (stride == 0) ? 0 : remaining % stride;
                                    indices.push_back(idx);
                                }
                                return indices;
                            };

                            // 辅助：在指定行优先位置写入一个初始化表达式
                            auto storeValueAtFlatIndex = [&](FE::AST::ExprNode* expr, int flatIndex) {
                                if (!expr || dims.empty()) return;

                                std::vector<int> indices = flatToIndices(flatIndex);
                                size_t           elemPtrReg = getNewRegId();
                                std::vector<Operand*> gepIndices;
                                gepIndices.push_back(getImmeI32Operand(0));
                                for (int idx : indices)
                                {
                                    size_t idxReg = getNewRegId();
                                    insert(createArithmeticI32Inst_ImmeAll(Operator::ADD, idx, 0, idxReg));
                                    gepIndices.push_back(getRegOperand(idxReg));
                                }
                                insert(createGEP_I32Inst(varType, getRegOperand(ptrReg), dims, gepIndices, elemPtrReg));

                                auto emitStore = [&](Operand* valueOp) {
                                    insert(createStoreInst(varType, valueOp, getRegOperand(elemPtrReg)));
                                };

                                if (expr->attr.val.isConstexpr)
                                {
                                    auto& val = expr->attr.val.value;
                                    if (varType == DataType::F32)
                                    {
                                        if (val.type == FE::AST::floatType)
                                            emitStore(getImmeF32Operand(val.getFloat()));
                                        else
                                            emitStore(getImmeF32Operand(static_cast<float>(val.getInt())));
                                    }
                                    else
                                    {
                                        emitStore(getImmeI32Operand(val.getInt()));
                                    }
                                }
                                else
                                {
                                    size_t regBefore = getMaxReg();
                                    apply(*this, *expr, m);
                                    size_t resultReg = getMaxReg();
                                    if (resultReg <= regBefore) ERROR("Expression did not generate result register");

                                    DataType exprType = convert(expr->attr.val.value.type);
                                    if (exprType != varType)
                                    {
                                        auto convertInsts = createTypeConvertInst(exprType, varType, resultReg);
                                        for (auto* inst : convertInsts) insert(inst);
                                        resultReg = getMaxReg();
                                    }
                                    emitStore(getRegOperand(resultReg));
                                }
                            };

                            // 递归处理初始化列表，遇到子列表时对齐到其子数组起始位置
                            std::function<void(FE::AST::InitializerList*, int, int&)> processInitList =
                                [&](FE::AST::InitializerList* list, int dimIndex, int& flatIndex) {
                                    if (!list || !list->init_list) return;
                                    if (dimIndex >= static_cast<int>(dims.size())) return;

                                    int subArraySize = 1;
                                    for (size_t i = dimIndex + 1; i < dims.size(); ++i) subArraySize *= dims[i];

                                    for (auto* initItem : *(list->init_list))
                                    {
                                        if (flatIndex >= totalElements) return;

                                        if (auto* nestedList = dynamic_cast<FE::AST::InitializerList*>(initItem))
                                        {
                                            int startFlat = (subArraySize == 0) ? flatIndex : (flatIndex / subArraySize) * subArraySize;
                                            int nestedFlat = startFlat;
                                            processInitList(nestedList, dimIndex + 1, nestedFlat);
                                            flatIndex = startFlat + (subArraySize == 0 ? 0 : subArraySize);
                                        }
                                        else if (auto* singleInit = dynamic_cast<FE::AST::Initializer*>(initItem))
                                        {
                                            storeValueAtFlatIndex(singleInit->init_val, flatIndex);
                                            flatIndex += 1;
                                        }
                                    }
                                };

                            int flatIndex = 0;
                            processInitList(initList, 0, flatIndex);
                        }
                    }
                }
                if (!initialized && lval->indices && !lval->indices->empty())
                {
                    // 未显式初始化的局部数组按语言约定默认清零
                    std::vector<int> dims;
                    for (auto* idxExpr : *(lval->indices))
                    {
                        if (idxExpr && idxExpr->attr.val.isConstexpr)
                        {
                            dims.push_back(idxExpr->attr.val.value.getInt());
                        }
                    }

                    int totalElements = 1;
                    for (int dim : dims) totalElements *= dim;

                    if (totalElements > 0)
                    {
                        int elementSize = (varType == DataType::F32) ? 4 : 4;
                        int totalBytes  = totalElements * elementSize;

                        CallInst::argList args;
                        args.push_back({DataType::PTR, getRegOperand(ptrReg)});
                        args.push_back({DataType::I8, getImmeI32Operand(0)});
                        args.push_back({DataType::I32, getImmeI32Operand(totalBytes)});
                        args.push_back({DataType::I1, getImmeI32Operand(0)});
                        insert(createCallInst(DataType::VOID, "llvm.memset.p0.i32", args));
                    }
                }
                // 如果没有初始化，alloca已经分配了空间，LLVM会自动零初始化
            }
        }
    }
}  // namespace ME
lo..