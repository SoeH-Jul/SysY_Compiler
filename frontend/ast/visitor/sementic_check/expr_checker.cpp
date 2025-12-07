#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>
#include <limits>
#include <cmath>

namespace FE::AST
{
    
    bool ASTChecker::visit(LeftValExpr& node)
{
    bool ok = true;

    ASSERT(node.entry && "LeftValExpr has null entry");

    // 1. 查符号表
    VarAttr* attr = symTable.getSymbol(node.entry);
    if (!attr)
    {
        errors.push_back("Undefined variable '" + node.entry->getName() +
                         "' at line " + std::to_string(node.line_num));
        node.attr.val.value.type = voidType;
        return false;
    }

    // 基础类型
    Type* curType = attr->type;

    // 2. 处理数组下标
    if (node.indices)
    {
        int dimUsed = 0;
        for (auto* idx : *(node.indices))
        {
            ok &= apply(*this, *idx);

            // 放宽数组下标类型检查，允许实际上是整数的浮点常量
            auto k = idx->attr.val.value.type->getBaseType();
            bool isIntegerIndex = false;
            
            // 允许整数类型
            if (k == Type_t::INT || k == Type_t::LL || k == Type_t::BOOL)
            {
                isIntegerIndex = true;
            }
            // ⭐⭐ 新增：允许实际上是整数的浮点常量
            else if (k == Type_t::FLOAT && idx->attr.val.isConstexpr)
            {
                float floatValue = idx->attr.val.value.floatValue;
                // 检查浮点数是否是整数（考虑精度误差）
                if (std::abs(floatValue - std::round(floatValue)) < 1e-6f)
                {
                    isIntegerIndex = true;
                    // 在这里进行隐式类型转换，将浮点常量转换为整型常量
                    idx->attr.val.value = VarValue(static_cast<int>(std::round(floatValue)));
                    idx->attr.val.value.type = intType;
                }
            }

            if (!isIntegerIndex)
            {
                errors.push_back("Array index must be integer type at line " +
                                 std::to_string(idx->line_num));
                ok = false;
            }

            ++dimUsed;
        }

        // 移除严格的维度检查
        // 根据实验指导，数组参数检查被简化，只检查基础类型
        // 因此我们不再检查下标数量是否超过数组维度
        
        // 只要有下标访问，就认为是在访问数组元素
        // 最终类型是数组的基础类型
        if (dimUsed > 0)
        {
            // 对于数组访问，结果类型是数组的基础类型
            // 例如：int a[2][2][2] 经过 a[i][j][k] 访问后，结果是 int
            // 对于数组参数，attr->type 是指针类型，需要获取基类型
            if (attr->type->getTypeGroup() == TypeGroup::POINTER)
            {
                // 指针类型：获取基类型
                Type_t baseTypeEnum = attr->type->getBaseType();
                curType = TypeFactory::getBasicType(baseTypeEnum);
            }
            else
            {
                // 非指针类型：直接使用
                curType = attr->type;
            }
            
            // 根据SysY简化规则，我们直接返回基础类型
            // 具体在中间代码生成阶段会处理实际的内存访问
        }

        // 移除原有的严格维度检查代码
        // 只保留基础的类型设置
    }

    // 3. 填写表达式属性
    node.attr.val.value.type = curType;
    node.attr.val.isConstexpr = false;  // 默认左值不是 constexpr

    // ⭐ 4. 若是 const 变量，并且有 constexpr 初始化，左值也应视为 constexpr
    //    例如：const int t = 25;  --> 在表达式中 t 是 constexpr
    auto adjustConstValueType = [&](VarValue& v) {
        if (v.type->getBaseType() == curType->getBaseType()) return;

        Type_t declaredType = curType->getBaseType();
        Type_t actualType   = v.type->getBaseType();

        if (declaredType == Type_t::INT && actualType == Type_t::LL)
        {
            long long llValue = v.llValue;

            if (llValue >= 0x80000000LL && llValue <= 0xFFFFFFFFLL)
            {
                int convertedValue = static_cast<int>(static_cast<unsigned int>(llValue));
                v = VarValue(convertedValue);
            }
            else if (llValue >= std::numeric_limits<int>::min() &&
                     llValue <= std::numeric_limits<int>::max())
            {
                v = VarValue(static_cast<int>(llValue));
            }
        }
        else if (declaredType == Type_t::LL && actualType == Type_t::INT)
        {
            v = VarValue(static_cast<long long>(v.intValue));
        }
    };

    if (attr->isConstDecl && !attr->initList.empty())
    {
        bool     hasConstVal = false;
        VarValue constVal;

        // 无下标访问：直接使用标量常量
        if (!node.indices || node.indices->empty())
        {
            constVal   = attr->initList[0];
            hasConstVal = true;
        }
        else if (attr->arrayDims.size() == (node.indices ? node.indices->size() : 0))
        {
            // 对数组元素访问，所有下标均为 constexpr 时才能折叠
            bool   allConstIdx = true;
            size_t flatIndex   = 0;
            for (size_t i = 0; i < node.indices->size(); ++i)
            {
                auto* idxExpr = (*(node.indices))[i];
                if (!idxExpr || !idxExpr->attr.val.isConstexpr)
                {
                    allConstIdx = false;
                    break;
                }

                int idxVal = idxExpr->attr.val.value.getInt();
                if (idxVal < 0 || idxVal >= attr->arrayDims[i])
                {
                    allConstIdx = false;
                    break;
                }

                int stride = 1;
                for (size_t j = i + 1; j < attr->arrayDims.size(); ++j)
                {
                    stride *= attr->arrayDims[j];
                }
                flatIndex += static_cast<size_t>(idxVal) * stride;
            }

            if (allConstIdx && flatIndex < attr->initList.size())
            {
                constVal    = attr->initList[flatIndex];
                hasConstVal = true;
            }
        }

        if (hasConstVal)
        {
            adjustConstValueType(constVal);
            node.attr.val.isConstexpr = true;
            node.attr.val.value       = constVal;
            return ok;
        }
    }

    return ok;
}



