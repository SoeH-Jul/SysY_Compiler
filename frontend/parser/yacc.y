%skeleton "lalr1.cc"
%require "3.2"
%glr-parser

%define api.namespace { FE }
%define api.parser.class { YaccParser }
%define api.token.constructor
%define api.value.type variant
//%define parse.assert
%defines

%code requires
{
    #include <memory>
    #include <string>
    #include <vector>
    #include <sstream>
    #include <frontend/ast/ast_defs.h>
    #include <frontend/ast/ast.h>
    #include <frontend/ast/stmt.h>
    #include <frontend/ast/expr.h>
    #include <frontend/ast/decl.h>
    #include <frontend/symbol/symbol_entry.h>

    namespace FE
    {
        class Parser;
        class Scanner;
    }
}

%code top
{
    #include <iostream>

    #include <frontend/parser/parser.h>
    #include <frontend/parser/location.hh>
    #include <frontend/parser/scanner.h>
    #include <frontend/parser/yacc.h>

    using namespace FE;
    using namespace FE::AST;

    static YaccParser::symbol_type yylex(Scanner& scanner, Parser &parser)
    {
        (void)parser;
        return scanner.nextToken(); 
    }
}

%lex-param { FE::Scanner& scanner }
%lex-param { FE::Parser& parser }
%parse-param { FE::Scanner& scanner }
%parse-param { FE::Parser& parser }

%locations

%define parse.error verbose
%define api.token.prefix {TOKEN_}

// ==================== 词法分析 Token 定义开始 ====================
// 带值的 Token
%token <int> INT_CONST
%token <long long> LL_CONST        // 长整型常量
%token <double> FLOAT_CONST
%token <std::string> STR_CONST ERR_TOKEN SLASH_COMMENT IDENT

// 关键字 Token
%token INT FLOAT VOID IF ELSE FOR WHILE CONTINUE BREAK RETURN CONST

// 运算符 Token
%token ASSIGN                  // =
%token PLUS                    // +
%token MINUS                   // -
%token STAR                    // *
%token SLASH                   // /
%token MOD                     // %
%token EQ                      // ==
%token NEQ                     // !=
%token LT                      // <
%token GT                      // >
%token LE                      // <=
%token GE                      // >=
%token AND                     // &&
%token OR                      // ||
%token NOT                     // !

// 分隔符 Token
%token SEMICOLON               // ;
%token COMMA                   // ,
%token LPAREN                  // (
%token RPAREN                  // )
%token LBRACKET                // [
%token RBRACKET                // ]
%token LBRACE                  // {
%token RBRACE                  // }
%token END 0                   // 
// ==================== 语法分析相关定义 ====================
%nterm <FE::AST::Operator> UNARY_OP
%nterm <FE::AST::Type*> TYPE VAR_TYPE  // VAR_TYPE：变量允许的类型（排除VOID）
%nterm <FE::AST::InitDecl*> INITIALIZER
%nterm <std::vector<FE::AST::InitDecl*>*> INITIALIZER_LIST
%nterm <FE::AST::VarDeclarator*> VAR_DECLARATOR
%nterm <std::vector<FE::AST::VarDeclarator*>*> VAR_DECLARATOR_LIST
%nterm <FE::AST::VarDeclaration*> VAR_DECLARATION
%nterm <FE::AST::VarDeclaration*> LOCAL_VAR_DECL
%nterm <FE::AST::ParamDeclarator*> PARAM_DECLARATOR
%nterm <std::vector<FE::AST::ParamDeclarator*>*> PARAM_DECLARATOR_LIST

%nterm <FE::AST::ExprNode*> LITERAL_EXPR
%nterm <FE::AST::ExprNode*> BASIC_EXPR
%nterm <FE::AST::ExprNode*> FUNC_CALL_EXPR
%nterm <FE::AST::ExprNode*> UNARY_EXPR
%nterm <FE::AST::ExprNode*> MULDIV_EXPR
%nterm <FE::AST::ExprNode*> ADDSUB_EXPR
%nterm <FE::AST::ExprNode*> RELATIONAL_EXPR
%nterm <FE::AST::ExprNode*> EQUALITY_EXPR
%nterm <FE::AST::ExprNode*> LOGICAL_AND_EXPR
%nterm <FE::AST::ExprNode*> LOGICAL_OR_EXPR
%nterm <FE::AST::ExprNode*> ASSIGN_EXPR
%nterm <FE::AST::ExprNode*> NOCOMMA_EXPR
%nterm <FE::AST::ExprNode*> EXPR
%nterm <std::vector<FE::AST::ExprNode*>*> EXPR_LIST

