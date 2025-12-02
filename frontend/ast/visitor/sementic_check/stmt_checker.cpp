#include <frontend/ast/visitor/sementic_check/ast_checker.h>
#include <debug.h>

namespace FE::AST
{
    bool ASTChecker::visit(ExprStmt& node)
    {
        // 示例实现：表达式语句的语义检查
        // 空表达式直接通过，否则访问内部表达式
        if (!node.expr) return true;
        return apply(*this, *node.expr);
    }

    bool ASTChecker::visit(FuncDeclStmt& node)
    {
        // TODO(Lab3-1): 实现函数声明的语义检查
        // 检查作用域，记录函数信息，处理形参和函数体，检查返回语句

        bool ok = true;

        ASSERT(node.entry && "FuncDeclStmt has null entry");
        ASSERT(node.retType && "FuncDeclStmt has null retType");

        FE::Sym::Entry* fEntry = node.entry;

        // 1. 记录函数声明（放入 funcDecls，便于 CallExpr 使用）
        auto it = funcDecls.find(fEntry);
        if (it != funcDecls.end())
        {
            // 重定义错误
            if (it->second->body && node.body)
            {
                errors.push_back("Redefinition of function '" +
                                 fEntry->getName() +
                                 "' at line " + std::to_string(node.line_num));
                ok = false;
            }
            // 覆盖/更新记录
        }
        funcDecls[fEntry] = &node;

        // 2. 检测 main() 是否存在
        if (fEntry->getName() == "main")
        {
            mainExists = true;
        }

        // 3. 备份旧的函数上下文（支持递归调用 / 不支持嵌套定义）
        Type* oldRetType   = curFuncRetType;
        bool  oldHasReturn = funcHasReturn;

        curFuncRetType = node.retType;
        funcHasReturn  = false;

        // 4. 进入函数作用域（参数 + 函数体）
        symTable.enterScope();

        // 形参加入作用域
        if (node.params)
        {
            for (auto* param : *(node.params))
            {
                if (!param) continue;
                ok &= apply(*this, *param);   // ParamDeclarator::visit 会把参数放进符号表
            }
        }

        // 函数体（Block）语义检查
        if (node.body)
        {
            ok &= apply(*this, *node.body);
        }

        // 退出函数作用域
        symTable.exitScope();

        // 5. 非 void 函数 return（但对 main 函数特殊处理）
        if (curFuncRetType != voidType && !funcHasReturn)
        {
            // 如果是 main 函数且返回类型是 int，允许省略 return
            if (!(fEntry->getName() == "main" && curFuncRetType == intType))
            {
                errors.push_back("Function '" + fEntry->getName() +
                                 "' may not return a value");
                ok = false;
            }
        }

        // 6. 恢复旧上下文
        curFuncRetType = oldRetType;
        funcHasReturn  = oldHasReturn;

        return ok;
    }


    bool ASTChecker::visit(VarDeclStmt& node)
    {
        // TODO(Lab3-1): 实现变量声明语句的语义检查
        // 空声明直接通过，否则委托给变量声明处理
        //(void)node;
        //TODO("Lab3-1: Implement VarDeclStmt semantic checking");
        if (!node.decl) return true;
        return apply(*this, *node.decl);
    }


    bool ASTChecker::visit(BlockStmt& node)
    {
        // TODO(Lab3-1): 实现块语句的语义检查
        // 进入新作用域，逐条访问语句，退出作用域
        //(void)node;
        //TODO("Lab3-1: Implement BlockStmt semantic checking");
        bool ok = true;

        // 进入新作用域
        symTable.enterScope();

        if (node.stmts)
        {
            for (auto* stmt : *(node.stmts))
            {
                if (!stmt) continue;
                ok &= apply(*this, *stmt);
            }
        }

        // 退出作用域
        symTable.exitScope();

        return ok;
    }


    bool ASTChecker::visit(ReturnStmt& node)
{
    bool ok = true;

    // 标记当前函数"出现过 return"
    funcHasReturn = true;

    // 1. 无返回值：return;
    if (!node.retExpr)
    {
        // 类型不是 void → 错误
        if (curFuncRetType != voidType)
        {
            errors.push_back(
                "Non-void function must return a value at line " +
                std::to_string(node.line_num));
            ok = false;
        }
        return ok;
    }

    // 2. 有返回值：return expr;
    ok &= apply(*this, *node.retExpr);

    Type* retType  = curFuncRetType;                      // 当前函数返回类型
    Type* exprType = node.retExpr->attr.val.value.type;   // 实际返回值类型

    auto kL = retType->getBaseType();
    auto kR = exprType->getBaseType();

    auto isNumeric = [](Type_t k) {
        return k == Type_t::INT ||
               k == Type_t::LL  ||
               k == Type_t::FLOAT ||
               k == Type_t::BOOL;
    };

    // void 函数不能有返回值
    if (retType == voidType)
    {
        errors.push_back("Void function should not return a value at line " +
                         std::to_string(node.line_num));
        ok = false;
    }
    else
    {
        // 简单类型兼容规则：同类型，或都是数值类型（允许 int→float 等）
        bool compatible = false;
        if (kL == kR)
            compatible = true;
        else if (isNumeric(kL) && isNumeric(kR))
            compatible = true;

        if (!compatible)
        {
            errors.push_back("Return type mismatch at line " +
                             std::to_string(node.line_num));
            ok = false;
        }
    }

    return ok;
}


