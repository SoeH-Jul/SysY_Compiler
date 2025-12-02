#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <limits>
#include <climits>
#include <type_traits>
#include <functional>
// 输入：ExprValue（表达式的类型 + 值 + 是否编译期常量）、操作符 Operator、当前 AST 节点 Node
// 输出：新的 ExprValue：

// 推断后的结果类型（int/float/bool/...）

// 如果参与运算的都是编译期常量，就直接算出结果（常量折叠）
// 如果遇到非法运算（如 float % 2，除 0 等）就往 errors 里写错误，并标记 hasError = true

// ASTChecker::typeInfer(...) 有两个重载：
// 一元运算：-x, +x, !x
// 二元运算：x + y, x * y, x > y 等

// 所有复杂逻辑都在这个文件里封装好了，别的地方只要调这两个接口。

namespace FE::AST
{ /*
   * 本文件实现了两个typeInfer函数。读懂这段代码，你能更好地理解如何在编译期进行常量计算。
   */

   // 两个数做算术运算时，先确定算什么类型。
    static Type* promoteType(Type* a, Type* b)
    {
        Type_t kindA = a->getBaseType();
        Type_t kindB = b->getBaseType();

        // ⭐⭐ 关键修改：bool 参与算术运算时提升为 int
        if (kindA == Type_t::BOOL) kindA = Type_t::INT;
        if (kindB == Type_t::BOOL) kindB = Type_t::INT;

        if (kindA == Type_t::FLOAT || kindB == Type_t::FLOAT) return floatType;
        if (kindA == Type_t::LL || kindB == Type_t::LL) return llType;
        return intType;
    }
//     优先级：
// 只要有 float → 结果先按 float 算
// 否则只要有 long long → 结果按 long long
// 否则就是 int


    //决定运算结果的"外层类型"。
    static Type* getResultType(Type* operandType, Operator op)
    {
        if (op == Operator::GT || op == Operator::GE || op == Operator::LT || op == Operator::LE ||
            op == Operator::EQ || op == Operator::NEQ || op == Operator::AND || op == Operator::OR)
            return boolType;

        // 逻辑非运算符的结果是 bool
        if (op == Operator::NOT)
            return boolType;

        if (op == Operator::ADD || op == Operator::SUB)
            if (operandType->getBaseType() == Type_t::BOOL) return intType;
        //对 bool 做 + 或 - 会先提升成 int（比如 true + true → 2）
        return operandType;//其他情况结果类型就等于操作数类型（比如 -3 还是 int）
    }

    template <typename T>
    static T getValue(const VarValue& val)//varvalue在ast_defs中
    //把内部存储的值转换成目标类型 T（int/ll/float/bool）。
//     如果你要 int：
// BOOL → 0/1
// INT → 原值
// LL → 强转成 int
// FLOAT → 强转成 int
// 如果你要 float：
// 全部转成 float
// 如果你要 bool：
// INT/LL：非 0 为 true
// FLOAT：非 0.0 为 true
        {
        Type_t valType = val.type->getBaseType();

        if constexpr (std::is_same_v<T, int>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return static_cast<int>(val.boolValue);
                case Type_t::INT: return val.intValue;
                case Type_t::LL: return static_cast<int>(val.llValue);
                case Type_t::FLOAT: return static_cast<int>(val.floatValue);
                default: return 0;
            }
        }
        else if constexpr (std::is_same_v<T, long long>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return static_cast<long long>(val.boolValue);
                case Type_t::INT: return static_cast<long long>(val.intValue);
                case Type_t::LL: return val.llValue;
                case Type_t::FLOAT: return static_cast<long long>(val.floatValue);
                default: return 0LL;
            }
        }
        else if constexpr (std::is_same_v<T, float>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return static_cast<float>(val.boolValue);
                case Type_t::INT: return static_cast<float>(val.intValue);
                case Type_t::LL: return static_cast<float>(val.llValue);
                case Type_t::FLOAT: return val.floatValue;
                default: return 0.0f;
            }
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            switch (valType)
            {
                case Type_t::BOOL: return val.boolValue;
                case Type_t::INT: return val.intValue != 0;
                case Type_t::LL: return val.llValue != 0;
                case Type_t::FLOAT: return val.floatValue != 0.0f;
                default: return false;
            }
        }
        else
            static_assert(sizeof(T) == 0, "Unsupported type");
    }

    template <typename T>
    static VarValue makeVarValue(T value)