%nterm <FE::AST::ExprNode*> ARRAY_DIM_EXPR  // 单个数组维度表达式
%nterm <std::vector<FE::AST::ExprNode*>*> ARRAY_DIM_LIST  // 数组维度列表（多个维度）
%nterm <FE::AST::ExprNode*> LEFT_VAL_EXPR


%nterm <FE::AST::StmtNode*> EXPR_STMT
%nterm <FE::AST::StmtNode*> VAR_DECL_STMT
%nterm <FE::AST::StmtNode*> BLOCK_STMT
%nterm <FE::AST::StmtNode*> FUNC_DECL_STMT
%nterm <FE::AST::StmtNode*> RETURN_STMT
%nterm <FE::AST::StmtNode*> WHILE_STMT
%nterm <FE::AST::StmtNode*> IF_STMT
%nterm <FE::AST::StmtNode*> BREAK_STMT
%nterm <FE::AST::StmtNode*> CONTINUE_STMT
%nterm <FE::AST::StmtNode*> FOR_STMT
%nterm <FE::AST::StmtNode*> FUNC_BODY
%nterm <FE::AST::StmtNode*> STMT
%nterm <FE::AST::StmtNode*> GLOBAL_DECL
%nterm <FE::AST::StmtNode*> FUNC_DEF 
%nterm <FE::AST::StmtNode*> VAR_DEF

%nterm <std::vector<FE::AST::StmtNode*>*> STMT_LIST
%nterm <std::vector<FE::AST::StmtNode*>*> GLOBAL_DECL_LIST
%nterm <FE::AST::Root*> PROGRAM

%start PROGRAM

// 优先级定义 - 从低到高

%left COMMA
%nonassoc ASSIGN
%left OR
%left AND  
%left EQ NEQ
%left LT GT LE GE
%left PLUS MINUS
%left STAR SLASH MOD
%right NOT
%nonassoc SEMICOLON

%precedence THEN
%precedence ELSE

%%

/*
语法分析：适配 expr.h 中节点构造函数，修复参数不匹配问题
支持所有测试样例：无参数函数、数组、浮点数、嵌套表达式等
删除 errCnt 相关代码，避免链接错误
新增支持：int a[5] = {};  // 空初始化列表
*/

PROGRAM:
    GLOBAL_DECL_LIST {  
        $$ = new Root($1);
        parser.ast = $$;
    }
    ;

GLOBAL_DECL_LIST:
    GLOBAL_DECL {
        $$ = new std::vector<StmtNode*>();
        if ($1) $$->push_back($1);
    }
    | GLOBAL_DECL_LIST GLOBAL_DECL {
        $$ = $1;
        if ($2) $$->push_back($2);
    }
    ;