    bool ASTChecker::visit(LiteralExpr& node)
    {
        // 示例实现：字面量表达式的语义检查
        // 字面量总是编译期常量，直接设置属性
        node.attr.val.isConstexpr = true;
        node.attr.val.value       = node.literal;
        
        // 移除未使用的变量 'value'
        // 确保十六进制字面量的类型推断正确
        // 这里我们依赖 type_infer.cpp 的统一处理，不在这里做转换
        
        return true;
    }


    bool ASTChecker::visit(UnaryExpr& node)
{
    // TODO(Lab3-1): 实现一元表达式的语义检查
    // 访问子表达式，检查操作数类型，调用类型推断函数
    //TODO("Lab3-1: Implement UnaryExpr semantic checking");
    bool ok = true;

    // 1. 访问子表达式
    ok &= apply(*this, *node.expr);

    ExprValue operand = node.expr->attr.val;
    bool hasError = false;

    // 2. 使用 typeInfer 推断类型并做常量折叠
    ExprValue result = typeInfer(operand, node.op, node, hasError);

    if (hasError)
    {
        ok = false;
        result.value.type = voidType;
    }

    node.attr.val = result;
    node.attr.op  = node.op;

    return ok;
}

    bool ASTChecker::visit(BinaryExpr& node)
{
    bool ok = true;

    // 1. 访问左右表达式
    ok &= apply(*this, *node.lhs);
    ok &= apply(*this, *node.rhs);

    ExprValue lhs = node.lhs->attr.val;
    ExprValue rhs = node.rhs->attr.val;

    // === 新增：显式检查void类型参与运算 ===
    if (lhs.value.type == voidType) {
        errors.push_back("void expression used in binary operation at line " + 
                        std::to_string(node.line_num));
        ok = false;
    }
    if (rhs.value.type == voidType) {
        errors.push_back("void expression used in binary operation at line " + 
                        std::to_string(node.line_num));
        ok = false;
    }
    
    // 如果有void类型参与运算，直接返回错误
    if (!ok) {
        node.attr.val.value.type = voidType;
        node.attr.val.isConstexpr = false;
        return false;
    }
    // === 新增结束 ===

    bool hasError = false;
    ExprValue result = typeInfer(lhs, rhs, node.op, node, hasError);

    // 4. 错误回退
    if (hasError)
    {
        ok = false;
        result.value.type = voidType;
    }

    node.attr.val = result;
    node.attr.op  = node.op;
    return ok;
}


