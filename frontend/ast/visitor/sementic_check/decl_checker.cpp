#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>
#include <limits>
#include <functional>
namespace FE::AST
{
    bool ASTChecker::visit(Initializer& node)
    {
        // 示例实现：单个初始化器的语义检查
        // 1) 访问初始化值表达式
        // 2) 将子表达式的属性拷贝到当前节点
        ASSERT(node.init_val && "Null initializer value");
        bool res  = apply(*this, *node.init_val);
        node.attr = node.init_val->attr;
        return res;
    }

    bool ASTChecker::visit(InitializerList& node)
    {
        // 示例实现：初始化器列表的语义检查
        // 遍历列表中的每个初始化器并逐个访问
        if (!node.init_list) return true;
        bool res = true;
        for (auto* init : *(node.init_list))
        {
            if (!init) continue;
            res &= apply(*this, *init);
        }
        return res;
    }

    bool ASTChecker::visit(VarDeclarator& node)//单个变量声明
{   // 注：变量声明器的初始化器检查由 VarDeclaration::visit() 处理
    // 这里只检查左值表达式本身
    //TODO("Lab3-1: Implement VarDeclarator semantic checking");

    bool ok = true;

    // 1. 检查有没有左值
    ASSERT(node.lval && "VarDeclarator has null lval");

    // 2. 检查左值表达式
    // 例如 LeftValExpr: 会检查变量名是否是合法标识符、数组下标表达式类型是否为 int 等
    // 把表达式类型填写到：node.lval->attr.val.value.type
    ok &= apply(*this, *node.lval);

    // 注：初始化器检查由 VarDeclaration::visit() 负责（在变量被添加到符号表之后）

    return ok;
}