//     反向操作：根据给定的 T 构造一个带类型的 VarValue，比如：
// 传 int → VarValue(int)，内部 type == INT
// 传 float → VarValue(float)，内部 type == FLOAT
    {
        if constexpr (std::is_same_v<T, int>)
            return VarValue(static_cast<int>(value));
        else if constexpr (std::is_same_v<T, long long>)
            return VarValue(static_cast<long long>(value));
        else if constexpr (std::is_same_v<T, float>)
            return VarValue(static_cast<float>(value));
        else if constexpr (std::is_same_v<T, bool>)
            return VarValue(static_cast<bool>(value));
        else
            static_assert(sizeof(T) == 0, "Unsupported type");
    }

    //前两个配合使用：先把左右操作数转换为需要的类型 T，再算，再通过 makeVarValue 打包回 VarValue。


    //整数运算结果的特别处理
    static ExprValue handleIntegerResult(long long result, Type* preferredType, bool isConst)
    {
        ExprValue exprVal;
        exprVal.isConstexpr = isConst;

        if (preferredType->getBaseType() == Type_t::FLOAT)
        {
            exprVal.value = VarValue(static_cast<float>(result));
        }
        else 
        {
            // ⭐⭐ 关键修改：添加 unsigned int 到 int 的补码转换
            if (preferredType->getBaseType() == Type_t::INT)
            {
                // 处理 unsigned int 范围的值 (0x80000000 - 0xFFFFFFFF)
                if (result >= 0x80000000LL && result <= 0xFFFFFFFFLL)
                {
                    // 补码转换：unsigned → int
                    // 0x80000000 (2147483648) → -2147483648
                    // 0x80000001 (2147483649) → -2147483647
                    // ...
                    // 0xFFFFFFFF (4294967295) → -1
                    int convertedValue = static_cast<int>(static_cast<unsigned int>(result));
                    exprVal.value = VarValue(convertedValue);
                }
                // 特殊处理：-2147483648 的情况（虽然已经在上面处理了，但保留作为明确标记）
                else if (result == -2147483648LL)
                {
                    exprVal.value = VarValue(static_cast<int>(-2147483648));
                }
                // 正常范围检查
                else if (result >= std::numeric_limits<int>::min() && 
                         result <= std::numeric_limits<int>::max())
                {
                    exprVal.value = VarValue(static_cast<int>(result));
                }
                else
                {
                    // 其他超出范围的情况，保持为 long long
                    exprVal.value = VarValue(result);
                }
            }
            else
            {
                // 期望类型不是 int，直接使用原值
                exprVal.value = VarValue(result);
            }
        }

        return exprVal;
    }
// 算术结果先在 long long 上算，防止中间溢出
// 再根据 preferredType 决定最终存成 int / ll / float

// 逻辑：
// 如果期望类型是 float → 直接转成 float 存

// 否则：
// 如果 result 在 int 范围内 且 期望类型不是 LL
// → 存成 int（节省空间，也符合 SysY 默认 int）

// 否则 → 存成 long long

    //一元运算
    template <typename T>
    static ExprValue performUnaryOp(const ExprValue& operand, Operator op, Type* resultType,
        std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        ExprValue result;
        result.isConstexpr = operand.isConstexpr;
        result.value.type  = resultType;

        if (!result.isConstexpr) return result;

        T value = getValue<T>(operand.value);

        switch (op)
        {
            case Operator::ADD: result.value = makeVarValue(+value); break;
            case Operator::SUB:
                if constexpr (std::is_same_v<T, int>)
                {
                    if (value == INT_MIN)
                        return handleIntegerResult(2147483648LL, resultType, operand.isConstexpr);
                    else
                        return handleIntegerResult(-static_cast<long long>(value), resultType, operand.isConstexpr);
                }
                else if constexpr (std::is_same_v<T, long long>)
                {
                    // 特殊处理：2147483648 取负的情况
                    if (value == 2147483648LL)
                        return handleIntegerResult(-2147483648LL, resultType, operand.isConstexpr);
                    else
                        return handleIntegerResult(-value, resultType, operand.isConstexpr);
                }
                else
                    result.value = makeVarValue(-value);
                break;
            case Operator::NOT: result.value = makeVarValue(!value); break;
            default:
                errors.push_back("Invalid unary operator: " + toString(op) + " at line " + std::to_string(lineNum));
                hasError           = true;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                return result;
        }

        return result;
    }