// 全局层面：函数声明或全局变量声明
GLOBAL_DECL:
    // ===== 函数定义 =====
    TYPE IDENT LPAREN PARAM_DECLARATOR_LIST RPAREN FUNC_BODY {
        Entry* entry = Entry::getEntry($2);
        $$ = new FuncDeclStmt($1, entry, $4, $6, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 普通变量：int a; =====
    | TYPE IDENT SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, declList, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 变量带初始化：int a = 10; =====
    | TYPE IDENT ASSIGN NOCOMMA_EXPR SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        InitDecl* init = new Initializer($4, static_cast<int>($4->line_num), static_cast<int>($4->col_num));
        VarDeclarator* varDecl = new VarDeclarator(lval, init, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, declList, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 数组变量：int a[10]; =====
    | TYPE IDENT ARRAY_DIM_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, declList, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 数组带初始化：int a[3] = {1, 2, 3}; =====
    | TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        InitDecl* init = new InitializerList($6, static_cast<int>(@5.begin.line), static_cast<int>(@5.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, init, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, declList, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 新增：数组空初始化：int a[5] = {}; =====
    | TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        auto emptyList = new std::vector<InitDecl*>();
        InitDecl* init = new InitializerList(emptyList, static_cast<int>(@5.begin.line), static_cast<int>(@5.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, init, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, declList, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 多变量声明：int a, b = 10, c[5]; =====
    | TYPE IDENT COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        VarDeclarator* firstDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        // 把第一个变量插入到列表开头
        $4->insert($4->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, $4, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 带初始化的多变量：int a = 1, b, c; =====
    | TYPE IDENT ASSIGN NOCOMMA_EXPR COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        InitDecl* init = new Initializer($4, static_cast<int>($4->line_num), static_cast<int>($4->col_num));
        VarDeclarator* firstDecl = new VarDeclarator(lval, init, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        $6->insert($6->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, $6, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 数组+多变量：int a[10], b, c; =====
    | TYPE IDENT ARRAY_DIM_LIST COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        VarDeclarator* firstDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        $5->insert($5->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, $5, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 数组带初始化 + 逗号 + 其他变量 =====
    | TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        InitDecl* init = new InitializerList($6, static_cast<int>(@5.begin.line), static_cast<int>(@5.begin.column));
        VarDeclarator* firstDecl = new VarDeclarator(lval, init, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        // 注意：此处 VAR_DECLARATOR_LIST 是第 9 项，不是第 8 项！
        $9->insert($9->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, $9, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 数组空初始化 + 逗号 + 其他变量 =====
    | TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($2);
        ExprNode* lval = new LeftValExpr(entry, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        auto emptyList = new std::vector<InitDecl*>();
        InitDecl* init = new InitializerList(emptyList, static_cast<int>(@5.begin.line), static_cast<int>(@5.begin.column));
        VarDeclarator* firstDecl = new VarDeclarator(lval, init, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
        
        // 注意：此处 VAR_DECLARATOR_LIST 是第 8 项
        $8->insert($8->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($1, $8, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== CONST 变量（重复上述模式） =====
    | CONST TYPE IDENT SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, declList, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    | CONST TYPE IDENT ASSIGN NOCOMMA_EXPR SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        InitDecl* init = new Initializer($5, static_cast<int>($5->line_num), static_cast<int>($5->col_num));
        VarDeclarator* varDecl = new VarDeclarator(lval, init, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, declList, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    | CONST TYPE IDENT ARRAY_DIM_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, $4, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, declList, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    | CONST TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, $4, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        InitDecl* init = new InitializerList($7, static_cast<int>(@6.begin.line), static_cast<int>(@6.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, init, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, declList, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 新增：const 数组空初始化 =====
    | CONST TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, $4, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        auto emptyList = new std::vector<InitDecl*>();
        InitDecl* init = new InitializerList(emptyList, static_cast<int>(@6.begin.line), static_cast<int>(@6.begin.column));
        VarDeclarator* varDecl = new VarDeclarator(lval, init, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
        declList->push_back(varDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, declList, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    | CONST TYPE IDENT COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        VarDeclarator* firstDecl = new VarDeclarator(lval, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        $5->insert($5->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, $5, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== const 变量带初始化 + 逗号分隔 =====
    | CONST TYPE IDENT ASSIGN NOCOMMA_EXPR COMMA VAR_DECLARATOR_LIST SEMICOLON {
        Entry* entry = Entry::getEntry($3);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        InitDecl* init = new Initializer($5, static_cast<int>($5->line_num), static_cast<int>($5->col_num));
        VarDeclarator* firstDecl = new VarDeclarator(lval, init, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column));
        
        $7->insert($7->begin(), firstDecl);
        
        VarDeclaration* decl = new VarDeclaration($2, $7, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclStmt(decl, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    
    // ===== 注释和空行 =====
    | SLASH_COMMENT { $$ = nullptr; }
    ;

STMT_LIST:
    STMT {
        $$ = new std::vector<StmtNode*>();
        if ($1) $$->push_back($1);
    }
    | STMT_LIST STMT {
        $$ = $1;
        if ($2) $$->push_back($2);
    }
    ;

// 局部语句（函数体内部）：不包含函数声明
STMT:
    EXPR_STMT { $$ = $1; }
    | BLOCK_STMT { $$ = $1; }
    | RETURN_STMT { $$ = $1; }
    | IF_STMT { $$ = $1; }
    | WHILE_STMT { $$ = $1; }
    | FOR_STMT { $$ = $1; }
    | BREAK_STMT { $$ = $1; }
    | CONTINUE_STMT { $$ = $1; }
    | SEMICOLON { $$ = nullptr; }
    | SLASH_COMMENT { $$ = nullptr; }

    |   LOCAL_VAR_DECL
    {
        $$ = new VarDeclStmt($1,
                             static_cast<int>(@1.begin.line),
                             static_cast<int>(@1.begin.column));
    }
    ;

CONTINUE_STMT:
    CONTINUE SEMICOLON {
        $$ = new ContinueStmt(static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

EXPR_STMT:
    EXPR SEMICOLON {
        $$ = new ExprStmt($1, static_cast<int>($1->line_num), static_cast<int>($1->col_num));
    }
    ;

// 变量声明（仅支持 int/float，排除 void）
VAR_DECLARATION:
    VAR_TYPE VAR_DECLARATOR_LIST {  // 确保变量声明的优先级
        $$ = new VarDeclaration($1, $2, false, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | CONST VAR_TYPE VAR_DECLARATOR_LIST {
        $$ = new VarDeclaration($2, $3, true, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;
/* --------------------------------------------------------------
   局部变量声明（支持 { } 初始化）
   -------------------------------------------------------------- */

/* --------------------------------------------------------------
   局部变量声明（支持 { } 初始化）
   -------------------------------------------------------------- */

LOCAL_VAR_DECL:
    VAR_TYPE VAR_DECLARATOR_LIST SEMICOLON
    {
        $$ = new VarDeclaration($1, $2, false,
                                static_cast<int>(@1.begin.line),
                                static_cast<int>(@1.begin.column));
    }
    | CONST VAR_TYPE VAR_DECLARATOR_LIST SEMICOLON
    {
        $$ = new VarDeclaration($2, $3, true,
                                static_cast<int>(@1.begin.line),
                                static_cast<int>(@1.begin.column));
    }
;

// 函数体：强制包裹为 BlockStmt
FUNC_BODY:
    LBRACE RBRACE {
        $$ = new BlockStmt(new std::vector<StmtNode*>(), static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | LBRACE STMT_LIST RBRACE {
        if (!$2) $2 = new std::vector<StmtNode*>();
        $$ = new BlockStmt($2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

FOR_STMT:
    FOR LPAREN VAR_DECLARATION SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT {
        VarDeclStmt* initStmt = new VarDeclStmt($3, static_cast<int>($3->line_num), static_cast<int>($3->col_num));
        $$ = new ForStmt(initStmt, $5, $7, $9, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | FOR LPAREN EXPR SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT {
        StmtNode* initStmt = ($3) ? new ExprStmt($3, static_cast<int>($3->line_num), static_cast<int>($3->col_num)) : nullptr;
        $$ = new ForStmt(initStmt, $5, $7, $9, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

IF_STMT:
    IF LPAREN EXPR RPAREN STMT %prec THEN {
        $$ = new IfStmt($3, $5, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | IF LPAREN EXPR RPAREN STMT ELSE STMT {
        $$ = new IfStmt($3, $5, $7, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

WHILE_STMT:
    WHILE LPAREN EXPR RPAREN STMT {
        $$ = new WhileStmt($3, $5, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

RETURN_STMT:
    RETURN SEMICOLON {
        $$ = new ReturnStmt(nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | RETURN EXPR SEMICOLON {
        $$ = new ReturnStmt($2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

BREAK_STMT:
    BREAK SEMICOLON {
        $$ = new BreakStmt(static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

BLOCK_STMT:
    LBRACE RBRACE {
        $$ = new BlockStmt(new std::vector<StmtNode*>(), static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | LBRACE STMT_LIST RBRACE {
        $$ = new BlockStmt($2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

// 参数声明：支持普通参数、数组参数（固定/不固定大小）
PARAM_DECLARATOR:
    TYPE IDENT {
        Entry* entry = Entry::getEntry($2);
        $$ = new ParamDeclarator($1, entry, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | TYPE IDENT LBRACKET RBRACKET {
        std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
        dim->emplace_back(new LiteralExpr(-1, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column)));
        Entry* entry = Entry::getEntry($2);
        $$ = new ParamDeclarator($1, entry, dim, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | TYPE IDENT LBRACKET INT_CONST RBRACKET {
        std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
        dim->emplace_back(new LiteralExpr($4, static_cast<int>(@4.begin.line), static_cast<int>(@4.begin.column)));
        Entry* entry = Entry::getEntry($2);
        $$ = new ParamDeclarator($1, entry, dim, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    // 关键修改点：支持任意多维数组参数，如 int a[][2][2][...]
    | TYPE IDENT LBRACKET RBRACKET ARRAY_DIM_LIST {
        std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
        // 第一个空维度用 -1 表示
        dim->emplace_back(new LiteralExpr(-1, static_cast<int>(@3.begin.line), static_cast<int>(@3.begin.column)));
        // 将后续的所有维度（ARRAY_DIM_LIST）添加到维度列表中
        dim->insert(dim->end(), $5->begin(), $5->end());
        Entry* entry = Entry::getEntry($2);
        $$ = new ParamDeclarator($1, entry, dim, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

// 参数列表：支持空列表（无参数函数）
PARAM_DECLARATOR_LIST:
      /* empty */ {
          $$ = new std::vector<ParamDeclarator*>();
      }
    | PARAM_DECLARATOR {
          $$ = new std::vector<ParamDeclarator*>();
          $$->push_back($1);
      }
    | PARAM_DECLARATOR_LIST COMMA PARAM_DECLARATOR {
          $$ = $1;
          $$->push_back($3);
      }
    ;


// 数组维度表达式：[表达式]
ARRAY_DIM_EXPR:
    LBRACKET NOCOMMA_EXPR RBRACKET {
        $$ = $2;
    }
    ;

// 数组维度列表：多个维度表达式（如 [10][20]）
ARRAY_DIM_LIST:
    ARRAY_DIM_EXPR {
        $$ = new std::vector<ExprNode*>();
        $$->push_back($1);
    }
    | ARRAY_DIM_LIST ARRAY_DIM_EXPR {
        $$ = $1;
        $$->push_back($2);
    }
    ;

// 变量声明符：支持普通变量、数组变量（带/不带初始化）
VAR_DECLARATOR:
    IDENT {  // 普通变量（无初始化）
        Entry* entry = Entry::getEntry($1);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclarator(lval, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | IDENT ASSIGN NOCOMMA_EXPR {  // 普通变量（带初始化）
        Entry* entry = Entry::getEntry($1);
        ExprNode* lval = new LeftValExpr(entry, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        InitDecl* init = new Initializer($3, static_cast<int>($3->line_num), static_cast<int>($3->col_num));
        $$ = new VarDeclarator(lval, init, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | IDENT ARRAY_DIM_LIST {  // 数组变量（无初始化）
        Entry* entry = Entry::getEntry($1);
        ExprNode* lval = new LeftValExpr(entry, $2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        $$ = new VarDeclarator(lval, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE {  // 数组变量（带列表初始化）
        Entry* entry = Entry::getEntry($1);
        ExprNode* lval = new LeftValExpr(entry, $2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        InitDecl* init = new InitializerList($5, static_cast<int>(@4.begin.line), static_cast<int>(@4.begin.column));
        $$ = new VarDeclarator(lval, init, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    // ===== 新增：数组空初始化 =====
    | IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE {  // int a[5] = {};
        Entry* entry = Entry::getEntry($1);
        ExprNode* lval = new LeftValExpr(entry, $2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
        auto emptyList = new std::vector<InitDecl*>();
        InitDecl* init = new InitializerList(emptyList, static_cast<int>(@4.begin.line), static_cast<int>(@4.begin.column));
        $$ = new VarDeclarator(lval, init, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

VAR_DECLARATOR_LIST:
    VAR_DECLARATOR {
        $$ = new std::vector<VarDeclarator*>();
        $$->push_back($1);
    }
    | VAR_DECLARATOR_LIST COMMA VAR_DECLARATOR {
        $$ = $1;
        $$->push_back($3);
    }
    ;

// 初始化器：支持表达式初始化、列表初始化
INITIALIZER:
    NOCOMMA_EXPR {
        $$ = new Initializer($1, static_cast<int>($1->line_num), static_cast<int>($1->col_num));
    }
    | LBRACE INITIALIZER_LIST RBRACE {
        $$ = new InitializerList($2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | LBRACE RBRACE {
        $$ = new InitializerList(new std::vector<InitDecl*>(), static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

// 初始化列表：支持尾部逗号
INITIALIZER_LIST:
    INITIALIZER {
        $$ = new std::vector<InitDecl*>();
        $$->push_back($1);
    }
    | INITIALIZER_LIST COMMA INITIALIZER {
        $$ = $1;
        $$->push_back($3);
    }
    | INITIALIZER_LIST COMMA {
        $$ = $1;
    }
    ;

// 表达式列表（函数参数用）
EXPR_LIST:
    NOCOMMA_EXPR {
        $$ = new std::vector<ExprNode*>();
        $$->push_back($1);
    }
    | EXPR_LIST COMMA NOCOMMA_EXPR {
        $$ = $1;
        $$->push_back($3);
    }
    ;

// 逗号表达式
EXPR:
    NOCOMMA_EXPR {
        $$ = $1;
    }
    | EXPR COMMA NOCOMMA_EXPR {
        if ($1->isCommaExpr()) {
            CommaExpr* ce = static_cast<CommaExpr*>($1);
            ce->exprs->push_back($3);
            $$ = ce;
        } else {
            auto vec = new std::vector<ExprNode*>();
            vec->push_back($1);
            vec->push_back($3);
            $$ = new CommaExpr(vec, static_cast<int>($1->line_num), static_cast<int>($1->col_num));
        }
    }
    ;

NOCOMMA_EXPR:
    LOGICAL_OR_EXPR { $$ = $1; }
    | ASSIGN_EXPR { $$ = $1; }
    ;

// 逻辑或表达式
LOGICAL_OR_EXPR:
    LOGICAL_AND_EXPR { $$ = $1; }
    | LOGICAL_OR_EXPR OR LOGICAL_AND_EXPR {
        $$ = new BinaryExpr(Operator::OR, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 逻辑与表达式
LOGICAL_AND_EXPR:
    EQUALITY_EXPR { $$ = $1; }
    | LOGICAL_AND_EXPR AND EQUALITY_EXPR {
        $$ = new BinaryExpr(Operator::AND, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 相等性表达式
EQUALITY_EXPR:
    RELATIONAL_EXPR { $$ = $1; }
    | EQUALITY_EXPR EQ RELATIONAL_EXPR {
        $$ = new BinaryExpr(Operator::EQ, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | EQUALITY_EXPR NEQ RELATIONAL_EXPR {
        $$ = new BinaryExpr(Operator::NEQ, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 关系表达式
RELATIONAL_EXPR:
    ADDSUB_EXPR { $$ = $1; }
    | RELATIONAL_EXPR LT ADDSUB_EXPR {
        $$ = new BinaryExpr(Operator::LT, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | RELATIONAL_EXPR GT ADDSUB_EXPR {
        $$ = new BinaryExpr(Operator::GT, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | RELATIONAL_EXPR LE ADDSUB_EXPR {
        $$ = new BinaryExpr(Operator::LE, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | RELATIONAL_EXPR GE ADDSUB_EXPR {
        $$ = new BinaryExpr(Operator::GE, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 加减表达式
ADDSUB_EXPR:
    MULDIV_EXPR { $$ = $1; }
    | ADDSUB_EXPR PLUS MULDIV_EXPR {
        $$ = new BinaryExpr(Operator::ADD, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | ADDSUB_EXPR MINUS MULDIV_EXPR {
        $$ = new BinaryExpr(Operator::SUB, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 乘除取模表达式
MULDIV_EXPR:
    UNARY_EXPR { $$ = $1; }
    | MULDIV_EXPR STAR UNARY_EXPR {
        $$ = new BinaryExpr(Operator::MUL, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | MULDIV_EXPR SLASH UNARY_EXPR {
        $$ = new BinaryExpr(Operator::DIV, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    | MULDIV_EXPR MOD UNARY_EXPR {
        $$ = new BinaryExpr(Operator::MOD, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 一元表达式
UNARY_EXPR:
    BASIC_EXPR { $$ = $1; }
    | UNARY_OP UNARY_EXPR {
        $$ = new UnaryExpr($1, $2, static_cast<int>($2->line_num), static_cast<int>($2->col_num));
    }
    ;

// 基本表达式
BASIC_EXPR:
    LITERAL_EXPR { $$ = $1; }
    | LEFT_VAL_EXPR { $$ = $1; }
    | LPAREN EXPR RPAREN { $$ = $2; }
    | FUNC_CALL_EXPR { $$ = $1; }
    ;

// 函数调用：支持无参数、有参数
FUNC_CALL_EXPR:
    IDENT LPAREN RPAREN {  // 无参数函数调用
        std::string funcName = $1;
        Entry* entry = Entry::getEntry(funcName);

        if (funcName == "starttime" || funcName == "stoptime") {
            // A. 也可以 new 一个专门的 BuiltinExpr 节点
            $$ = new CallExpr(entry, nullptr,
                              static_cast<int>(@1.begin.line),
                              static_cast<int>(@1.begin.column));
        } else {
            $$ = new CallExpr(entry, nullptr,
                              static_cast<int>(@1.begin.line),
                              static_cast<int>(@1.begin.column));
        }
    }
    | IDENT LPAREN EXPR_LIST RPAREN {  // 有参数函数调用
        Entry* entry = Entry::getEntry($1);
        $$ = new CallExpr(entry, $3,
                          static_cast<int>(@1.begin.line),
                          static_cast<int>(@1.begin.column));
    }
    ;




ASSIGN_EXPR:
    LEFT_VAL_EXPR ASSIGN NOCOMMA_EXPR {  // 赋值表达式
        $$ = new BinaryExpr(Operator::ASSIGN, $1, $3, static_cast<int>(@2.begin.line), static_cast<int>(@2.begin.column));
    }
    ;

// 左值表达式：变量、数组访问（支持多维）
LEFT_VAL_EXPR:
    IDENT {  // 普通变量（如 a）
        Entry* entry = Entry::getEntry($1);
        $$ = new LeftValExpr(entry, nullptr, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | IDENT ARRAY_DIM_LIST {  // 数组访问（如 a[10][20]）
        Entry* entry = Entry::getEntry($1);
        $$ = new LeftValExpr(entry, $2, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

// 字面量表达式：int、long long、float（匹配 expr.h 构造函数）
LITERAL_EXPR:
    INT_CONST {  // int 常量
        $$ = new LiteralExpr($1, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | LL_CONST {  // long long 常量
        $$ = new LiteralExpr($1, static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    | FLOAT_CONST {  // float 常量（double 转 float）
        $$ = new LiteralExpr(static_cast<float>($1), static_cast<int>(@1.begin.line), static_cast<int>(@1.begin.column));
    }
    ;

// 类型：支持 int、float、void（函数返回类型）
TYPE:
    INT { $$ = TypeFactory::getBasicType(Type_t::INT); }
    | FLOAT { $$ = TypeFactory::getBasicType(Type_t::FLOAT); }
    | VOID { $$ = TypeFactory::getBasicType(Type_t::VOID); }
    ;

// 变量类型：仅支持 int、float（排除 void）
VAR_TYPE:
    INT { $$ = TypeFactory::getBasicType(Type_t::INT); }
    | FLOAT { $$ = TypeFactory::getBasicType(Type_t::FLOAT); }
    ;

// 一元运算符映射
UNARY_OP:
    PLUS { $$ = Operator::ADD; }
    | MINUS { $$ = Operator::SUB; }
    | NOT { $$ = Operator::NOT; }
    ;

%%

void FE::YaccParser::error(const FE::location& location, const std::string& message)
{
    std::cerr << "语法错误: " << message << ", 位置: " << location << std::endl;
}