    bool ASTChecker::visit(ParamDeclarator& node)//函数形参检查
{
    // TODO(Lab3-1): 实现函数形参的语义检查
    // 检查形参重定义，处理数组形参的类型退化，将形参加入符号表
    //TODO("Lab3-1: Implement ParamDeclarator semantic checking");
    bool ok = true;

    ASSERT(node.entry && "ParamDeclarator has null entry");
    ASSERT(node.type  && "ParamDeclarator has null type");//形参要有类型和名称

    FE::Sym::Entry* entry = node.entry;
    Type* paramType       = node.type;

    // 形参所在的当前作用域
    int level = symTable.getScopeDepth();
    // 1. 构造 VarAttr：构造函数形参的符号表属性VarAttr，用于把这个参数的信息记录进入符号表
    VarAttr attr;
    attr.isConstDecl = false;          // SysY 形参不允许 const
    attr.type        = paramType;
    attr.scopeLevel  = level;

    // 2. 处理形参的数组维度 dims
    // dims 是 ExprNode* 列表，需要求值（每个维度都是常量表达式）
    if (node.dims && !node.dims->empty())
    {
        // 遍历维度表达式
        for (auto* dimExpr : *(node.dims))
        {
            if (!dimExpr) continue;

            // dimExpr 必须是常量表达式
            ok &= apply(*this, *dimExpr);

            if (!dimExpr->attr.val.isConstexpr)
            {
                errors.push_back("Array parameter dimension must be constexpr at line " +
                                 std::to_string(node.line_num));
                ok = false;
                continue;
            }

            int dimValue = dimExpr->attr.val.getInt();
            // 在参数中，-1 或 0 表示未指定的第一维（如 int a[] 或由语法产生的 -1 占位），对该情况不报错
            if (dimValue < -1)
            {
                errors.push_back("Invalid array dimension in parameter at line " +
                                 std::to_string(node.line_num));
                ok = false;
            }
            else if (dimValue > 0)
            {
                attr.arrayDims.push_back(dimValue);
            }
        }

        // 形参第一维退化为指针
        // float a[10][20]  →  type = float*
        // dims = [10,20] → VarAttr.arrayDims = [20]
        attr.type = TypeFactory::getPtrType(paramType);
        // 比如float a[10][20]
        // → type = float*
        // → arrayDims = {20}

        if (!attr.arrayDims.empty())
        {
            // 去掉第一维
            attr.arrayDims.erase(attr.arrayDims.begin());
        }
    }

    // 3. 检查同一作用域内重定义
    if (auto* exist = symTable.getSymbol(entry))
    {
        if (exist->scopeLevel == level)
        {
            errors.push_back(
                "Parameter '" + entry->getName() +
                "' redefined at line " + std::to_string(node.line_num));
            return false;
        }
    }

    // 4. 形参加入符号表
    symTable.addSymbol(entry, attr);

    return ok;
}

bool ASTChecker::visit(VarDeclaration& node)
{
    bool ok = true;

    ASSERT(node.decls && "VarDeclaration has null declarator list");

    // ============ 第一阶段：收集声明信息 ============
    std::vector<std::tuple<VarDeclarator*, FE::Sym::Entry*, VarAttr>> declInfos;

    for (auto* decl : *(node.decls))
    {
        if (!decl) continue;

        auto* lval = dynamic_cast<LeftValExpr*>(decl->lval);
        if (!lval || !lval->entry)
        {
            errors.push_back("Invalid variable declarator at line " +
                             std::to_string(node.line_num));
            ok = false;
            continue;
        }

        FE::Sym::Entry* entry = lval->entry;

        VarAttr attr;
        attr.isConstDecl = node.isConstDecl;
        attr.type        = node.type;
        attr.scopeLevel  = symTable.getScopeDepth();

        // 处理数组维度：每一维必须是编译期常量（支持 const 变量）
        if (lval->indices)
        {
            for (auto* idxExpr : *(lval->indices))
            {
                if (!idxExpr) continue;
                ok &= apply(*this, *idxExpr);

                if (!idxExpr->attr.val.isConstexpr)
                {
                    errors.push_back("Array dimension must be constexpr at line " +
                                     std::to_string(idxExpr->line_num));
                    ok = false;
                    continue;
                }

                int dimVal = idxExpr->attr.val.getInt();
                if (dimVal <= 0)
                {
                    errors.push_back("Invalid array size at line " +
                                     std::to_string(idxExpr->line_num));
                    ok = false;
                }

                attr.arrayDims.push_back(dimVal);
            }
        }

        // 同一作用域重定义检查
        if (auto* exist = symTable.getSymbol(entry))
        {
            if (exist->scopeLevel == attr.scopeLevel)
            {
                errors.push_back("Variable '" + entry->getName() +
                                 "' redefined at line " +
                                 std::to_string(node.line_num));
                ok = false;
                continue;
            }
        }

        // 处理初始化器
        if (decl->init)
        {
            apply(*this, *decl->init);
            
            // 如果是 const 且初始化器是 constexpr（标量），先把值放进 attr.initList
            if (attr.isConstDecl && decl->init->attr.val.isConstexpr && attr.arrayDims.empty())
            {
                attr.initList.clear();
                attr.initList.push_back(decl->init->attr.val.value);
                
                // 在常量初始化时进行类型转换
                // 确保初始化值的类型与变量声明类型一致
                if (attr.initList[0].type->getBaseType() != attr.type->getBaseType())
                {
                    Type_t declaredType = attr.type->getBaseType();
                    Type_t actualType   = attr.initList[0].type->getBaseType();

                    // int <- long long
                    if (declaredType == Type_t::INT && actualType == Type_t::LL)
                    {
                        long long llValue = attr.initList[0].llValue;

                        if (llValue >= 0x80000000LL && llValue <= 0xFFFFFFFFLL)
                        {
                            int convertedValue = static_cast<int>(static_cast<unsigned int>(llValue));
                            attr.initList[0]  = VarValue(convertedValue);
                        }
                        else if (llValue >= std::numeric_limits<int>::min() &&
                                 llValue <= std::numeric_limits<int>::max())
                        {
                            attr.initList[0] = VarValue(static_cast<int>(llValue));
                        }
                    }
                    // int <- float
                    else if (declaredType == Type_t::INT && actualType == Type_t::FLOAT)
                    {
                        float fv = attr.initList[0].floatValue;
                        attr.initList[0] = VarValue(static_cast<int>(fv));
                    }
                    // long long <- int
                    else if (declaredType == Type_t::LL && actualType == Type_t::INT)
                    {
                        int intValue = attr.initList[0].intValue;
                        attr.initList[0] = VarValue(static_cast<long long>(intValue));
                    }
                    // long long <- float
                    else if (declaredType == Type_t::LL && actualType == Type_t::FLOAT)
                    {
                        float fv = attr.initList[0].floatValue;
                        attr.initList[0] = VarValue(static_cast<long long>(fv));
                    }
                    // float <- int/long long
                    else if (declaredType == Type_t::FLOAT &&
                             (actualType == Type_t::INT || actualType == Type_t::LL))
                    {
                        attr.initList[0] = VarValue(static_cast<float>(attr.initList[0].getInt()));
                    }
                }
            }
            // 如果是数组且初始化器是初始化列表，展平到 attr.initList
            // 对于全局数组，总是展平；对于 const 局部数组，如果所有元素都是 constexpr，也展平
            else if (!attr.arrayDims.empty() && 
                     (symTable.isGlobalScope() || 
                      (attr.isConstDecl && decl->init && 
                       dynamic_cast<InitializerList*>(decl->init))))
            {
                if (auto* initList = dynamic_cast<InitializerList*>(decl->init))
                {
                    // 计算数组总大小
                    int totalSize = 1;
                    for (int dim : attr.arrayDims) totalSize *= dim;
                    
                    // 初始化 initList 为全0
                    attr.initList.clear();
                    attr.initList.resize(totalSize, VarValue(0));
                    
                    // 展平初始化列表的辅助函数
                    // 使用 flatIndex 跟踪行优先顺序的位置
                    std::function<void(InitializerList*, const std::vector<int>&, int, int&)> 
                        flattenInitList = [&](InitializerList* list, 
                                               const std::vector<int>& arrayDims, 
                                               int dimIndex,
                                               int& flatIndex) {
                        if (!list || !list->init_list) return;
                        if (dimIndex >= static_cast<int>(arrayDims.size())) return;
                        
                        int currentDim = arrayDims[dimIndex];
                        int itemIndex = 0;
                        
                        for (auto* initItem : *(list->init_list))
                        {
                            if (itemIndex >= currentDim) break;
                            
                            if (auto* singleInit = dynamic_cast<Initializer*>(initItem))
                            {
                                // 单个初始化值：按行优先顺序填充
                                if (singleInit->init_val && singleInit->init_val->attr.val.isConstexpr)
                                {
                                    // 从 flatIndex 计算多维索引（row-major顺序）
                                    std::vector<int> fullIndices;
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
                                    
                                    // 设置值
                                    if (flatIndex < totalSize)
                                    {
                                        attr.initList[flatIndex] = singleInit->init_val->attr.val.value;
                                    }
                                    flatIndex++;
                                }
                            }
                            else if (auto* nestedList = dynamic_cast<InitializerList*>(initItem))
                            {
                                // 嵌套初始化列表：递归处理下一维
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
                                
                                // 构建 newIndices（用于计算嵌套列表的起始位置）
                                std::vector<int> newIndices;
                                int remainingFlatIndex = flatIndex;
                                for (size_t i = 0; i < static_cast<size_t>(dimIndex + 1) && i < arrayDims.size(); i++)
                                {
                                    int stride = 1;
                                    for (size_t j = i + 1; j < arrayDims.size(); j++)
                                    {
                                        stride *= arrayDims[j];
                                    }
                                    int idx = remainingFlatIndex / stride;
                                    remainingFlatIndex %= stride;
                                    newIndices.push_back(idx);
                                }
                                // 确保 newIndices 有正确的长度
                                while (static_cast<int>(newIndices.size()) < dimIndex + 1)
                                {
                                    newIndices.push_back(0);
                                }
                                newIndices[dimIndex] = rowIndexForNestedList;
                                
                                itemIndex = rowIndexForNestedList + 1;
                                
                                // 检查是否是空初始化列表 {}
                                if (!nestedList->init_list || nestedList->init_list->empty())
                                {
                                    // 空列表：跳过该子数组的所有元素（已初始化为0）
                                    if (dimIndex + 1 < static_cast<int>(arrayDims.size()))
                                    {
                                        int elementsInSubArray = 1;
                                        for (int i = dimIndex + 1; i < static_cast<int>(arrayDims.size()); i++)
                                        {
                                            elementsInSubArray *= arrayDims[i];
                                        }
                                        
                                        // 计算该嵌套列表在 row-major 顺序中的起始位置
                                        int rowStartFlatIndex = 0;
                                        for (size_t i = 0; i < newIndices.size(); i++)
                                        {
                                            int stride = 1;
                                            for (size_t j = i + 1; j < arrayDims.size(); j++)
                                            {
                                                stride *= arrayDims[j];
                                            }
                                            rowStartFlatIndex += newIndices[i] * stride;
                                        }
                                        int rowEndFlatIndex = rowStartFlatIndex + elementsInSubArray;
                                        flatIndex = rowEndFlatIndex;
                                    }
                                }
                                else
                                {
                                    // 检查下一维是否是倒数第二维，且嵌套列表包含标量值
                                    int nextDimIndex = dimIndex + 1;
                                    bool isSecondLastDim = (nextDimIndex == static_cast<int>(arrayDims.size()) - 2);
                                    bool containsScalars = false;
                                    if (isSecondLastDim && nestedList->init_list)
                                    {
                                        for (auto* nestedItem : *(nestedList->init_list))
                                        {
                                            if (dynamic_cast<Initializer*>(nestedItem))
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
                                                
                                                if (auto* nestedSingleInit = dynamic_cast<Initializer*>(nestedItem))
                                                {
                                                    if (nestedSingleInit->init_val && nestedSingleInit->init_val->attr.val.isConstexpr)
                                                    {
                                                        // 构建完整索引：newIndices + 0 + lastDimIndex
                                                        std::vector<int> fullIndices = newIndices;
                                                        fullIndices.push_back(0);  // 当前维度的索引（对于[1]维度，总是0）
                                                        fullIndices.push_back(lastDimIndex);  // 最后一维的索引
                                                        
                                                        // 计算在一维数组中的位置
                                                        int flatIdx = 0;
                                                        for (size_t i = 0; i < fullIndices.size(); i++)
                                                        {
                                                            int stride = 1;
                                                            for (size_t j = i + 1; j < arrayDims.size(); j++)
                                                            {
                                                                stride *= arrayDims[j];
                                                            }
                                                            flatIdx += fullIndices[i] * stride;
                                                        }
                                                        
                                                        // 设置值
                                                        if (flatIdx < totalSize)
                                                        {
                                                            attr.initList[flatIdx] = nestedSingleInit->init_val->attr.val.value;
                                                        }
                                                    }
                                                }
                                                else if (auto* deeperNestedList = dynamic_cast<InitializerList*>(nestedItem))
                                                {
                                                    // 更深层的嵌套列表：递归处理
                                                    flattenInitList(deeperNestedList, arrayDims, dimIndex + 1, flatIndex);
                                                }
                                                lastDimIndex++;
                                            }
                                            
                                            // 更新 flatIndex：该嵌套列表消耗整个子数组
                                            if (dimIndex + 1 < static_cast<int>(arrayDims.size()))
                                            {
                                                int elementsInSubArray = 1;
                                                for (int i = dimIndex + 1; i < static_cast<int>(arrayDims.size()); i++)
                                                {
                                                    elementsInSubArray *= arrayDims[i];
                                                }
                                                
                                                int rowStartFlatIndex = 0;
                                                for (size_t i = 0; i < newIndices.size(); i++)
                                                {
                                                    int stride = 1;
                                                    for (size_t j = i + 1; j < arrayDims.size(); j++)
                                                    {
                                                        stride *= arrayDims[j];
                                                    }
                                                    rowStartFlatIndex += newIndices[i] * stride;
                                                }
                                                
                                                int rowEndFlatIndex = rowStartFlatIndex + elementsInSubArray;
                                                flatIndex = rowEndFlatIndex;
                                            }
                                        }
                                    }
                                    else
                                    {
                                        // 正常递归处理嵌套列表
                                        flattenInitList(nestedList, arrayDims, dimIndex + 1, flatIndex);
                                        
                                        // 嵌套列表代表一个行/子数组，处理完后需要更新 flatIndex
                                        // 使其指向该行/子数组结束后的下一个位置
                                        if (dimIndex + 1 < static_cast<int>(arrayDims.size()))
                                        {
                                            int elementsInSubArray = 1;
                                            for (int i = dimIndex + 1; i < static_cast<int>(arrayDims.size()); i++)
                                            {
                                                elementsInSubArray *= arrayDims[i];
                                            }
                                            
                                            // 计算该嵌套列表在 row-major 顺序中的起始位置
                                            int rowStartFlatIndex = 0;
                                            for (size_t i = 0; i < newIndices.size(); i++)
                                            {
                                                int stride = 1;
                                                for (size_t j = i + 1; j < arrayDims.size(); j++)
                                                {
                                                    stride *= arrayDims[j];
                                                }
                                                rowStartFlatIndex += newIndices[i] * stride;
                                            }
                                            
                                            // flatIndex 应该指向这个子数组的结束位置
                                            // 即使嵌套列表只初始化了部分元素，它仍然消耗整个子数组
                                            int rowEndFlatIndex = rowStartFlatIndex + elementsInSubArray;
                                            flatIndex = rowEndFlatIndex;
                                        }
                                    }
                                }
                            }
                        }
                    };
                    
                    // 开始展平初始化列表
                    int flatIndex = 0;
                    flattenInitList(initList, attr.arrayDims, 0, flatIndex);
                }
            }
        }

        declInfos.push_back(std::make_tuple(decl, entry, attr));
    }