    bool ASTChecker::visit(WhileStmt& node)
    {
        // TODO(Lab3-1): 实现while循环的语义检查
        // 检查作用域，访问条件表达式，管理循环深度，访问循环体
        //(void)node;
        //TODO("Lab3-1: Implement WhileStmt semantic checking");
        bool ok = true;

        ok &= apply(*this, *node.cond);

        Type* condType = node.cond->attr.val.value.type;
        auto  k        = condType->getBaseType();

        auto isCondType = [](Type_t k) {
            return k == Type_t::BOOL ||
                   k == Type_t::INT  ||
                   k == Type_t::LL   ||
                   k == Type_t::FLOAT;
        };

        if (!isCondType(k))
        {
            errors.push_back("While condition must be scalar(boolean/numeric) "
                             "at line " + std::to_string(node.line_num));
            ok = false;
        }

        // 进入循环：循环深度 +1
        loopDepth++;
        if (node.body) ok &= apply(*this, *node.body);
        loopDepth--;

        return ok;
    }


    bool ASTChecker::visit(IfStmt& node)
    {
        // TODO(Lab3-1): 实现if语句的语义检查
        // 检查作用域，访问条件表达式，分别访问then和else分支
        //(void)node;
        //TODO("Lab3-1: Implement IfStmt semantic checking");
        bool ok = true;

        ok &= apply(*this, *node.cond);

        Type* condType = node.cond->attr.val.value.type;
        auto  k        = condType->getBaseType();

        auto isCondType = [](Type_t k) {
            return k == Type_t::BOOL ||
                   k == Type_t::INT  ||
                   k == Type_t::LL   ||
                   k == Type_t::FLOAT;
        };

        if (!isCondType(k))
        {
            errors.push_back("If condition must be scalar(boolean/numeric) "
                             "at line " + std::to_string(node.line_num));
            ok = false;
        }

        // then 分支
        if (node.thenStmt)
            ok &= apply(*this, *node.thenStmt);

        // else 分支
        if (node.elseStmt)
            ok &= apply(*this, *node.elseStmt);

        return ok;
    }


    bool ASTChecker::visit(BreakStmt& node)
    {
        // TODO(Lab3-1): 实现break语句的语义检查
        // 检查是否在循环内使用
        //(void)node;
        //TODO("Lab3-1: Implement BreakStmt semantic checking");
        // break 必须在循环内部使用
        if (loopDepth == 0)
        {
            errors.push_back("break statement not within loop at line " +
                             std::to_string(node.line_num));
            return false;
        }
        return true;
    }


    bool ASTChecker::visit(ContinueStmt& node)
    {
        // TODO(Lab3-1): 实现continue语句的语义检查
        // 检查是否在循环内使用
        //(void)node;
        //TODO("Lab3-1: Implement ContinueStmt semantic checking");
        // continue 必须在循环内部使用
        if (loopDepth == 0)
        {
            errors.push_back("continue statement not within loop at line " +
                             std::to_string(node.line_num));
            return false;
        }
        return true;
    }

    bool ASTChecker::visit(ForStmt& node)
    {
        // TODO(Lab3-1): 实现for循环的语义检查
        // 检查作用域，访问初始化、条件、步进表达式，管理循环深度
        //(void)node;
        //TODO("Lab3-1: Implement ForStmt semantic checking");
        bool ok = true;

        // for 语句整体引入一个新作用域（包括 init / cond / step / body）
        symTable.enterScope();

        // init 声明语句或表达式语句
        if (node.init)
            ok &= apply(*this, *node.init);

        // 条件部分
        if (node.cond)
        {
            ok &= apply(*this, *node.cond);

            Type* condType = node.cond->attr.val.value.type;
            auto  k        = condType->getBaseType();

            auto isCondType = [](Type_t k) {
                return k == Type_t::BOOL ||
                       k == Type_t::INT  ||
                       k == Type_t::LL   ||
                       k == Type_t::FLOAT;
            };

            if (!isCondType(k))
            {
                errors.push_back("For condition must be scalar(boolean/numeric) "
                                 "at line " + std::to_string(node.line_num));
                ok = false;
            }
        }

        // 进入循环体
        loopDepth++;
        if (node.body)
            ok &= apply(*this, *node.body);
        loopDepth--;

        // step 表达式在每次迭代后执行
        if (node.step)
            ok &= apply(*this, *node.step);

        symTable.exitScope();

        return ok;
    }
}  // namespace FE::AST