    bool ASTChecker::visit(CallExpr& node)
{
    // TODO(Lab3-1): 实现函数调用表达式的语义检查
    // 检查函数是否存在，访问实参列表，检查参数数量和类型匹配
    bool ok = true;

    // 1. 函数名必须存在
    if (!node.func)
    {
        errors.push_back("Function call has null function entry at line " +
                         std::to_string(node.line_num));
        return false;
    }

    FE::Sym::Entry* fnEntry = node.func;

    // 2. 是否是已声明的函数
    auto it = funcDecls.find(fnEntry);
    if (it == funcDecls.end())
    {
        errors.push_back("Call to undefined function '" +
                         fnEntry->getName() +
                         "' at line " + std::to_string(node.line_num));
        node.attr.val.value.type = voidType;
        return false;
    }

    FuncDeclStmt* funcDecl = it->second;

    // 3. 期望参数数量
    size_t expect = funcDecl->params ? funcDecl->params->size() : 0;
    size_t actual = node.args ? node.args->size() : 0;

    if (expect != actual)
    {
        errors.push_back("Function '" + fnEntry->getName() + "' expects " +
                         std::to_string(expect) + " arguments but got " +
                         std::to_string(actual) + " at line " +
                         std::to_string(node.line_num));
        ok = false;
    }

    // 4. 实参表达式检查
    if (node.args)
    {
        for (size_t i = 0; i < node.args->size(); i++)
        {
            ExprNode* arg = (*node.args)[i];
            ok &= apply(*this, *arg);

            // 若超过参数个数，也无需类型检查
            if (i >= expect) continue;

            Type* want = (*funcDecl->params)[i]->type;
            Type* got  = arg->attr.val.value.type;

            // 放宽类型检查，允许 bool 到 int 的隐式转换
            if (want->getBaseType() != got->getBaseType())
            {
                // 如果期望是 int，实际是 bool，允许隐式转换
                if (want->getBaseType() == Type_t::INT && got->getBaseType() == Type_t::BOOL)
                {
                    // bool 到 int 的转换总是安全的 (true→1, false→0)
                    continue;
                }
                
                // ⭐⭐ 新增：允许 int 和 float 之间的双向隐式转换
                if ((want->getBaseType() == Type_t::INT && got->getBaseType() == Type_t::FLOAT) ||
                    (want->getBaseType() == Type_t::FLOAT && got->getBaseType() == Type_t::INT))
                {
                    // SysY 允许 int 和 float 之间的隐式转换
                    continue;
                }
                
                // 如果期望是 int，实际是 long long，检查值是否可以安全转换
                if (want->getBaseType() == Type_t::INT && got->getBaseType() == Type_t::LL)
                {
                    long long llValue = arg->attr.val.value.llValue;
                    
                    // 检查是否在 unsigned int 范围内（允许补码转换）
                    if (llValue >= 0x80000000LL && llValue <= 0xFFFFFFFFLL)
                    {
                        // 允许 unsigned → int 的补码转换
                        continue;
                    }
                    // 检查是否在正常 int 范围内
                    else if (llValue >= std::numeric_limits<int>::min() && 
                             llValue <= std::numeric_limits<int>::max())
                    {
                        // 值在 int 范围内，允许隐式转换
                        continue;
                    }
                }
                
                // 如果期望是 long long，实际是 int，允许隐式转换
                if (want->getBaseType() == Type_t::LL && got->getBaseType() == Type_t::INT)
                {
                    // int 到 long long 总是安全的
                    continue;
                }
                
                // 其他类型不匹配的情况报错
                errors.push_back("Argument " + std::to_string(i + 1) +
                                 " to function '" + fnEntry->getName() +
                                 "' has type '" + got->toString() +
                                 "' but expected '" + want->toString() +
                                 "' at line " + std::to_string(node.line_num));
                ok = false;
            }
        }
    }

    // 5. 设置本表达式的类型 = 函数返回类型
    node.attr.val.value.type = funcDecl->retType;
    node.attr.val.isConstexpr = false;  // 调用表达式永远不是 constexpr

    return ok;
}

    bool ASTChecker::visit(CommaExpr& node)
{
    // TODO(Lab3-1): 实现逗号表达式的语义检查
    // 依序访问各子表达式，结果为最后一个表达式的属性
    //TODO("Lab3-1: Implement CommaExpr semantic checking");
    bool ok = true;

    ASSERT(node.exprs && "CommaExpr has null expr list");

    // 依次访问，最终结果 = 最后一个表达式
    for (auto* expr : *(node.exprs))
        ok &= apply(*this, *expr);

    node.attr.val = node.exprs->back()->attr.val;
    return ok;
}
}  // namespace FE::AST