    // ============ 第二阶段：加入符号表 ============
    for (auto& [decl, entry, attr] : declInfos)
    {
        symTable.addSymbol(entry, attr);

        if (symTable.isGlobalScope())
            glbSymbols[entry] = attr;
    }

    // ============ 第三阶段：完整语义检查 ============
    for (auto& [decl, entry, attr] : declInfos)
    {
        auto* lval = dynamic_cast<LeftValExpr*>(decl->lval);
        ASSERT(lval && "lval should be LeftValExpr");
        ok &= apply(*this, *lval);

        if (decl->init)
        {
            ok &= apply(*this, *decl->init);

            // 区分"标量变量"和"数组变量"
            bool isArrayVar = !attr.arrayDims.empty();

            // 只有标量变量才做简单的"类型兼容"检查
            if (!isArrayVar)
            {
                Type* varType  = attr.type;
                Type* initType = decl->init->attr.val.value.type;

                if (varType && initType)
                {
                    auto kL = varType->getBaseType();
                    auto kR = initType->getBaseType();

                    auto isNumeric = [](Type_t k) {
                        return k == Type_t::INT   ||
                               k == Type_t::LL    ||
                               k == Type_t::FLOAT ||
                               k == Type_t::BOOL;
                    };

                    // 放宽类型兼容性检查
                    bool compatible = false;
                    if (kL == kR)
                        compatible = true;
                    else if (isNumeric(kL) && isNumeric(kR))
                    {
                        // 允许 long long 到 int 的隐式转换（包括 unsigned → int）
                        if (kL == Type_t::INT && kR == Type_t::LL)
                        {
                            long long llValue = decl->init->attr.val.value.llValue;
                            // 检查是否在允许的转换范围内
                            if ((llValue >= 0x80000000LL && llValue <= 0xFFFFFFFFLL) ||
                                (llValue >= std::numeric_limits<int>::min() && 
                                 llValue <= std::numeric_limits<int>::max()))
                            {
                                compatible = true;
                            }
                        }
                        else if (kL == Type_t::LL && kR == Type_t::INT)
                        {
                            // int 到 long long 总是安全的
                            compatible = true;
                        }
                        else
                        {
                            // 其他数值类型转换
                            compatible = true;
                        }
                    }

                    if (!compatible)
                    {
                        errors.push_back(
                            "Type mismatch in variable initializer at line " +
                            std::to_string(decl->line_num));
                        ok = false;
                    }
                }
            }
            // 如果是数组变量（isArrayVar == true），这里先不做简单的标量类型比较，
            // 以后可以单独实现"初始化列表 vs 数组维度"的更精细检查。

            // 全局 const 必须用 constexpr 初始化 - 修复嵌套数组初始化器检查
            if (symTable.isGlobalScope() && attr.isConstDecl)
            {
                bool isConstexprInit = false;
                
                // 对于数组初始化，检查是否所有初始化元素都是常量
                if (auto* initList = dynamic_cast<InitializerList*>(decl->init))
                {
                    // 数组初始化器：如果所有元素都是常量表达式，则整个初始化器是常量
                    isConstexprInit = true;
                    if (initList->init_list)
                    {
                        for (auto* initDecl : *(initList->init_list))
                        {
                            if (!initDecl) continue;
                            
                            // 递归检查嵌套的初始化列表
                            if (auto* nestedList = dynamic_cast<InitializerList*>(initDecl))
                            {
                                // 嵌套的初始化列表：递归检查所有元素
                                bool nestedConstexpr = true;
                                if (nestedList->init_list)
                                {
                                    for (auto* nestedInit : *(nestedList->init_list))
                                    {
                                        if (!nestedInit) continue;
                                        if (!nestedInit->attr.val.isConstexpr)
                                        {
                                            nestedConstexpr = false;
                                            break;
                                        }
                                    }
                                }
                                if (!nestedConstexpr)
                                {
                                    isConstexprInit = false;
                                    break;
                                }
                            }
                            else
                            {
                                // 普通初始化器：直接检查常量性
                                if (!initDecl->attr.val.isConstexpr)
                                {
                                    isConstexprInit = false;
                                    break;
                                }
                            }
                        }
                    }
                }
                else
                {
                    // 标量初始化：直接使用原有的判断
                    isConstexprInit = decl->init->attr.val.isConstexpr;
                }
                
                if (!isConstexprInit)
                {
                    errors.push_back("Global const variable '" +
                                     entry->getName() +
                                     "' must be initialized with constexpr at line " +
                                     std::to_string(decl->line_num));
                    ok = false;
                }
            }

            // 把 const 的编译期值写回符号表，方便后面当成 constexpr 使用
            if (attr.isConstDecl && decl->init->attr.val.isConstexpr)
            {
                auto convertConstVal = [&](VarValue v, Type* targetType) {
                    Type_t declaredType = targetType->getBaseType();
                    Type_t actualType   = v.type->getBaseType();
                    if (declaredType == actualType) return v;

                    if (declaredType == Type_t::INT)
                    {
                        if (actualType == Type_t::LL) return VarValue(static_cast<int>(v.llValue));
                        if (actualType == Type_t::FLOAT) return VarValue(static_cast<int>(v.floatValue));
                    }
                    else if (declaredType == Type_t::LL)
                    {
                        if (actualType == Type_t::INT) return VarValue(static_cast<long long>(v.intValue));
                        if (actualType == Type_t::FLOAT) return VarValue(static_cast<long long>(v.floatValue));
                    }
                    else if (declaredType == Type_t::FLOAT)
                    {
                        if (actualType == Type_t::INT || actualType == Type_t::LL)
                            return VarValue(static_cast<float>(v.getInt()));
                    }
                    return v;
                };

                VarAttr* record = symTable.getSymbol(entry);
                if (record)
                {
                    record->initList.clear();
                    record->initList.push_back(convertConstVal(decl->init->attr.val.value, attr.type));
                }
            }
        }
    }

    return ok;
}

}  // namespace FE::AST