// 如果是常量：
// 先用 getValue<T> 取出值（按模板参数 T 的类型）

// 然后根据 op 做：
// +x → 原样返回
// -x →
// 如果是 int 且值是 INT_MIN，单独处理：
// 因为 -INT_MIN 在 32 位有溢出，需要用 2147483648LL 这个 long long 结果
// 否则就正常取负数
// !x → 转成 bool 取反

    //二元运算
    template <typename T>
    static ExprValue performBinaryOp(const ExprValue& lhs, const ExprValue& rhs, Operator op, Type* resultType,
        std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        //先判断是否能做"编译期常量折叠"
        ExprValue result;
        result.isConstexpr = lhs.isConstexpr && rhs.isConstexpr;
        result.value.type  = resultType;

        // === 所有语义检查都应该在常量检查之前 ===
        
        // 1. 检查浮点数非法操作
        if (op == Operator::MOD && std::is_same_v<T, float>)
        {
            errors.push_back("Invalid modulus operation for float at line " + std::to_string(lineNum));
            hasError           = true;
            result.value       = VarValue();
            result.value.type  = voidType;
            result.isConstexpr = false;
            return result;
        }

        if ((op == Operator::BITOR || op == Operator::BITAND) && std::is_same_v<T, float>)
        {
            errors.push_back("Invalid bitwise operation for float at line " + std::to_string(lineNum));
            hasError           = true;
            result.value       = VarValue();
            result.value.type  = voidType;
            result.isConstexpr = false;
            return result;
        }

        // 2. 检查除零（包括常量和非常量）
        if ((op == Operator::DIV || op == Operator::MOD) && rhs.isConstexpr)
        {
            T rvalue = getValue<T>(rhs.value);
            if (rvalue == 0)
            {
                errors.push_back(toString(op) + " operation with zero divisor at line " + std::to_string(lineNum));
                hasError           = true;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                return result;
            }
        }

        //只有左右两边都是常量，才会真的计算出数值
        //如果任一边不是常量，只负责类型推断，不算值（直接 return result）
        if (!result.isConstexpr) return result;

        T lvalue = getValue<T>(lhs.value);
        T rvalue = getValue<T>(rhs.value);

        //真正计算
        switch (op)
        {
            case Operator::ADD:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) + static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue + rvalue);
                break;
            case Operator::SUB:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) - static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue - rvalue);
                break;
            case Operator::MUL:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) * static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue * rvalue);
                break;
            case Operator::DIV:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) / static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                else
                    result.value = makeVarValue(lvalue / rvalue);
                break;
            case Operator::MOD:
                if constexpr (std::is_integral_v<T>)
                    return handleIntegerResult(static_cast<long long>(lvalue) % static_cast<long long>(rvalue),
                        resultType,
                        result.isConstexpr);
                break;
            case Operator::GT: result.value = makeVarValue(lvalue > rvalue); break;
            case Operator::GE: result.value = makeVarValue(lvalue >= rvalue); break;
            case Operator::LT: result.value = makeVarValue(lvalue < rvalue); break;
            case Operator::LE: result.value = makeVarValue(lvalue <= rvalue); break;
            case Operator::EQ: result.value = makeVarValue(lvalue == rvalue); break;
            case Operator::NEQ: result.value = makeVarValue(lvalue != rvalue); break;
            case Operator::BITOR:
                if constexpr (std::is_integral_v<T>) result.value = makeVarValue(lvalue | rvalue);
                break;
            case Operator::BITAND:
                if constexpr (std::is_integral_v<T>) result.value = makeVarValue(lvalue & rvalue);
                break;
            case Operator::AND: result.value = makeVarValue(lvalue && rvalue); break;
            case Operator::OR: result.value = makeVarValue(lvalue || rvalue); break;
            case Operator::ASSIGN: result.value = makeVarValue(rvalue); break;
            default:
                errors.push_back("Invalid binary operator: " + toString(op) + " at line " + std::to_string(lineNum));
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                return result;
        }

        return result;
    }
// 算术类：+ - * / %

// 整型：用 handleIntegerResult 防止溢出 & 决定最终是 int 还是 ll

// 浮点：直接 lvalue + rvalue 等

// 比较类：>, <, >=, <=, ==, != → 结果是 bool（makeVarValue(bool)）

// 位运算类：| &（仅整型）

// 逻辑类：&& ||

// 赋值类：ASSIGN → 结果值就是右值

    //dispatch：根据基础类型选择模板参数
    //一元
    static ExprValue dispatchUnaryOp(Type_t kind, const ExprValue& operand, Operator op, Type* resultType,
        std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        switch (kind)
        {
            case Type_t::BOOL:
            case Type_t::INT: return performUnaryOp<int>(operand, op, resultType, errors, lineNum, hasError);
            case Type_t::LL: return performUnaryOp<long long>(operand, op, resultType, errors, lineNum, hasError);
            case Type_t::FLOAT: return performUnaryOp<float>(operand, op, resultType, errors, lineNum, hasError);
            default:
                ExprValue result;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                hasError           = true;
                return result;
        }
    }
//     如果表达式类型是 int/bool → 用 performUnaryOp<int>
// long long → performUnaryOp<long long>
// float → performUnaryOp<float>
// 这样上层调用不用管模板参数，统一走 dispatchUnaryOp。

    //dispatch：根据基础类型选择模板参数
    //二元
    static ExprValue dispatchBinaryOp(Type_t kind, const ExprValue& lhs, const ExprValue& rhs, Operator op,
        Type* resultType, std::vector<std::string>& errors, int lineNum, bool& hasError)
    {
        switch (kind)
        {
            case Type_t::BOOL:
            case Type_t::INT: return performBinaryOp<int>(lhs, rhs, op, resultType, errors, lineNum, hasError);
            case Type_t::LL: return performBinaryOp<long long>(lhs, rhs, op, resultType, errors, lineNum, hasError);
            case Type_t::FLOAT: return performBinaryOp<float>(lhs, rhs, op, resultType, errors, lineNum, hasError);
            
            default:
                ExprValue result;
                result.value       = VarValue();
                result.value.type  = voidType;
                result.isConstexpr = false;
                hasError           = true;
                return result;
        }
    }

    //真正对外的接口：ASTChecker::typeInfer(...)

    //一元
    ExprValue ASTChecker::typeInfer(const ExprValue& operand, Operator op, const Node& node, bool& hasError)
    {
        Type* operandType = operand.value.type;
        Type* resultType  = getResultType(operandType, op);

        return dispatchUnaryOp(operandType->getBaseType(), operand, op, resultType, errors, node.line_num, hasError);
    }
// 先根据运算符算出结果类型 resultType
// 然后把任务交给 dispatchUnaryOp → 进一步走模板函数

    ExprValue ASTChecker::typeInfer(
    const ExprValue& lhs, const ExprValue& rhs, Operator op, const Node& node, bool& hasError)
{
    Type* promotedType = promoteType(lhs.value.type, rhs.value.type);
    Type* resultType   = getResultType(promotedType, op);

    // === 原始逻辑 ===
    return dispatchBinaryOp(promotedType->getBaseType(),
                            lhs, rhs, op, resultType,
                            errors, node.line_num, hasError);
}

// 先做类型提升：promoteType(lhs.type, rhs.type)——决定以哪种类型计算
// 再根据 op 决定"外层结果类型"（比如比较运算改成 bool）
// 然后进入 dispatchBinaryOp → 模板函数

}  // namespace FE::AST