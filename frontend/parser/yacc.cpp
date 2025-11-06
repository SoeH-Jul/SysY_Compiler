// A Bison parser, made by GNU Bison 3.8.2.

// Skeleton implementation for Bison LALR(1) parsers in C++

// Copyright (C) 2002-2015, 2018-2021 Free Software Foundation, Inc.

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// As a special exception, you may create a larger work that contains
// part or all of the Bison parser skeleton and distribute that work
// under terms of your choice, so long as that work isn't itself a
// parser generator using the skeleton or a modified version thereof
// as a parser skeleton.  Alternatively, if you modify or redistribute
// the parser skeleton itself, you may (at your option) remove this
// special exception, which will cause the skeleton and the resulting
// Bison output files to be licensed under the GNU General Public
// License without this special exception.

// This special exception was added by the Free Software Foundation in
// version 2.2 of Bison.

// DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
// especially those whose name start with YY_ or yy_.  They are
// private implementation details that can be changed or removed.

// "%code top" blocks.
#line 33 "frontend/parser/yacc.y"

#include <iostream>

#include <frontend/parser/parser.h>
#include <frontend/parser/location.hh>
#include <frontend/parser/scanner.h>
#include <frontend/parser/yacc.h>

using namespace FE;
using namespace FE::AST;

static YaccParser::symbol_type yylex(Scanner& scanner, Parser& parser)
{
    (void)parser;
    return scanner.nextToken();
}

#line 57 "frontend/parser/yacc.cpp"

#include "yacc.h"

#ifndef YY_
#if defined YYENABLE_NLS && YYENABLE_NLS
#if ENABLE_NLS
#include <libintl.h>  // FIXME: INFRINGES ON USER NAME SPACE.
#define YY_(msgid) dgettext("bison-runtime", msgid)
#endif
#endif
#ifndef YY_
#define YY_(msgid) msgid
#endif
#endif

// Whether we are compiled with exception support.
#ifndef YY_EXCEPTIONS
#if defined __GNUC__ && !defined __EXCEPTIONS
#define YY_EXCEPTIONS 0
#else
#define YY_EXCEPTIONS 1
#endif
#endif

#define YYRHSLOC(Rhs, K) ((Rhs)[K].location)
/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#ifndef YYLLOC_DEFAULT
#define YYLLOC_DEFAULT(Current, Rhs, N)                                  \
    do                                                                   \
        if (N)                                                           \
        {                                                                \
            (Current).begin = YYRHSLOC(Rhs, 1).begin;                    \
            (Current).end   = YYRHSLOC(Rhs, N).end;                      \
        }                                                                \
        else { (Current).begin = (Current).end = YYRHSLOC(Rhs, 0).end; } \
    while (false)
#endif

// Enable debugging if requested.
#if YYDEBUG

// A pseudo ostream that takes yydebug_ into account.
#define YYCDEBUG \
    if (yydebug_) (*yycdebug_)

#define YY_SYMBOL_PRINT(Title, Symbol)     \
    do {                                   \
        if (yydebug_)                      \
        {                                  \
            *yycdebug_ << Title << ' ';    \
            yy_print_(*yycdebug_, Symbol); \
            *yycdebug_ << '\n';            \
        }                                  \
    } while (false)

#define YY_REDUCE_PRINT(Rule)                 \
    do {                                      \
        if (yydebug_) yy_reduce_print_(Rule); \
    } while (false)

#define YY_STACK_PRINT()                 \
    do {                                 \
        if (yydebug_) yy_stack_print_(); \
    } while (false)

#else  // !YYDEBUG

#define YYCDEBUG \
    if (false) std::cerr
#define YY_SYMBOL_PRINT(Title, Symbol) YY_USE(Symbol)
#define YY_REDUCE_PRINT(Rule) static_cast<void>(0)
#define YY_STACK_PRINT() static_cast<void>(0)

#endif  // !YYDEBUG

#define yyerrok (yyerrstatus_ = 0)
#define yyclearin (yyla.clear())

#define YYACCEPT goto yyacceptlab
#define YYABORT goto yyabortlab
#define YYERROR goto yyerrorlab
#define YYRECOVERING() (!!yyerrstatus_)

#line 5 "frontend/parser/yacc.y"
namespace FE
{
#line 157 "frontend/parser/yacc.cpp"

    /// Build a parser object.
    YaccParser ::YaccParser(FE::Scanner& scanner_yyarg, FE::Parser& parser_yyarg)
#if YYDEBUG
        : yydebug_(false),
          yycdebug_(&std::cerr),
#else
        :
#endif
          scanner(scanner_yyarg),
          parser(parser_yyarg)
    {}

    YaccParser ::~YaccParser() {}

    YaccParser ::syntax_error::~syntax_error() YY_NOEXCEPT YY_NOTHROW {}

    /*---------.
    | symbol.  |
    `---------*/

    // by_state.
    YaccParser ::by_state::by_state() YY_NOEXCEPT : state(empty_state) {}

    YaccParser ::by_state::by_state(const by_state& that) YY_NOEXCEPT : state(that.state) {}

    void YaccParser ::by_state::clear() YY_NOEXCEPT { state = empty_state; }

    void YaccParser ::by_state::move(by_state& that)
    {
        state = that.state;
        that.clear();
    }

    YaccParser ::by_state::by_state(state_type s) YY_NOEXCEPT : state(s) {}

    YaccParser ::symbol_kind_type YaccParser ::by_state::kind() const YY_NOEXCEPT
    {
        if (state == empty_state)
            return symbol_kind::S_YYEMPTY;
        else
            return YY_CAST(symbol_kind_type, yystos_[+state]);
    }

    YaccParser ::stack_symbol_type::stack_symbol_type() {}

    YaccParser ::stack_symbol_type::stack_symbol_type(YY_RVREF(stack_symbol_type) that)
        : super_type(YY_MOVE(that.state), YY_MOVE(that.location))
    {
        switch (that.kind())
        {
            case symbol_kind::S_ARRAY_DIM_EXPR:    // ARRAY_DIM_EXPR
            case symbol_kind::S_EXPR:              // EXPR
            case symbol_kind::S_NOCOMMA_EXPR:      // NOCOMMA_EXPR
            case symbol_kind::S_LOGICAL_OR_EXPR:   // LOGICAL_OR_EXPR
            case symbol_kind::S_LOGICAL_AND_EXPR:  // LOGICAL_AND_EXPR
            case symbol_kind::S_EQUALITY_EXPR:     // EQUALITY_EXPR
            case symbol_kind::S_RELATIONAL_EXPR:   // RELATIONAL_EXPR
            case symbol_kind::S_ADDSUB_EXPR:       // ADDSUB_EXPR
            case symbol_kind::S_MULDIV_EXPR:       // MULDIV_EXPR
            case symbol_kind::S_UNARY_EXPR:        // UNARY_EXPR
            case symbol_kind::S_BASIC_EXPR:        // BASIC_EXPR
            case symbol_kind::S_FUNC_CALL_EXPR:    // FUNC_CALL_EXPR
            case symbol_kind::S_ASSIGN_EXPR:       // ASSIGN_EXPR
            case symbol_kind::S_LEFT_VAL_EXPR:     // LEFT_VAL_EXPR
            case symbol_kind::S_LITERAL_EXPR:      // LITERAL_EXPR
                value.YY_MOVE_OR_COPY<FE::AST::ExprNode*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_INITIALIZER:  // INITIALIZER
                value.YY_MOVE_OR_COPY<FE::AST::InitDecl*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_UNARY_OP:  // UNARY_OP
                value.YY_MOVE_OR_COPY<FE::AST::Operator>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_PARAM_DECLARATOR:  // PARAM_DECLARATOR
                value.YY_MOVE_OR_COPY<FE::AST::ParamDeclarator*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_PROGRAM:  // PROGRAM
                value.YY_MOVE_OR_COPY<FE::AST::Root*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_GLOBAL_DECL:    // GLOBAL_DECL
            case symbol_kind::S_STMT:           // STMT
            case symbol_kind::S_CONTINUE_STMT:  // CONTINUE_STMT
            case symbol_kind::S_EXPR_STMT:      // EXPR_STMT
            case symbol_kind::S_FUNC_BODY:      // FUNC_BODY
            case symbol_kind::S_FOR_STMT:       // FOR_STMT
            case symbol_kind::S_IF_STMT:        // IF_STMT
            case symbol_kind::S_WHILE_STMT:     // WHILE_STMT
            case symbol_kind::S_RETURN_STMT:    // RETURN_STMT
            case symbol_kind::S_BREAK_STMT:     // BREAK_STMT
            case symbol_kind::S_BLOCK_STMT:     // BLOCK_STMT
                value.YY_MOVE_OR_COPY<FE::AST::StmtNode*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_TYPE:      // TYPE
            case symbol_kind::S_VAR_TYPE:  // VAR_TYPE
                value.YY_MOVE_OR_COPY<FE::AST::Type*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_VAR_DECLARATION:  // VAR_DECLARATION
            case symbol_kind::S_LOCAL_VAR_DECL:   // LOCAL_VAR_DECL
                value.YY_MOVE_OR_COPY<FE::AST::VarDeclaration*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_VAR_DECLARATOR:  // VAR_DECLARATOR
                value.YY_MOVE_OR_COPY<FE::AST::VarDeclarator*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_FLOAT_CONST:  // FLOAT_CONST
                value.YY_MOVE_OR_COPY<double>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_INT_CONST:  // INT_CONST
                value.YY_MOVE_OR_COPY<int>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_LL_CONST:  // LL_CONST
                value.YY_MOVE_OR_COPY<long long>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_STR_CONST:      // STR_CONST
            case symbol_kind::S_ERR_TOKEN:      // ERR_TOKEN
            case symbol_kind::S_SLASH_COMMENT:  // SLASH_COMMENT
            case symbol_kind::S_IDENT:          // IDENT
                value.YY_MOVE_OR_COPY<std::string>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_ARRAY_DIM_LIST:  // ARRAY_DIM_LIST
            case symbol_kind::S_EXPR_LIST:       // EXPR_LIST
                value.YY_MOVE_OR_COPY<std::vector<FE::AST::ExprNode*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_INITIALIZER_LIST:  // INITIALIZER_LIST
                value.YY_MOVE_OR_COPY<std::vector<FE::AST::InitDecl*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_PARAM_DECLARATOR_LIST:  // PARAM_DECLARATOR_LIST
                value.YY_MOVE_OR_COPY<std::vector<FE::AST::ParamDeclarator*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_GLOBAL_DECL_LIST:  // GLOBAL_DECL_LIST
            case symbol_kind::S_STMT_LIST:         // STMT_LIST
                value.YY_MOVE_OR_COPY<std::vector<FE::AST::StmtNode*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_VAR_DECLARATOR_LIST:  // VAR_DECLARATOR_LIST
                value.YY_MOVE_OR_COPY<std::vector<FE::AST::VarDeclarator*>*>(YY_MOVE(that.value));
                break;

            default: break;
        }

#if 201103L <= YY_CPLUSPLUS
        // that is emptied.
        that.state = empty_state;
#endif
    }

    YaccParser ::stack_symbol_type::stack_symbol_type(state_type s, YY_MOVE_REF(symbol_type) that)
        : super_type(s, YY_MOVE(that.location))
    {
        switch (that.kind())
        {
            case symbol_kind::S_ARRAY_DIM_EXPR:    // ARRAY_DIM_EXPR
            case symbol_kind::S_EXPR:              // EXPR
            case symbol_kind::S_NOCOMMA_EXPR:      // NOCOMMA_EXPR
            case symbol_kind::S_LOGICAL_OR_EXPR:   // LOGICAL_OR_EXPR
            case symbol_kind::S_LOGICAL_AND_EXPR:  // LOGICAL_AND_EXPR
            case symbol_kind::S_EQUALITY_EXPR:     // EQUALITY_EXPR
            case symbol_kind::S_RELATIONAL_EXPR:   // RELATIONAL_EXPR
            case symbol_kind::S_ADDSUB_EXPR:       // ADDSUB_EXPR
            case symbol_kind::S_MULDIV_EXPR:       // MULDIV_EXPR
            case symbol_kind::S_UNARY_EXPR:        // UNARY_EXPR
            case symbol_kind::S_BASIC_EXPR:        // BASIC_EXPR
            case symbol_kind::S_FUNC_CALL_EXPR:    // FUNC_CALL_EXPR
            case symbol_kind::S_ASSIGN_EXPR:       // ASSIGN_EXPR
            case symbol_kind::S_LEFT_VAL_EXPR:     // LEFT_VAL_EXPR
            case symbol_kind::S_LITERAL_EXPR:      // LITERAL_EXPR
                value.move<FE::AST::ExprNode*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_INITIALIZER:  // INITIALIZER
                value.move<FE::AST::InitDecl*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_UNARY_OP:  // UNARY_OP
                value.move<FE::AST::Operator>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_PARAM_DECLARATOR:  // PARAM_DECLARATOR
                value.move<FE::AST::ParamDeclarator*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_PROGRAM:  // PROGRAM
                value.move<FE::AST::Root*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_GLOBAL_DECL:    // GLOBAL_DECL
            case symbol_kind::S_STMT:           // STMT
            case symbol_kind::S_CONTINUE_STMT:  // CONTINUE_STMT
            case symbol_kind::S_EXPR_STMT:      // EXPR_STMT
            case symbol_kind::S_FUNC_BODY:      // FUNC_BODY
            case symbol_kind::S_FOR_STMT:       // FOR_STMT
            case symbol_kind::S_IF_STMT:        // IF_STMT
            case symbol_kind::S_WHILE_STMT:     // WHILE_STMT
            case symbol_kind::S_RETURN_STMT:    // RETURN_STMT
            case symbol_kind::S_BREAK_STMT:     // BREAK_STMT
            case symbol_kind::S_BLOCK_STMT:     // BLOCK_STMT
                value.move<FE::AST::StmtNode*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_TYPE:      // TYPE
            case symbol_kind::S_VAR_TYPE:  // VAR_TYPE
                value.move<FE::AST::Type*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_VAR_DECLARATION:  // VAR_DECLARATION
            case symbol_kind::S_LOCAL_VAR_DECL:   // LOCAL_VAR_DECL
                value.move<FE::AST::VarDeclaration*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_VAR_DECLARATOR:  // VAR_DECLARATOR
                value.move<FE::AST::VarDeclarator*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_FLOAT_CONST:  // FLOAT_CONST
                value.move<double>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_INT_CONST:  // INT_CONST
                value.move<int>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_LL_CONST:  // LL_CONST
                value.move<long long>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_STR_CONST:      // STR_CONST
            case symbol_kind::S_ERR_TOKEN:      // ERR_TOKEN
            case symbol_kind::S_SLASH_COMMENT:  // SLASH_COMMENT
            case symbol_kind::S_IDENT:          // IDENT
                value.move<std::string>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_ARRAY_DIM_LIST:  // ARRAY_DIM_LIST
            case symbol_kind::S_EXPR_LIST:       // EXPR_LIST
                value.move<std::vector<FE::AST::ExprNode*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_INITIALIZER_LIST:  // INITIALIZER_LIST
                value.move<std::vector<FE::AST::InitDecl*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_PARAM_DECLARATOR_LIST:  // PARAM_DECLARATOR_LIST
                value.move<std::vector<FE::AST::ParamDeclarator*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_GLOBAL_DECL_LIST:  // GLOBAL_DECL_LIST
            case symbol_kind::S_STMT_LIST:         // STMT_LIST
                value.move<std::vector<FE::AST::StmtNode*>*>(YY_MOVE(that.value));
                break;

            case symbol_kind::S_VAR_DECLARATOR_LIST:  // VAR_DECLARATOR_LIST
                value.move<std::vector<FE::AST::VarDeclarator*>*>(YY_MOVE(that.value));
                break;

            default: break;
        }

        // that is emptied.
        that.kind_ = symbol_kind::S_YYEMPTY;
    }

#if YY_CPLUSPLUS < 201103L
    YaccParser ::stack_symbol_type& YaccParser ::stack_symbol_type::operator=(const stack_symbol_type& that)
    {
        state = that.state;
        switch (that.kind())
        {
            case symbol_kind::S_ARRAY_DIM_EXPR:    // ARRAY_DIM_EXPR
            case symbol_kind::S_EXPR:              // EXPR
            case symbol_kind::S_NOCOMMA_EXPR:      // NOCOMMA_EXPR
            case symbol_kind::S_LOGICAL_OR_EXPR:   // LOGICAL_OR_EXPR
            case symbol_kind::S_LOGICAL_AND_EXPR:  // LOGICAL_AND_EXPR
            case symbol_kind::S_EQUALITY_EXPR:     // EQUALITY_EXPR
            case symbol_kind::S_RELATIONAL_EXPR:   // RELATIONAL_EXPR
            case symbol_kind::S_ADDSUB_EXPR:       // ADDSUB_EXPR
            case symbol_kind::S_MULDIV_EXPR:       // MULDIV_EXPR
            case symbol_kind::S_UNARY_EXPR:        // UNARY_EXPR
            case symbol_kind::S_BASIC_EXPR:        // BASIC_EXPR
            case symbol_kind::S_FUNC_CALL_EXPR:    // FUNC_CALL_EXPR
            case symbol_kind::S_ASSIGN_EXPR:       // ASSIGN_EXPR
            case symbol_kind::S_LEFT_VAL_EXPR:     // LEFT_VAL_EXPR
            case symbol_kind::S_LITERAL_EXPR:      // LITERAL_EXPR
                value.copy<FE::AST::ExprNode*>(that.value);
                break;

            case symbol_kind::S_INITIALIZER:  // INITIALIZER
                value.copy<FE::AST::InitDecl*>(that.value);
                break;

            case symbol_kind::S_UNARY_OP:  // UNARY_OP
                value.copy<FE::AST::Operator>(that.value);
                break;

            case symbol_kind::S_PARAM_DECLARATOR:  // PARAM_DECLARATOR
                value.copy<FE::AST::ParamDeclarator*>(that.value);
                break;

            case symbol_kind::S_PROGRAM:  // PROGRAM
                value.copy<FE::AST::Root*>(that.value);
                break;

            case symbol_kind::S_GLOBAL_DECL:    // GLOBAL_DECL
            case symbol_kind::S_STMT:           // STMT
            case symbol_kind::S_CONTINUE_STMT:  // CONTINUE_STMT
            case symbol_kind::S_EXPR_STMT:      // EXPR_STMT
            case symbol_kind::S_FUNC_BODY:      // FUNC_BODY
            case symbol_kind::S_FOR_STMT:       // FOR_STMT
            case symbol_kind::S_IF_STMT:        // IF_STMT
            case symbol_kind::S_WHILE_STMT:     // WHILE_STMT
            case symbol_kind::S_RETURN_STMT:    // RETURN_STMT
            case symbol_kind::S_BREAK_STMT:     // BREAK_STMT
            case symbol_kind::S_BLOCK_STMT:     // BLOCK_STMT
                value.copy<FE::AST::StmtNode*>(that.value);
                break;

            case symbol_kind::S_TYPE:      // TYPE
            case symbol_kind::S_VAR_TYPE:  // VAR_TYPE
                value.copy<FE::AST::Type*>(that.value);
                break;

            case symbol_kind::S_VAR_DECLARATION:  // VAR_DECLARATION
            case symbol_kind::S_LOCAL_VAR_DECL:   // LOCAL_VAR_DECL
                value.copy<FE::AST::VarDeclaration*>(that.value);
                break;

            case symbol_kind::S_VAR_DECLARATOR:  // VAR_DECLARATOR
                value.copy<FE::AST::VarDeclarator*>(that.value);
                break;

            case symbol_kind::S_FLOAT_CONST:  // FLOAT_CONST
                value.copy<double>(that.value);
                break;

            case symbol_kind::S_INT_CONST:  // INT_CONST
                value.copy<int>(that.value);
                break;

            case symbol_kind::S_LL_CONST:  // LL_CONST
                value.copy<long long>(that.value);
                break;

            case symbol_kind::S_STR_CONST:      // STR_CONST
            case symbol_kind::S_ERR_TOKEN:      // ERR_TOKEN
            case symbol_kind::S_SLASH_COMMENT:  // SLASH_COMMENT
            case symbol_kind::S_IDENT:          // IDENT
                value.copy<std::string>(that.value);
                break;

            case symbol_kind::S_ARRAY_DIM_LIST:  // ARRAY_DIM_LIST
            case symbol_kind::S_EXPR_LIST:       // EXPR_LIST
                value.copy<std::vector<FE::AST::ExprNode*>*>(that.value);
                break;

            case symbol_kind::S_INITIALIZER_LIST:  // INITIALIZER_LIST
                value.copy<std::vector<FE::AST::InitDecl*>*>(that.value);
                break;

            case symbol_kind::S_PARAM_DECLARATOR_LIST:  // PARAM_DECLARATOR_LIST
                value.copy<std::vector<FE::AST::ParamDeclarator*>*>(that.value);
                break;

            case symbol_kind::S_GLOBAL_DECL_LIST:  // GLOBAL_DECL_LIST
            case symbol_kind::S_STMT_LIST:         // STMT_LIST
                value.copy<std::vector<FE::AST::StmtNode*>*>(that.value);
                break;

            case symbol_kind::S_VAR_DECLARATOR_LIST:  // VAR_DECLARATOR_LIST
                value.copy<std::vector<FE::AST::VarDeclarator*>*>(that.value);
                break;

            default: break;
        }

        location = that.location;
        return *this;
    }

    YaccParser ::stack_symbol_type& YaccParser ::stack_symbol_type::operator=(stack_symbol_type& that)
    {
        state = that.state;
        switch (that.kind())
        {
            case symbol_kind::S_ARRAY_DIM_EXPR:    // ARRAY_DIM_EXPR
            case symbol_kind::S_EXPR:              // EXPR
            case symbol_kind::S_NOCOMMA_EXPR:      // NOCOMMA_EXPR
            case symbol_kind::S_LOGICAL_OR_EXPR:   // LOGICAL_OR_EXPR
            case symbol_kind::S_LOGICAL_AND_EXPR:  // LOGICAL_AND_EXPR
            case symbol_kind::S_EQUALITY_EXPR:     // EQUALITY_EXPR
            case symbol_kind::S_RELATIONAL_EXPR:   // RELATIONAL_EXPR
            case symbol_kind::S_ADDSUB_EXPR:       // ADDSUB_EXPR
            case symbol_kind::S_MULDIV_EXPR:       // MULDIV_EXPR
            case symbol_kind::S_UNARY_EXPR:        // UNARY_EXPR
            case symbol_kind::S_BASIC_EXPR:        // BASIC_EXPR
            case symbol_kind::S_FUNC_CALL_EXPR:    // FUNC_CALL_EXPR
            case symbol_kind::S_ASSIGN_EXPR:       // ASSIGN_EXPR
            case symbol_kind::S_LEFT_VAL_EXPR:     // LEFT_VAL_EXPR
            case symbol_kind::S_LITERAL_EXPR:      // LITERAL_EXPR
                value.move<FE::AST::ExprNode*>(that.value);
                break;

            case symbol_kind::S_INITIALIZER:  // INITIALIZER
                value.move<FE::AST::InitDecl*>(that.value);
                break;

            case symbol_kind::S_UNARY_OP:  // UNARY_OP
                value.move<FE::AST::Operator>(that.value);
                break;

            case symbol_kind::S_PARAM_DECLARATOR:  // PARAM_DECLARATOR
                value.move<FE::AST::ParamDeclarator*>(that.value);
                break;

            case symbol_kind::S_PROGRAM:  // PROGRAM
                value.move<FE::AST::Root*>(that.value);
                break;

            case symbol_kind::S_GLOBAL_DECL:    // GLOBAL_DECL
            case symbol_kind::S_STMT:           // STMT
            case symbol_kind::S_CONTINUE_STMT:  // CONTINUE_STMT
            case symbol_kind::S_EXPR_STMT:      // EXPR_STMT
            case symbol_kind::S_FUNC_BODY:      // FUNC_BODY
            case symbol_kind::S_FOR_STMT:       // FOR_STMT
            case symbol_kind::S_IF_STMT:        // IF_STMT
            case symbol_kind::S_WHILE_STMT:     // WHILE_STMT
            case symbol_kind::S_RETURN_STMT:    // RETURN_STMT
            case symbol_kind::S_BREAK_STMT:     // BREAK_STMT
            case symbol_kind::S_BLOCK_STMT:     // BLOCK_STMT
                value.move<FE::AST::StmtNode*>(that.value);
                break;

            case symbol_kind::S_TYPE:      // TYPE
            case symbol_kind::S_VAR_TYPE:  // VAR_TYPE
                value.move<FE::AST::Type*>(that.value);
                break;

            case symbol_kind::S_VAR_DECLARATION:  // VAR_DECLARATION
            case symbol_kind::S_LOCAL_VAR_DECL:   // LOCAL_VAR_DECL
                value.move<FE::AST::VarDeclaration*>(that.value);
                break;

            case symbol_kind::S_VAR_DECLARATOR:  // VAR_DECLARATOR
                value.move<FE::AST::VarDeclarator*>(that.value);
                break;

            case symbol_kind::S_FLOAT_CONST:  // FLOAT_CONST
                value.move<double>(that.value);
                break;

            case symbol_kind::S_INT_CONST:  // INT_CONST
                value.move<int>(that.value);
                break;

            case symbol_kind::S_LL_CONST:  // LL_CONST
                value.move<long long>(that.value);
                break;

            case symbol_kind::S_STR_CONST:      // STR_CONST
            case symbol_kind::S_ERR_TOKEN:      // ERR_TOKEN
            case symbol_kind::S_SLASH_COMMENT:  // SLASH_COMMENT
            case symbol_kind::S_IDENT:          // IDENT
                value.move<std::string>(that.value);
                break;

            case symbol_kind::S_ARRAY_DIM_LIST:  // ARRAY_DIM_LIST
            case symbol_kind::S_EXPR_LIST:       // EXPR_LIST
                value.move<std::vector<FE::AST::ExprNode*>*>(that.value);
                break;

            case symbol_kind::S_INITIALIZER_LIST:  // INITIALIZER_LIST
                value.move<std::vector<FE::AST::InitDecl*>*>(that.value);
                break;

            case symbol_kind::S_PARAM_DECLARATOR_LIST:  // PARAM_DECLARATOR_LIST
                value.move<std::vector<FE::AST::ParamDeclarator*>*>(that.value);
                break;

            case symbol_kind::S_GLOBAL_DECL_LIST:  // GLOBAL_DECL_LIST
            case symbol_kind::S_STMT_LIST:         // STMT_LIST
                value.move<std::vector<FE::AST::StmtNode*>*>(that.value);
                break;

            case symbol_kind::S_VAR_DECLARATOR_LIST:  // VAR_DECLARATOR_LIST
                value.move<std::vector<FE::AST::VarDeclarator*>*>(that.value);
                break;

            default: break;
        }

        location = that.location;
        // that is emptied.
        that.state = empty_state;
        return *this;
    }
#endif

    template <typename Base>
    void YaccParser ::yy_destroy_(const char* yymsg, basic_symbol<Base>& yysym) const
    {
        if (yymsg) YY_SYMBOL_PRINT(yymsg, yysym);
    }

#if YYDEBUG
    template <typename Base>
    void YaccParser ::yy_print_(std::ostream& yyo, const basic_symbol<Base>& yysym) const
    {
        std::ostream& yyoutput = yyo;
        YY_USE(yyoutput);
        if (yysym.empty())
            yyo << "empty symbol";
        else
        {
            symbol_kind_type yykind = yysym.kind();
            yyo << (yykind < YYNTOKENS ? "token" : "nterm") << ' ' << yysym.name() << " (" << yysym.location << ": ";
            YY_USE(yykind);
            yyo << ')';
        }
    }
#endif

    void YaccParser ::yypush_(const char* m, YY_MOVE_REF(stack_symbol_type) sym)
    {
        if (m) YY_SYMBOL_PRINT(m, sym);
        yystack_.push(YY_MOVE(sym));
    }

    void YaccParser ::yypush_(const char* m, state_type s, YY_MOVE_REF(symbol_type) sym)
    {
#if 201103L <= YY_CPLUSPLUS
        yypush_(m, stack_symbol_type(s, std::move(sym)));
#else
        stack_symbol_type ss(s, sym);
        yypush_(m, ss);
#endif
    }

    void YaccParser ::yypop_(int n) YY_NOEXCEPT { yystack_.pop(n); }

#if YYDEBUG
    std::ostream& YaccParser ::debug_stream() const { return *yycdebug_; }

    void YaccParser ::set_debug_stream(std::ostream& o) { yycdebug_ = &o; }

    YaccParser ::debug_level_type YaccParser ::debug_level() const { return yydebug_; }

    void YaccParser ::set_debug_level(debug_level_type l) { yydebug_ = l; }
#endif  // YYDEBUG

    YaccParser ::state_type YaccParser ::yy_lr_goto_state_(state_type yystate, int yysym)
    {
        int yyr = yypgoto_[yysym - YYNTOKENS] + yystate;
        if (0 <= yyr && yyr <= yylast_ && yycheck_[yyr] == yystate)
            return yytable_[yyr];
        else
            return yydefgoto_[yysym - YYNTOKENS];
    }

    bool YaccParser ::yy_pact_value_is_default_(int yyvalue) YY_NOEXCEPT { return yyvalue == yypact_ninf_; }

    bool YaccParser ::yy_table_value_is_error_(int yyvalue) YY_NOEXCEPT { return yyvalue == yytable_ninf_; }

    int YaccParser ::operator()() { return parse(); }

    int YaccParser ::parse()
    {
        int yyn;
        /// Length of the RHS of the rule being reduced.
        int yylen = 0;

        // Error handling.
        int yynerrs_     = 0;
        int yyerrstatus_ = 0;

        /// The lookahead symbol.
        symbol_type yyla;

        /// The locations where the error started and ended.
        stack_symbol_type yyerror_range[3];

        /// The return value of parse ().
        int yyresult;

#if YY_EXCEPTIONS
        try
#endif  // YY_EXCEPTIONS
        {
            YYCDEBUG << "Starting parse\n";

            /* Initialize the stack.  The initial state will be set in
               yynewstate, since the latter expects the semantical and the
               location values to have been already stored, initialize these
               stacks with a primary value.  */
            yystack_.clear();
            yypush_(YY_NULLPTR, 0, YY_MOVE(yyla));

        /*-----------------------------------------------.
        | yynewstate -- push a new symbol on the stack.  |
        `-----------------------------------------------*/
        yynewstate:
            YYCDEBUG << "Entering state " << int(yystack_[0].state) << '\n';
            YY_STACK_PRINT();

            // Accept?
            if (yystack_[0].state == yyfinal_) YYACCEPT;

            goto yybackup;

        /*-----------.
        | yybackup.  |
        `-----------*/
        yybackup:
            // Try to take a decision without lookahead.
            yyn = yypact_[+yystack_[0].state];
            if (yy_pact_value_is_default_(yyn)) goto yydefault;

            // Read a lookahead token.
            if (yyla.empty())
            {
                YYCDEBUG << "Reading a token\n";
#if YY_EXCEPTIONS
                try
#endif  // YY_EXCEPTIONS
                {
                    symbol_type yylookahead(yylex(scanner, parser));
                    yyla.move(yylookahead);
                }
#if YY_EXCEPTIONS
                catch (const syntax_error& yyexc)
                {
                    YYCDEBUG << "Caught exception: " << yyexc.what() << '\n';
                    error(yyexc);
                    goto yyerrlab1;
                }
#endif  // YY_EXCEPTIONS
            }
            YY_SYMBOL_PRINT("Next token is", yyla);

            if (yyla.kind() == symbol_kind::S_YYerror)
            {
                // The scanner already issued an error message, process directly
                // to error recovery.  But do not keep the error token as
                // lookahead, it is too special and may lead us to an endless
                // loop in error recovery. */
                yyla.kind_ = symbol_kind::S_YYUNDEF;
                goto yyerrlab1;
            }

            /* If the proper action on seeing token YYLA.TYPE is to reduce or
               to detect an error, take that action.  */
            yyn += yyla.kind();
            if (yyn < 0 || yylast_ < yyn || yycheck_[yyn] != yyla.kind()) { goto yydefault; }

            // Reduce or error.
            yyn = yytable_[yyn];
            if (yyn <= 0)
            {
                if (yy_table_value_is_error_(yyn)) goto yyerrlab;
                yyn = -yyn;
                goto yyreduce;
            }

            // Count tokens shifted since error; after three, turn off error status.
            if (yyerrstatus_) --yyerrstatus_;

            // Shift the lookahead token.
            yypush_("Shifting", state_type(yyn), YY_MOVE(yyla));
            goto yynewstate;

        /*-----------------------------------------------------------.
        | yydefault -- do the default action for the current state.  |
        `-----------------------------------------------------------*/
        yydefault:
            yyn = yydefact_[+yystack_[0].state];
            if (yyn == 0) goto yyerrlab;
            goto yyreduce;

        /*-----------------------------.
        | yyreduce -- do a reduction.  |
        `-----------------------------*/
        yyreduce:
            yylen = yyr2_[yyn];
            {
                stack_symbol_type yylhs;
                yylhs.state = yy_lr_goto_state_(yystack_[yylen].state, yyr1_[yyn]);
                /* Variants are always initialized to an empty instance of the
                   correct type. The default '$$ = $1' action is NOT applied
                   when using variants.  */
                switch (yyr1_[yyn])
                {
                    case symbol_kind::S_ARRAY_DIM_EXPR:    // ARRAY_DIM_EXPR
                    case symbol_kind::S_EXPR:              // EXPR
                    case symbol_kind::S_NOCOMMA_EXPR:      // NOCOMMA_EXPR
                    case symbol_kind::S_LOGICAL_OR_EXPR:   // LOGICAL_OR_EXPR
                    case symbol_kind::S_LOGICAL_AND_EXPR:  // LOGICAL_AND_EXPR
                    case symbol_kind::S_EQUALITY_EXPR:     // EQUALITY_EXPR
                    case symbol_kind::S_RELATIONAL_EXPR:   // RELATIONAL_EXPR
                    case symbol_kind::S_ADDSUB_EXPR:       // ADDSUB_EXPR
                    case symbol_kind::S_MULDIV_EXPR:       // MULDIV_EXPR
                    case symbol_kind::S_UNARY_EXPR:        // UNARY_EXPR
                    case symbol_kind::S_BASIC_EXPR:        // BASIC_EXPR
                    case symbol_kind::S_FUNC_CALL_EXPR:    // FUNC_CALL_EXPR
                    case symbol_kind::S_ASSIGN_EXPR:       // ASSIGN_EXPR
                    case symbol_kind::S_LEFT_VAL_EXPR:     // LEFT_VAL_EXPR
                    case symbol_kind::S_LITERAL_EXPR:      // LITERAL_EXPR
                        yylhs.value.emplace<FE::AST::ExprNode*>();
                        break;

                    case symbol_kind::S_INITIALIZER:  // INITIALIZER
                        yylhs.value.emplace<FE::AST::InitDecl*>();
                        break;

                    case symbol_kind::S_UNARY_OP:  // UNARY_OP
                        yylhs.value.emplace<FE::AST::Operator>();
                        break;

                    case symbol_kind::S_PARAM_DECLARATOR:  // PARAM_DECLARATOR
                        yylhs.value.emplace<FE::AST::ParamDeclarator*>();
                        break;

                    case symbol_kind::S_PROGRAM:  // PROGRAM
                        yylhs.value.emplace<FE::AST::Root*>();
                        break;

                    case symbol_kind::S_GLOBAL_DECL:    // GLOBAL_DECL
                    case symbol_kind::S_STMT:           // STMT
                    case symbol_kind::S_CONTINUE_STMT:  // CONTINUE_STMT
                    case symbol_kind::S_EXPR_STMT:      // EXPR_STMT
                    case symbol_kind::S_FUNC_BODY:      // FUNC_BODY
                    case symbol_kind::S_FOR_STMT:       // FOR_STMT
                    case symbol_kind::S_IF_STMT:        // IF_STMT
                    case symbol_kind::S_WHILE_STMT:     // WHILE_STMT
                    case symbol_kind::S_RETURN_STMT:    // RETURN_STMT
                    case symbol_kind::S_BREAK_STMT:     // BREAK_STMT
                    case symbol_kind::S_BLOCK_STMT:     // BLOCK_STMT
                        yylhs.value.emplace<FE::AST::StmtNode*>();
                        break;

                    case symbol_kind::S_TYPE:      // TYPE
                    case symbol_kind::S_VAR_TYPE:  // VAR_TYPE
                        yylhs.value.emplace<FE::AST::Type*>();
                        break;

                    case symbol_kind::S_VAR_DECLARATION:  // VAR_DECLARATION
                    case symbol_kind::S_LOCAL_VAR_DECL:   // LOCAL_VAR_DECL
                        yylhs.value.emplace<FE::AST::VarDeclaration*>();
                        break;

                    case symbol_kind::S_VAR_DECLARATOR:  // VAR_DECLARATOR
                        yylhs.value.emplace<FE::AST::VarDeclarator*>();
                        break;

                    case symbol_kind::S_FLOAT_CONST:  // FLOAT_CONST
                        yylhs.value.emplace<double>();
                        break;

                    case symbol_kind::S_INT_CONST:  // INT_CONST
                        yylhs.value.emplace<int>();
                        break;

                    case symbol_kind::S_LL_CONST:  // LL_CONST
                        yylhs.value.emplace<long long>();
                        break;

                    case symbol_kind::S_STR_CONST:      // STR_CONST
                    case symbol_kind::S_ERR_TOKEN:      // ERR_TOKEN
                    case symbol_kind::S_SLASH_COMMENT:  // SLASH_COMMENT
                    case symbol_kind::S_IDENT:          // IDENT
                        yylhs.value.emplace<std::string>();
                        break;

                    case symbol_kind::S_ARRAY_DIM_LIST:  // ARRAY_DIM_LIST
                    case symbol_kind::S_EXPR_LIST:       // EXPR_LIST
                        yylhs.value.emplace<std::vector<FE::AST::ExprNode*>*>();
                        break;

                    case symbol_kind::S_INITIALIZER_LIST:  // INITIALIZER_LIST
                        yylhs.value.emplace<std::vector<FE::AST::InitDecl*>*>();
                        break;

                    case symbol_kind::S_PARAM_DECLARATOR_LIST:  // PARAM_DECLARATOR_LIST
                        yylhs.value.emplace<std::vector<FE::AST::ParamDeclarator*>*>();
                        break;

                    case symbol_kind::S_GLOBAL_DECL_LIST:  // GLOBAL_DECL_LIST
                    case symbol_kind::S_STMT_LIST:         // STMT_LIST
                        yylhs.value.emplace<std::vector<FE::AST::StmtNode*>*>();
                        break;

                    case symbol_kind::S_VAR_DECLARATOR_LIST:  // VAR_DECLARATOR_LIST
                        yylhs.value.emplace<std::vector<FE::AST::VarDeclarator*>*>();
                        break;

                    default: break;
                }

                // Default location.
                {
                    stack_type::slice range(yystack_, yylen);
                    YYLLOC_DEFAULT(yylhs.location, range, yylen);
                    yyerror_range[1].location = yylhs.location;
                }

                // Perform the reduction.
                YY_REDUCE_PRINT(yyn);
#if YY_EXCEPTIONS
                try
#endif  // YY_EXCEPTIONS
                {
                    switch (yyn)
                    {
                        case 2:  // PROGRAM: GLOBAL_DECL_LIST
#line 182 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Root*>() =
                                new Root(yystack_[0].value.as<std::vector<FE::AST::StmtNode*>*>());
                            parser.ast = yylhs.value.as<FE::AST::Root*>();
                        }
#line 1070 "frontend/parser/yacc.cpp"
                        break;

                        case 3:  // GLOBAL_DECL_LIST: GLOBAL_DECL
#line 189 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() = new std::vector<StmtNode*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1079 "frontend/parser/yacc.cpp"
                        break;

                        case 4:  // GLOBAL_DECL_LIST: GLOBAL_DECL_LIST GLOBAL_DECL
#line 193 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1088 "frontend/parser/yacc.cpp"
                        break;

                        case 5:  // GLOBAL_DECL: TYPE IDENT LPAREN PARAM_DECLARATOR_LIST RPAREN FUNC_BODY
#line 202 "frontend/parser/yacc.y"
                        {
                            Entry* entry = Entry::getEntry(yystack_[4].value.as<std::string>());
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new FuncDeclStmt(yystack_[5].value.as<FE::AST::Type*>(),
                                    entry,
                                    yystack_[2].value.as<std::vector<FE::AST::ParamDeclarator*>*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    static_cast<int>(yystack_[5].location.begin.line),
                                    static_cast<int>(yystack_[5].location.begin.column));
                        }
#line 1097 "frontend/parser/yacc.cpp"
                        break;

                        case 6:  // GLOBAL_DECL: TYPE IDENT SEMICOLON
#line 208 "frontend/parser/yacc.y"
                        {
                            Entry*         entry   = Entry::getEntry(yystack_[1].value.as<std::string>());
                            ExprNode*      lval    = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[2].value.as<FE::AST::Type*>(),
                                declList,
                                false,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1113 "frontend/parser/yacc.cpp"
                        break;

                        case 7:  // GLOBAL_DECL: TYPE IDENT ASSIGN NOCOMMA_EXPR SEMICOLON
#line 221 "frontend/parser/yacc.y"
                        {
                            Entry*         entry   = Entry::getEntry(yystack_[3].value.as<std::string>());
                            ExprNode*      lval    = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                            InitDecl*      init    = new Initializer(yystack_[1].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->line_num),
                                static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->col_num));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[4].value.as<FE::AST::Type*>(),
                                declList,
                                false,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1130 "frontend/parser/yacc.cpp"
                        break;

                        case 8:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST SEMICOLON
#line 235 "frontend/parser/yacc.y"
                        {
                            Entry*         entry   = Entry::getEntry(yystack_[2].value.as<std::string>());
                            ExprNode*      lval    = new LeftValExpr(entry,
                                yystack_[1].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[3].value.as<FE::AST::Type*>(),
                                declList,
                                false,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 1146 "frontend/parser/yacc.cpp"
                        break;

                        case 9:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE
                                 // SEMICOLON
#line 248 "frontend/parser/yacc.y"
                        {
                            Entry*    entry = Entry::getEntry(yystack_[6].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                yystack_[5].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));
                            InitDecl* init =
                                new InitializerList(yystack_[2].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[3].location.begin.line),
                                    static_cast<int>(yystack_[3].location.begin.column));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[7].value.as<FE::AST::Type*>(),
                                declList,
                                false,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                        }
#line 1163 "frontend/parser/yacc.cpp"
                        break;

                        case 10:  // GLOBAL_DECL: TYPE IDENT COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 262 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[3].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                            VarDeclarator* firstDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));

                            // 把第一个变量插入到列表开头
                            yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->insert(
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->begin(), firstDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[4].value.as<FE::AST::Type*>(),
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                false,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1179 "frontend/parser/yacc.cpp"
                        break;

                        case 11:  // GLOBAL_DECL: TYPE IDENT ASSIGN NOCOMMA_EXPR COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 275 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[5].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            InitDecl*      init      = new Initializer(yystack_[3].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[3].value.as<FE::AST::ExprNode*>()->line_num),
                                static_cast<int>(yystack_[3].value.as<FE::AST::ExprNode*>()->col_num));
                            VarDeclarator* firstDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));

                            yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->insert(
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->begin(), firstDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[6].value.as<FE::AST::Type*>(),
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                false,
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));
                        }
#line 1195 "frontend/parser/yacc.cpp"
                        break;

                        case 12:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 288 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[4].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                yystack_[3].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                            VarDeclarator* firstDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));

                            yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->insert(
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->begin(), firstDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[5].value.as<FE::AST::Type*>(),
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                false,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                        }
#line 1210 "frontend/parser/yacc.cpp"
                        break;

                        case 13:  // GLOBAL_DECL: CONST TYPE IDENT SEMICOLON
#line 300 "frontend/parser/yacc.y"
                        {
                            Entry*         entry   = Entry::getEntry(yystack_[1].value.as<std::string>());
                            ExprNode*      lval    = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[2].value.as<FE::AST::Type*>(),
                                declList,
                                true,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 1226 "frontend/parser/yacc.cpp"
                        break;

                        case 14:  // GLOBAL_DECL: CONST TYPE IDENT ASSIGN NOCOMMA_EXPR SEMICOLON
#line 312 "frontend/parser/yacc.y"
                        {
                            Entry*         entry   = Entry::getEntry(yystack_[3].value.as<std::string>());
                            ExprNode*      lval    = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                            InitDecl*      init    = new Initializer(yystack_[1].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->line_num),
                                static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->col_num));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[4].value.as<FE::AST::Type*>(),
                                declList,
                                true,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                        }
#line 1243 "frontend/parser/yacc.cpp"
                        break;

                        case 15:  // GLOBAL_DECL: CONST TYPE IDENT ARRAY_DIM_LIST SEMICOLON
#line 325 "frontend/parser/yacc.y"
                        {
                            Entry*         entry   = Entry::getEntry(yystack_[2].value.as<std::string>());
                            ExprNode*      lval    = new LeftValExpr(entry,
                                yystack_[1].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[3].value.as<FE::AST::Type*>(),
                                declList,
                                true,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1259 "frontend/parser/yacc.cpp"
                        break;

                        case 16:  // GLOBAL_DECL: CONST TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE
                                  // SEMICOLON
#line 337 "frontend/parser/yacc.y"
                        {
                            Entry*    entry = Entry::getEntry(yystack_[6].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                yystack_[5].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));
                            InitDecl* init =
                                new InitializerList(yystack_[2].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[3].location.begin.line),
                                    static_cast<int>(yystack_[3].location.begin.column));
                            VarDeclarator* varDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[7].value.as<FE::AST::Type*>(),
                                declList,
                                true,
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                        }
#line 1276 "frontend/parser/yacc.cpp"
                        break;

                        case 17:  // GLOBAL_DECL: CONST TYPE IDENT COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 350 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[3].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                            VarDeclarator* firstDecl = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));

                            yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->insert(
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->begin(), firstDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[4].value.as<FE::AST::Type*>(),
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                true,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                        }
#line 1291 "frontend/parser/yacc.cpp"
                        break;

                        case 18:  // GLOBAL_DECL: SLASH_COMMENT
#line 362 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = nullptr;
                        }
#line 1297 "frontend/parser/yacc.cpp"
                        break;

                        case 19:  // STMT_LIST: STMT
#line 366 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() = new std::vector<StmtNode*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1306 "frontend/parser/yacc.cpp"
                        break;

                        case 20:  // STMT_LIST: STMT_LIST STMT
#line 370 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1315 "frontend/parser/yacc.cpp"
                        break;

                        case 21:  // STMT: EXPR_STMT
#line 378 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1321 "frontend/parser/yacc.cpp"
                        break;

                        case 22:  // STMT: BLOCK_STMT
#line 379 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1327 "frontend/parser/yacc.cpp"
                        break;

                        case 23:  // STMT: RETURN_STMT
#line 380 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1333 "frontend/parser/yacc.cpp"
                        break;

                        case 24:  // STMT: IF_STMT
#line 381 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1339 "frontend/parser/yacc.cpp"
                        break;

                        case 25:  // STMT: WHILE_STMT
#line 382 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1345 "frontend/parser/yacc.cpp"
                        break;

                        case 26:  // STMT: FOR_STMT
#line 383 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1351 "frontend/parser/yacc.cpp"
                        break;

                        case 27:  // STMT: BREAK_STMT
#line 384 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1357 "frontend/parser/yacc.cpp"
                        break;

                        case 28:  // STMT: CONTINUE_STMT
#line 385 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1363 "frontend/parser/yacc.cpp"
                        break;

                        case 29:  // STMT: SEMICOLON
#line 386 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = nullptr;
                        }
#line 1369 "frontend/parser/yacc.cpp"
                        break;

                        case 30:  // STMT: SLASH_COMMENT
#line 387 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = nullptr;
                        }
#line 1375 "frontend/parser/yacc.cpp"
                        break;

                        case 31:  // STMT: LOCAL_VAR_DECL
#line 390 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new VarDeclStmt(yystack_[0].value.as<FE::AST::VarDeclaration*>(),
                                    static_cast<int>(yystack_[0].location.begin.line),
                                    static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 1385 "frontend/parser/yacc.cpp"
                        break;

                        case 32:  // CONTINUE_STMT: CONTINUE SEMICOLON
#line 398 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new ContinueStmt(static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1393 "frontend/parser/yacc.cpp"
                        break;

                        case 33:  // EXPR_STMT: EXPR SEMICOLON
#line 404 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new ExprStmt(yystack_[1].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->col_num));
                        }
#line 1401 "frontend/parser/yacc.cpp"
                        break;

                        case 34:  // VAR_DECLARATION: VAR_TYPE VAR_DECLARATOR_LIST
#line 411 "frontend/parser/yacc.y"
                        {  // 确保变量声明的优先级
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[1].value.as<FE::AST::Type*>(),
                                    yystack_[0].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    false,
                                    static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1409 "frontend/parser/yacc.cpp"
                        break;

                        case 35:  // VAR_DECLARATION: CONST VAR_TYPE VAR_DECLARATOR_LIST
#line 414 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[1].value.as<FE::AST::Type*>(),
                                    yystack_[0].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    true,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1417 "frontend/parser/yacc.cpp"
                        break;

                        case 36:  // LOCAL_VAR_DECL: VAR_TYPE VAR_DECLARATOR_LIST SEMICOLON
#line 424 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[2].value.as<FE::AST::Type*>(),
                                    yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    false,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1427 "frontend/parser/yacc.cpp"
                        break;

                        case 37:  // LOCAL_VAR_DECL: CONST VAR_TYPE VAR_DECLARATOR_LIST SEMICOLON
#line 430 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[2].value.as<FE::AST::Type*>(),
                                    yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    true,
                                    static_cast<int>(yystack_[3].location.begin.line),
                                    static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 1437 "frontend/parser/yacc.cpp"
                        break;

                        case 38:  // FUNC_BODY: LBRACE RBRACE
#line 438 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = new BlockStmt(new std::vector<StmtNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1445 "frontend/parser/yacc.cpp"
                        break;

                        case 39:  // FUNC_BODY: LBRACE STMT_LIST RBRACE
#line 441 "frontend/parser/yacc.y"
                        {
                            if (!yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>())
                                yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>() = new std::vector<StmtNode*>();
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new BlockStmt(yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1454 "frontend/parser/yacc.cpp"
                        break;

                        case 40:  // FOR_STMT: FOR LPAREN VAR_DECLARATION SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 448 "frontend/parser/yacc.y"
                        {
                            VarDeclStmt* initStmt = new VarDeclStmt(yystack_[6].value.as<FE::AST::VarDeclaration*>(),
                                static_cast<int>(yystack_[6].value.as<FE::AST::VarDeclaration*>()->line_num),
                                static_cast<int>(yystack_[6].value.as<FE::AST::VarDeclaration*>()->col_num));
                            yylhs.value.as<FE::AST::StmtNode*>() = new ForStmt(initStmt,
                                yystack_[4].value.as<FE::AST::ExprNode*>(),
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::StmtNode*>(),
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                        }
#line 1463 "frontend/parser/yacc.cpp"
                        break;

                        case 41:  // FOR_STMT: FOR LPAREN EXPR SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 452 "frontend/parser/yacc.y"
                        {
                            StmtNode* initStmt =
                                (yystack_[6].value.as<FE::AST::ExprNode*>())
                                    ? new ExprStmt(yystack_[6].value.as<FE::AST::ExprNode*>(),
                                          static_cast<int>(yystack_[6].value.as<FE::AST::ExprNode*>()->line_num),
                                          static_cast<int>(yystack_[6].value.as<FE::AST::ExprNode*>()->col_num))
                                    : nullptr;
                            yylhs.value.as<FE::AST::StmtNode*>() = new ForStmt(initStmt,
                                yystack_[4].value.as<FE::AST::ExprNode*>(),
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::StmtNode*>(),
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                        }
#line 1472 "frontend/parser/yacc.cpp"
                        break;

                        case 42:  // IF_STMT: IF LPAREN EXPR RPAREN STMT
#line 459 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new IfStmt(yystack_[2].value.as<FE::AST::ExprNode*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    nullptr,
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1480 "frontend/parser/yacc.cpp"
                        break;

                        case 43:  // IF_STMT: IF LPAREN EXPR RPAREN STMT ELSE STMT
#line 462 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new IfStmt(yystack_[4].value.as<FE::AST::ExprNode*>(),
                                    yystack_[2].value.as<FE::AST::StmtNode*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    static_cast<int>(yystack_[6].location.begin.line),
                                    static_cast<int>(yystack_[6].location.begin.column));
                        }
#line 1488 "frontend/parser/yacc.cpp"
                        break;

                        case 44:  // WHILE_STMT: WHILE LPAREN EXPR RPAREN STMT
#line 468 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new WhileStmt(yystack_[2].value.as<FE::AST::ExprNode*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1496 "frontend/parser/yacc.cpp"
                        break;

                        case 45:  // RETURN_STMT: RETURN SEMICOLON
#line 474 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = new ReturnStmt(nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1504 "frontend/parser/yacc.cpp"
                        break;

                        case 46:  // RETURN_STMT: RETURN EXPR SEMICOLON
#line 477 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new ReturnStmt(yystack_[1].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1512 "frontend/parser/yacc.cpp"
                        break;

                        case 47:  // BREAK_STMT: BREAK SEMICOLON
#line 483 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new BreakStmt(static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1520 "frontend/parser/yacc.cpp"
                        break;

                        case 48:  // BLOCK_STMT: LBRACE RBRACE
#line 489 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = new BlockStmt(new std::vector<StmtNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1528 "frontend/parser/yacc.cpp"
                        break;

                        case 49:  // BLOCK_STMT: LBRACE STMT_LIST RBRACE
#line 492 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new BlockStmt(yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1536 "frontend/parser/yacc.cpp"
                        break;

                        case 50:  // PARAM_DECLARATOR: TYPE IDENT
#line 499 "frontend/parser/yacc.y"
                        {
                            Entry* entry = Entry::getEntry(yystack_[0].value.as<std::string>());
                            yylhs.value.as<FE::AST::ParamDeclarator*>() =
                                new ParamDeclarator(yystack_[1].value.as<FE::AST::Type*>(),
                                    entry,
                                    nullptr,
                                    static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1545 "frontend/parser/yacc.cpp"
                        break;

                        case 51:  // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET
#line 503 "frontend/parser/yacc.y"
                        {
                            std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
                            dim->emplace_back(new LiteralExpr(-1,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column)));
                            Entry* entry = Entry::getEntry(yystack_[2].value.as<std::string>());
                            yylhs.value.as<FE::AST::ParamDeclarator*>() =
                                new ParamDeclarator(yystack_[3].value.as<FE::AST::Type*>(),
                                    entry,
                                    dim,
                                    static_cast<int>(yystack_[3].location.begin.line),
                                    static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 1556 "frontend/parser/yacc.cpp"
                        break;

                        case 52:  // PARAM_DECLARATOR: TYPE IDENT LBRACKET INT_CONST RBRACKET
#line 509 "frontend/parser/yacc.y"
                        {
                            std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
                            dim->emplace_back(new LiteralExpr(yystack_[1].value.as<int>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column)));
                            Entry* entry = Entry::getEntry(yystack_[3].value.as<std::string>());
                            yylhs.value.as<FE::AST::ParamDeclarator*>() =
                                new ParamDeclarator(yystack_[4].value.as<FE::AST::Type*>(),
                                    entry,
                                    dim,
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1567 "frontend/parser/yacc.cpp"
                        break;

                        case 53:  // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET ARRAY_DIM_EXPR
#line 515 "frontend/parser/yacc.y"
                        {  // 多维数组参数（如 int a[][10]）
                            std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
                            dim->emplace_back(new LiteralExpr(-1,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column)));
                            dim->emplace_back(yystack_[0].value.as<FE::AST::ExprNode*>());
                            Entry* entry = Entry::getEntry(yystack_[3].value.as<std::string>());
                            yylhs.value.as<FE::AST::ParamDeclarator*>() =
                                new ParamDeclarator(yystack_[4].value.as<FE::AST::Type*>(),
                                    entry,
                                    dim,
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1579 "frontend/parser/yacc.cpp"
                        break;

                        case 54:  // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR
#line 526 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>() =
                                new std::vector<ParamDeclarator*>();
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ParamDeclarator*>());
                        }
#line 1588 "frontend/parser/yacc.cpp"
                        break;

                        case 55:  // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR_LIST COMMA PARAM_DECLARATOR
#line 530 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::ParamDeclarator*>*>();
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ParamDeclarator*>());
                        }
#line 1597 "frontend/parser/yacc.cpp"
                        break;

                        case 56:  // PARAM_DECLARATOR_LIST: %empty
#line 534 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>() =
                                new std::vector<ParamDeclarator*>();
                        }
#line 1605 "frontend/parser/yacc.cpp"
                        break;

                        case 57:  // ARRAY_DIM_EXPR: LBRACKET NOCOMMA_EXPR RBRACKET
#line 541 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[1].value.as<FE::AST::ExprNode*>();
                        }
#line 1613 "frontend/parser/yacc.cpp"
                        break;

                        case 58:  // ARRAY_DIM_LIST: ARRAY_DIM_EXPR
#line 548 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() = new std::vector<ExprNode*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1622 "frontend/parser/yacc.cpp"
                        break;

                        case 59:  // ARRAY_DIM_LIST: ARRAY_DIM_LIST ARRAY_DIM_EXPR
#line 552 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::ExprNode*>*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1631 "frontend/parser/yacc.cpp"
                        break;

                        case 60:  // VAR_DECLARATOR: IDENT
#line 560 "frontend/parser/yacc.y"
                        {  // 普通变量（无初始化）
                            Entry*    entry = Entry::getEntry(yystack_[0].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                            yylhs.value.as<FE::AST::VarDeclarator*>() = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 1641 "frontend/parser/yacc.cpp"
                        break;

                        case 61:  // VAR_DECLARATOR: IDENT ASSIGN NOCOMMA_EXPR
#line 565 "frontend/parser/yacc.y"
                        {  // 普通变量（带初始化）
                            Entry*    entry = Entry::getEntry(yystack_[2].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                            InitDecl* init  = new Initializer(yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->line_num),
                                static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->col_num));
                            yylhs.value.as<FE::AST::VarDeclarator*>() = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1652 "frontend/parser/yacc.cpp"
                        break;

                        case 62:  // VAR_DECLARATOR: IDENT ARRAY_DIM_LIST
#line 571 "frontend/parser/yacc.y"
                        {  // 数组变量（无初始化）
                            Entry*    entry = Entry::getEntry(yystack_[1].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                yystack_[0].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                            yylhs.value.as<FE::AST::VarDeclarator*>() = new VarDeclarator(lval,
                                nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1662 "frontend/parser/yacc.cpp"
                        break;

                        case 63:  // VAR_DECLARATOR: IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE
#line 576 "frontend/parser/yacc.y"
                        {  // 数组变量（带列表初始化）
                            Entry*    entry = Entry::getEntry(yystack_[5].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                yystack_[4].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            // 关键修改：将 INITIALIZER_LIST ($5) 包装成 InitializerList
                            InitDecl* init =
                                new InitializerList(yystack_[1].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                            yylhs.value.as<FE::AST::VarDeclarator*>() = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                        }
#line 1674 "frontend/parser/yacc.cpp"
                        break;

                        case 64:  // VAR_DECLARATOR_LIST: VAR_DECLARATOR
#line 586 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>() = new std::vector<VarDeclarator*>();
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::VarDeclarator*>());
                        }
#line 1683 "frontend/parser/yacc.cpp"
                        break;

                        case 65:  // VAR_DECLARATOR_LIST: VAR_DECLARATOR_LIST COMMA VAR_DECLARATOR
#line 590 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::VarDeclarator*>*>();
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::VarDeclarator*>());
                        }
#line 1692 "frontend/parser/yacc.cpp"
                        break;

                        case 66:  // INITIALIZER: NOCOMMA_EXPR
#line 598 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::InitDecl*>() =
                                new Initializer(yystack_[0].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->col_num));
                        }
#line 1700 "frontend/parser/yacc.cpp"
                        break;

                        case 67:  // INITIALIZER: LBRACE INITIALIZER_LIST RBRACE
#line 601 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::InitDecl*>() =
                                new InitializerList(yystack_[1].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1708 "frontend/parser/yacc.cpp"
                        break;

                        case 68:  // INITIALIZER: LBRACE RBRACE
#line 604 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::InitDecl*>() = new InitializerList(new std::vector<InitDecl*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1716 "frontend/parser/yacc.cpp"
                        break;

                        case 69:  // INITIALIZER_LIST: INITIALIZER
#line 611 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>() = new std::vector<InitDecl*>();
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::InitDecl*>());
                        }
#line 1725 "frontend/parser/yacc.cpp"
                        break;

                        case 70:  // INITIALIZER_LIST: INITIALIZER_LIST COMMA INITIALIZER
#line 615 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::InitDecl*>*>();
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::InitDecl*>());
                        }
#line 1734 "frontend/parser/yacc.cpp"
                        break;

                        case 71:  // INITIALIZER_LIST: INITIALIZER_LIST COMMA
#line 619 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::InitDecl*>*>();
                        }
#line 1742 "frontend/parser/yacc.cpp"
                        break;

                        case 72:  // EXPR_LIST: NOCOMMA_EXPR
#line 626 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() = new std::vector<ExprNode*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1751 "frontend/parser/yacc.cpp"
                        break;

                        case 73:  // EXPR_LIST: EXPR_LIST COMMA NOCOMMA_EXPR
#line 630 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::ExprNode*>*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1760 "frontend/parser/yacc.cpp"
                        break;

                        case 74:  // EXPR: NOCOMMA_EXPR
#line 638 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1768 "frontend/parser/yacc.cpp"
                        break;

                        case 75:  // EXPR: EXPR COMMA NOCOMMA_EXPR
#line 641 "frontend/parser/yacc.y"
                        {
                            if (yystack_[2].value.as<FE::AST::ExprNode*>()->isCommaExpr())
                            {
                                CommaExpr* ce = static_cast<CommaExpr*>(yystack_[2].value.as<FE::AST::ExprNode*>());
                                ce->exprs->push_back(yystack_[0].value.as<FE::AST::ExprNode*>());
                                yylhs.value.as<FE::AST::ExprNode*>() = ce;
                            }
                            else
                            {
                                auto vec = new std::vector<ExprNode*>();
                                vec->push_back(yystack_[2].value.as<FE::AST::ExprNode*>());
                                vec->push_back(yystack_[0].value.as<FE::AST::ExprNode*>());
                                yylhs.value.as<FE::AST::ExprNode*>() = new CommaExpr(vec,
                                    static_cast<int>(yystack_[2].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[2].value.as<FE::AST::ExprNode*>()->col_num));
                            }
                        }
#line 1785 "frontend/parser/yacc.cpp"
                        break;

                        case 76:  // NOCOMMA_EXPR: LOGICAL_OR_EXPR
#line 656 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1791 "frontend/parser/yacc.cpp"
                        break;

                        case 77:  // NOCOMMA_EXPR: ASSIGN_EXPR
#line 657 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1797 "frontend/parser/yacc.cpp"
                        break;

                        case 78:  // LOGICAL_OR_EXPR: LOGICAL_AND_EXPR
#line 662 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1803 "frontend/parser/yacc.cpp"
                        break;

                        case 79:  // LOGICAL_OR_EXPR: LOGICAL_OR_EXPR OR LOGICAL_AND_EXPR
#line 663 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::OR,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1811 "frontend/parser/yacc.cpp"
                        break;

                        case 80:  // LOGICAL_AND_EXPR: EQUALITY_EXPR
#line 670 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1817 "frontend/parser/yacc.cpp"
                        break;

                        case 81:  // LOGICAL_AND_EXPR: LOGICAL_AND_EXPR AND EQUALITY_EXPR
#line 671 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::AND,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1825 "frontend/parser/yacc.cpp"
                        break;

                        case 82:  // EQUALITY_EXPR: RELATIONAL_EXPR
#line 678 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1831 "frontend/parser/yacc.cpp"
                        break;

                        case 83:  // EQUALITY_EXPR: EQUALITY_EXPR EQ RELATIONAL_EXPR
#line 679 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::EQ,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1839 "frontend/parser/yacc.cpp"
                        break;

                        case 84:  // EQUALITY_EXPR: EQUALITY_EXPR NEQ RELATIONAL_EXPR
#line 682 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::NEQ,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1847 "frontend/parser/yacc.cpp"
                        break;

                        case 85:  // RELATIONAL_EXPR: ADDSUB_EXPR
#line 689 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1853 "frontend/parser/yacc.cpp"
                        break;

                        case 86:  // RELATIONAL_EXPR: RELATIONAL_EXPR LT ADDSUB_EXPR
#line 690 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::LT,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1861 "frontend/parser/yacc.cpp"
                        break;

                        case 87:  // RELATIONAL_EXPR: RELATIONAL_EXPR GT ADDSUB_EXPR
#line 693 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::GT,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1869 "frontend/parser/yacc.cpp"
                        break;

                        case 88:  // RELATIONAL_EXPR: RELATIONAL_EXPR LE ADDSUB_EXPR
#line 696 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::LE,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1877 "frontend/parser/yacc.cpp"
                        break;

                        case 89:  // RELATIONAL_EXPR: RELATIONAL_EXPR GE ADDSUB_EXPR
#line 699 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::GE,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1885 "frontend/parser/yacc.cpp"
                        break;

                        case 90:  // ADDSUB_EXPR: MULDIV_EXPR
#line 706 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1891 "frontend/parser/yacc.cpp"
                        break;

                        case 91:  // ADDSUB_EXPR: ADDSUB_EXPR PLUS MULDIV_EXPR
#line 707 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::ADD,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1899 "frontend/parser/yacc.cpp"
                        break;

                        case 92:  // ADDSUB_EXPR: ADDSUB_EXPR MINUS MULDIV_EXPR
#line 710 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::SUB,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1907 "frontend/parser/yacc.cpp"
                        break;

                        case 93:  // MULDIV_EXPR: UNARY_EXPR
#line 717 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1913 "frontend/parser/yacc.cpp"
                        break;

                        case 94:  // MULDIV_EXPR: MULDIV_EXPR STAR UNARY_EXPR
#line 718 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::MUL,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1921 "frontend/parser/yacc.cpp"
                        break;

                        case 95:  // MULDIV_EXPR: MULDIV_EXPR SLASH UNARY_EXPR
#line 721 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::DIV,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1929 "frontend/parser/yacc.cpp"
                        break;

                        case 96:  // MULDIV_EXPR: MULDIV_EXPR MOD UNARY_EXPR
#line 724 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::MOD,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1937 "frontend/parser/yacc.cpp"
                        break;

                        case 97:  // UNARY_EXPR: BASIC_EXPR
#line 731 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1943 "frontend/parser/yacc.cpp"
                        break;

                        case 98:  // UNARY_EXPR: UNARY_OP UNARY_EXPR
#line 732 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() =
                                new UnaryExpr(yystack_[1].value.as<FE::AST::Operator>(),
                                    yystack_[0].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->col_num));
                        }
#line 1951 "frontend/parser/yacc.cpp"
                        break;

                        case 99:  // BASIC_EXPR: LITERAL_EXPR
#line 739 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1957 "frontend/parser/yacc.cpp"
                        break;

                        case 100:  // BASIC_EXPR: LEFT_VAL_EXPR
#line 740 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1963 "frontend/parser/yacc.cpp"
                        break;

                        case 101:  // BASIC_EXPR: LPAREN EXPR RPAREN
#line 741 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[1].value.as<FE::AST::ExprNode*>();
                        }
#line 1969 "frontend/parser/yacc.cpp"
                        break;

                        case 102:  // BASIC_EXPR: FUNC_CALL_EXPR
#line 742 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1975 "frontend/parser/yacc.cpp"
                        break;

                        case 103:  // FUNC_CALL_EXPR: IDENT LPAREN RPAREN
#line 747 "frontend/parser/yacc.y"
                        {  // 无参数函数调用
                            std::string funcName = yystack_[2].value.as<std::string>();
                            if (funcName != "starttime" && funcName != "stoptime")
                            {
                                Entry* entry                         = Entry::getEntry(funcName);
                                yylhs.value.as<FE::AST::ExprNode*>() = new CallExpr(entry,
                                    nullptr,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                            }
                        }
#line 1988 "frontend/parser/yacc.cpp"
                        break;

                        case 104:  // FUNC_CALL_EXPR: IDENT LPAREN EXPR_LIST RPAREN
#line 755 "frontend/parser/yacc.y"
                        {  // 有参数函数调用
                            Entry* entry                         = Entry::getEntry(yystack_[3].value.as<std::string>());
                            yylhs.value.as<FE::AST::ExprNode*>() = new CallExpr(entry,
                                yystack_[1].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 1997 "frontend/parser/yacc.cpp"
                        break;

                        case 105:  // ASSIGN_EXPR: LEFT_VAL_EXPR ASSIGN NOCOMMA_EXPR
#line 762 "frontend/parser/yacc.y"
                        {  // 赋值表达式
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::ASSIGN,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2005 "frontend/parser/yacc.cpp"
                        break;

                        case 106:  // LEFT_VAL_EXPR: IDENT
#line 769 "frontend/parser/yacc.y"
                        {  // 普通变量（如 a）
                            Entry* entry                         = Entry::getEntry(yystack_[0].value.as<std::string>());
                            yylhs.value.as<FE::AST::ExprNode*>() = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2014 "frontend/parser/yacc.cpp"
                        break;

                        case 107:  // LEFT_VAL_EXPR: IDENT ARRAY_DIM_LIST
#line 773 "frontend/parser/yacc.y"
                        {  // 数组访问（如 a[10][20]）
                            Entry* entry                         = Entry::getEntry(yystack_[1].value.as<std::string>());
                            yylhs.value.as<FE::AST::ExprNode*>() = new LeftValExpr(entry,
                                yystack_[0].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2023 "frontend/parser/yacc.cpp"
                        break;

                        case 108:  // LITERAL_EXPR: INT_CONST
#line 781 "frontend/parser/yacc.y"
                        {  // int 常量
                            yylhs.value.as<FE::AST::ExprNode*>() = new LiteralExpr(yystack_[0].value.as<int>(),
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2031 "frontend/parser/yacc.cpp"
                        break;

                        case 109:  // LITERAL_EXPR: LL_CONST
#line 784 "frontend/parser/yacc.y"
                        {  // long long 常量
                            yylhs.value.as<FE::AST::ExprNode*>() = new LiteralExpr(yystack_[0].value.as<long long>(),
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2039 "frontend/parser/yacc.cpp"
                        break;

                        case 110:  // LITERAL_EXPR: FLOAT_CONST
#line 787 "frontend/parser/yacc.y"
                        {  // float 常量（double 转 float）
                            yylhs.value.as<FE::AST::ExprNode*>() =
                                new LiteralExpr(static_cast<float>(yystack_[0].value.as<double>()),
                                    static_cast<int>(yystack_[0].location.begin.line),
                                    static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2047 "frontend/parser/yacc.cpp"
                        break;

                        case 111:  // TYPE: INT
#line 794 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::INT);
                        }
#line 2053 "frontend/parser/yacc.cpp"
                        break;

                        case 112:  // TYPE: FLOAT
#line 795 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::FLOAT);
                        }
#line 2059 "frontend/parser/yacc.cpp"
                        break;

                        case 113:  // TYPE: VOID
#line 796 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::VOID);
                        }
#line 2065 "frontend/parser/yacc.cpp"
                        break;

                        case 114:  // VAR_TYPE: INT
#line 801 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::INT);
                        }
#line 2071 "frontend/parser/yacc.cpp"
                        break;

                        case 115:  // VAR_TYPE: FLOAT
#line 802 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::FLOAT);
                        }
#line 2077 "frontend/parser/yacc.cpp"
                        break;

                        case 116:  // UNARY_OP: PLUS
#line 807 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Operator>() = Operator::ADD;
                        }
#line 2083 "frontend/parser/yacc.cpp"
                        break;

                        case 117:  // UNARY_OP: MINUS
#line 808 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Operator>() = Operator::SUB;
                        }
#line 2089 "frontend/parser/yacc.cpp"
                        break;

                        case 118:  // UNARY_OP: NOT
#line 809 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Operator>() = Operator::NOT;
                        }
#line 2095 "frontend/parser/yacc.cpp"
                        break;

#line 2099 "frontend/parser/yacc.cpp"

                        default: break;
                    }
                }
#if YY_EXCEPTIONS
                catch (const syntax_error& yyexc)
                {
                    YYCDEBUG << "Caught exception: " << yyexc.what() << '\n';
                    error(yyexc);
                    YYERROR;
                }
#endif  // YY_EXCEPTIONS
                YY_SYMBOL_PRINT("-> $$ =", yylhs);
                yypop_(yylen);
                yylen = 0;

                // Shift the result of the reduction.
                yypush_(YY_NULLPTR, YY_MOVE(yylhs));
            }
            goto yynewstate;

        /*--------------------------------------.
        | yyerrlab -- here on detecting error.  |
        `--------------------------------------*/
        yyerrlab:
            // If not already recovering from an error, report this error.
            if (!yyerrstatus_)
            {
                ++yynerrs_;
                context     yyctx(*this, yyla);
                std::string msg = yysyntax_error_(yyctx);
                error(yyla.location, YY_MOVE(msg));
            }

            yyerror_range[1].location = yyla.location;
            if (yyerrstatus_ == 3)
            {
                /* If just tried and failed to reuse lookahead token after an
                   error, discard it.  */

                // Return failure if at end of input.
                if (yyla.kind() == symbol_kind::S_YYEOF)
                    YYABORT;
                else if (!yyla.empty())
                {
                    yy_destroy_("Error: discarding", yyla);
                    yyla.clear();
                }
            }

            // Else will try to reuse lookahead token after shifting the error token.
            goto yyerrlab1;

        /*---------------------------------------------------.
        | yyerrorlab -- error raised explicitly by YYERROR.  |
        `---------------------------------------------------*/
        yyerrorlab:
            /* Pacify compilers when the user code never invokes YYERROR and
               the label yyerrorlab therefore never appears in user code.  */
            if (false) YYERROR;

            /* Do not reclaim the symbols of the rule whose action triggered
               this YYERROR.  */
            yypop_(yylen);
            yylen = 0;
            YY_STACK_PRINT();
            goto yyerrlab1;

        /*-------------------------------------------------------------.
        | yyerrlab1 -- common code for both syntax error and YYERROR.  |
        `-------------------------------------------------------------*/
        yyerrlab1:
            yyerrstatus_ = 3;  // Each real token shifted decrements this.
            // Pop stack until we find a state that shifts the error token.
            for (;;)
            {
                yyn = yypact_[+yystack_[0].state];
                if (!yy_pact_value_is_default_(yyn))
                {
                    yyn += symbol_kind::S_YYerror;
                    if (0 <= yyn && yyn <= yylast_ && yycheck_[yyn] == symbol_kind::S_YYerror)
                    {
                        yyn = yytable_[yyn];
                        if (0 < yyn) break;
                    }
                }

                // Pop the current state because it cannot handle the error token.
                if (yystack_.size() == 1) YYABORT;

                yyerror_range[1].location = yystack_[0].location;
                yy_destroy_("Error: popping", yystack_[0]);
                yypop_();
                YY_STACK_PRINT();
            }
            {
                stack_symbol_type error_token;

                yyerror_range[2].location = yyla.location;
                YYLLOC_DEFAULT(error_token.location, yyerror_range, 2);

                // Shift the error token.
                error_token.state = state_type(yyn);
                yypush_("Shifting", YY_MOVE(error_token));
            }
            goto yynewstate;

        /*-------------------------------------.
        | yyacceptlab -- YYACCEPT comes here.  |
        `-------------------------------------*/
        yyacceptlab:
            yyresult = 0;
            goto yyreturn;

        /*-----------------------------------.
        | yyabortlab -- YYABORT comes here.  |
        `-----------------------------------*/
        yyabortlab:
            yyresult = 1;
            goto yyreturn;

        /*-----------------------------------------------------.
        | yyreturn -- parsing is finished, return the result.  |
        `-----------------------------------------------------*/
        yyreturn:
            if (!yyla.empty()) yy_destroy_("Cleanup: discarding lookahead", yyla);

            /* Do not reclaim the symbols of the rule whose action triggered
               this YYABORT or YYACCEPT.  */
            yypop_(yylen);
            YY_STACK_PRINT();
            while (1 < yystack_.size())
            {
                yy_destroy_("Cleanup: popping", yystack_[0]);
                yypop_();
            }

            return yyresult;
        }
#if YY_EXCEPTIONS
        catch (...)
        {
            YYCDEBUG << "Exception caught: cleaning lookahead and stack\n";
            // Do not try to display the values of the reclaimed symbols,
            // as their printers might throw an exception.
            if (!yyla.empty()) yy_destroy_(YY_NULLPTR, yyla);

            while (1 < yystack_.size())
            {
                yy_destroy_(YY_NULLPTR, yystack_[0]);
                yypop_();
            }
            throw;
        }
#endif  // YY_EXCEPTIONS
    }

    void YaccParser ::error(const syntax_error& yyexc) { error(yyexc.location, yyexc.what()); }

    /* Return YYSTR after stripping away unnecessary quotes and
       backslashes, so that it's suitable for yyerror.  The heuristic is
       that double-quoting is unnecessary unless the string contains an
       apostrophe, a comma, or backslash (other than backslash-backslash).
       YYSTR is taken from yytname.  */
    std::string YaccParser ::yytnamerr_(const char* yystr)
    {
        if (*yystr == '"')
        {
            std::string yyr;
            char const* yyp = yystr;

            for (;;) switch (*++yyp)
                {
                    case '\'':
                    case ',': goto do_not_strip_quotes;

                    case '\\':
                        if (*++yyp != '\\')
                            goto do_not_strip_quotes;
                        else
                            goto append;

                    append:
                    default: yyr += *yyp; break;

                    case '"': return yyr;
                }
        do_not_strip_quotes:;
        }

        return yystr;
    }

    std::string YaccParser ::symbol_name(symbol_kind_type yysymbol) { return yytnamerr_(yytname_[yysymbol]); }

    //  YaccParser ::context.
    YaccParser ::context::context(const YaccParser& yyparser, const symbol_type& yyla)
        : yyparser_(yyparser), yyla_(yyla)
    {}

    int YaccParser ::context::expected_tokens(symbol_kind_type yyarg[], int yyargn) const
    {
        // Actual number of expected tokens
        int yycount = 0;

        const int yyn = yypact_[+yyparser_.yystack_[0].state];
        if (!yy_pact_value_is_default_(yyn))
        {
            /* Start YYX at -YYN if negative to avoid negative indexes in
               YYCHECK.  In other words, skip the first -YYN actions for
               this state because they are default actions.  */
            const int yyxbegin = yyn < 0 ? -yyn : 0;
            // Stay within bounds of both yycheck and yytname.
            const int yychecklim = yylast_ - yyn + 1;
            const int yyxend     = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
            for (int yyx = yyxbegin; yyx < yyxend; ++yyx)
                if (yycheck_[yyx + yyn] == yyx && yyx != symbol_kind::S_YYerror &&
                    !yy_table_value_is_error_(yytable_[yyx + yyn]))
                {
                    if (!yyarg)
                        ++yycount;
                    else if (yycount == yyargn)
                        return 0;
                    else
                        yyarg[yycount++] = YY_CAST(symbol_kind_type, yyx);
                }
        }

        if (yyarg && yycount == 0 && 0 < yyargn) yyarg[0] = symbol_kind::S_YYEMPTY;
        return yycount;
    }

    int YaccParser ::yy_syntax_error_arguments_(const context& yyctx, symbol_kind_type yyarg[], int yyargn) const
    {
        /* There are many possibilities here to consider:
           - If this state is a consistent state with a default action, then
             the only way this function was invoked is if the default action
             is an error action.  In that case, don't check for expected
             tokens because there are none.
           - The only way there can be no lookahead present (in yyla) is
             if this state is a consistent state with a default action.
             Thus, detecting the absence of a lookahead is sufficient to
             determine that there is no unexpected or expected token to
             report.  In that case, just report a simple "syntax error".
           - Don't assume there isn't a lookahead just because this state is
             a consistent state with a default action.  There might have
             been a previous inconsistent state, consistent state with a
             non-default action, or user semantic action that manipulated
             yyla.  (However, yyla is currently not documented for users.)
           - Of course, the expected token list depends on states to have
             correct lookahead information, and it depends on the parser not
             to perform extra reductions after fetching a lookahead from the
             scanner and before detecting a syntax error.  Thus, state merging
             (from LALR or IELR) and default reductions corrupt the expected
             token list.  However, the list is correct for canonical LR with
             one exception: it will still contain any token that will not be
             accepted due to an error action in a later state.
        */

        if (!yyctx.lookahead().empty())
        {
            if (yyarg) yyarg[0] = yyctx.token();
            int yyn = yyctx.expected_tokens(yyarg ? yyarg + 1 : yyarg, yyargn - 1);
            return yyn + 1;
        }
        return 0;
    }

    // Generate an error message.
    std::string YaccParser ::yysyntax_error_(const context& yyctx) const
    {
        // Its maximum.
        enum
        {
            YYARGS_MAX = 5
        };
        // Arguments of yyformat.
        symbol_kind_type yyarg[YYARGS_MAX];
        int              yycount = yy_syntax_error_arguments_(yyctx, yyarg, YYARGS_MAX);

        char const* yyformat = YY_NULLPTR;
        switch (yycount)
        {
#define YYCASE_(N, S) \
    case N: yyformat = S; break
            default:  // Avoid compiler warnings.
                YYCASE_(0, YY_("syntax error"));
                YYCASE_(1, YY_("syntax error, unexpected %s"));
                YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
                YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
                YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
                YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
        }

        std::string yyres;
        // Argument number.
        std::ptrdiff_t yyi = 0;
        for (char const* yyp = yyformat; *yyp; ++yyp)
            if (yyp[0] == '%' && yyp[1] == 's' && yyi < yycount)
            {
                yyres += symbol_name(yyarg[yyi++]);
                ++yyp;
            }
            else
                yyres += *yyp;
        return yyres;
    }

    const short YaccParser ::yypact_ninf_ = -138;

    const signed char YaccParser ::yytable_ninf_ = -1;

    const short YaccParser ::yypact_[] = {109,
        -138,
        -138,
        -138,
        -138,
        89,
        4,
        109,
        -138,
        16,
        20,
        -138,
        -138,
        68,
        -3,
        143,
        -138,
        31,
        89,
        143,
        -138,
        139,
        143,
        -138,
        31,
        -9,
        -138,
        -138,
        -138,
        118,
        -138,
        -138,
        -138,
        143,
        46,
        2,
        -17,
        63,
        94,
        111,
        125,
        -138,
        -138,
        -138,
        -138,
        23,
        -138,
        143,
        -10,
        -138,
        107,
        -138,
        8,
        54,
        14,
        24,
        -138,
        31,
        -138,
        42,
        137,
        45,
        -138,
        93,
        69,
        157,
        -138,
        -138,
        31,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        143,
        -138,
        -138,
        143,
        -1,
        -138,
        31,
        89,
        61,
        73,
        -138,
        72,
        152,
        -138,
        -138,
        72,
        -138,
        169,
        -138,
        143,
        -138,
        206,
        -17,
        63,
        94,
        94,
        111,
        111,
        111,
        111,
        125,
        125,
        -138,
        -138,
        -138,
        -138,
        -138,
        85,
        -138,
        -138,
        182,
        -138,
        7,
        19,
        -138,
        -24,
        -138,
        -138,
        27,
        143,
        -138,
        -138,
        -138,
        72,
        -138,
        -138,
        -138,
        92,
        119,
        131,
        144,
        167,
        132,
        234,
        -138,
        218,
        -138,
        254,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        210,
        31,
        178,
        69,
        -138,
        28,
        72,
        179,
        194,
        -138,
        30,
        143,
        347,
        143,
        -138,
        -138,
        -138,
        212,
        31,
        -138,
        290,
        -138,
        -138,
        -138,
        214,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        170,
        234,
        196,
        242,
        31,
        173,
        -138,
        244,
        -138,
        -138,
        326,
        31,
        143,
        143,
        202,
        326,
        -138,
        238,
        202,
        246,
        248,
        -138,
        326,
        143,
        143,
        -138,
        174,
        177,
        326,
        326,
        -138,
        -138};

    const signed char YaccParser ::yydefact_[] = {0,
        18,
        111,
        112,
        113,
        0,
        0,
        2,
        3,
        0,
        0,
        1,
        4,
        0,
        0,
        0,
        6,
        0,
        56,
        0,
        58,
        0,
        0,
        13,
        0,
        0,
        108,
        109,
        110,
        106,
        116,
        117,
        118,
        0,
        0,
        76,
        78,
        80,
        82,
        85,
        90,
        93,
        97,
        102,
        77,
        100,
        99,
        0,
        60,
        64,
        0,
        54,
        0,
        0,
        0,
        0,
        8,
        0,
        59,
        0,
        0,
        0,
        15,
        0,
        107,
        0,
        74,
        7,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        98,
        100,
        0,
        62,
        10,
        0,
        0,
        0,
        50,
        57,
        0,
        0,
        14,
        17,
        0,
        103,
        0,
        72,
        0,
        101,
        0,
        79,
        81,
        83,
        84,
        86,
        87,
        88,
        89,
        91,
        92,
        94,
        95,
        96,
        105,
        61,
        0,
        65,
        55,
        0,
        5,
        0,
        0,
        69,
        0,
        66,
        12,
        0,
        0,
        104,
        75,
        11,
        0,
        30,
        114,
        115,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        29,
        0,
        38,
        0,
        19,
        28,
        21,
        31,
        26,
        24,
        25,
        23,
        27,
        22,
        0,
        0,
        0,
        51,
        68,
        0,
        71,
        0,
        0,
        73,
        0,
        0,
        0,
        0,
        32,
        47,
        45,
        0,
        0,
        48,
        0,
        39,
        20,
        33,
        0,
        52,
        53,
        67,
        70,
        9,
        16,
        63,
        0,
        0,
        0,
        0,
        0,
        0,
        46,
        0,
        49,
        36,
        0,
        0,
        0,
        0,
        34,
        0,
        37,
        42,
        35,
        0,
        0,
        44,
        0,
        0,
        0,
        43,
        0,
        0,
        0,
        0,
        40,
        41};

    const short YaccParser ::yypgoto_[] = {-138,
        -138,
        -138,
        259,
        108,
        -128,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        -138,
        186,
        -138,
        -18,
        3,
        180,
        -19,
        122,
        -82,
        -138,
        -33,
        -13,
        -138,
        222,
        232,
        215,
        88,
        237,
        -21,
        -138,
        -138,
        -138,
        318,
        -138,
        -4,
        -137,
        -138};

    const unsigned char YaccParser ::yydefgoto_[] = {0,
        6,
        7,
        8,
        149,
        150,
        151,
        152,
        194,
        153,
        123,
        154,
        155,
        156,
        157,
        158,
        159,
        51,
        52,
        20,
        21,
        49,
        50,
        126,
        127,
        99,
        160,
        66,
        35,
        36,
        37,
        38,
        39,
        40,
        41,
        42,
        43,
        44,
        45,
        46,
        9,
        161,
        47};

    const unsigned char YaccParser ::yytable_[] = {65,
        10,
        34,
        58,
        11,
        60,
        54,
        58,
        178,
        59,
        162,
        85,
        61,
        166,
        53,
        130,
        70,
        25,
        22,
        167,
        119,
        182,
        26,
        27,
        28,
        13,
        83,
        62,
        29,
        14,
        19,
        19,
        64,
        23,
        24,
        196,
        69,
        19,
        94,
        19,
        48,
        30,
        31,
        165,
        82,
        89,
        58,
        90,
        163,
        103,
        100,
        86,
        182,
        170,
        32,
        92,
        203,
        33,
        114,
        115,
        116,
        125,
        164,
        91,
        166,
        166,
        93,
        166,
        58,
        117,
        168,
        187,
        118,
        191,
        209,
        26,
        27,
        28,
        95,
        213,
        128,
        29,
        67,
        68,
        128,
        53,
        217,
        97,
        133,
        15,
        71,
        72,
        222,
        223,
        30,
        31,
        26,
        27,
        28,
        2,
        3,
        4,
        29,
        122,
        16,
        17,
        18,
        32,
        19,
        19,
        33,
        177,
        128,
        124,
        125,
        30,
        31,
        1,
        169,
        2,
        3,
        4,
        128,
        73,
        74,
        75,
        76,
        135,
        32,
        5,
        171,
        33,
        98,
        77,
        78,
        26,
        27,
        28,
        192,
        195,
        197,
        29,
        184,
        87,
        88,
        186,
        26,
        27,
        28,
        79,
        80,
        81,
        29,
        128,
        30,
        31,
        63,
        172,
        19,
        199,
        55,
        108,
        109,
        110,
        111,
        30,
        31,
        32,
        176,
        173,
        33,
        211,
        212,
        96,
        88,
        56,
        57,
        206,
        32,
        19,
        174,
        33,
        218,
        219,
        210,
        26,
        27,
        28,
        129,
        88,
        136,
        29,
        137,
        138,
        101,
        139,
        102,
        140,
        141,
        142,
        143,
        144,
        145,
        175,
        30,
        31,
        131,
        101,
        132,
        202,
        101,
        101,
        207,
        220,
        101,
        189,
        221,
        32,
        146,
        185,
        33,
        26,
        27,
        28,
        147,
        148,
        136,
        29,
        137,
        138,
        190,
        139,
        204,
        140,
        141,
        142,
        143,
        144,
        145,
        88,
        30,
        31,
        134,
        88,
        137,
        138,
        183,
        101,
        198,
        101,
        201,
        88,
        214,
        32,
        146,
        180,
        33,
        26,
        27,
        28,
        147,
        179,
        136,
        29,
        137,
        138,
        12,
        139,
        120,
        140,
        141,
        142,
        143,
        144,
        145,
        121,
        30,
        31,
        205,
        101,
        208,
        88,
        215,
        101,
        216,
        101,
        106,
        107,
        188,
        32,
        146,
        104,
        33,
        26,
        27,
        28,
        147,
        181,
        136,
        29,
        137,
        138,
        105,
        139,
        0,
        140,
        141,
        142,
        143,
        144,
        145,
        0,
        30,
        31,
        112,
        113,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        32,
        146,
        0,
        33,
        26,
        27,
        28,
        147,
        200,
        136,
        29,
        137,
        138,
        0,
        139,
        0,
        140,
        141,
        142,
        143,
        144,
        145,
        0,
        30,
        31,
        26,
        27,
        28,
        0,
        0,
        0,
        29,
        137,
        138,
        0,
        0,
        32,
        146,
        0,
        33,
        84,
        0,
        193,
        147,
        30,
        31,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        32,
        0,
        0,
        33,
        0,
        84,
        84,
        84,
        84,
        84,
        84,
        84,
        84,
        84,
        84,
        84,
        84,
        84};

    const short YaccParser ::yycheck_[] = {33,
        5,
        15,
        21,
        0,
        24,
        19,
        25,
        145,
        22,
        3,
        21,
        21,
        37,
        18,
        97,
        33,
        14,
        21,
        43,
        21,
        149,
        3,
        4,
        5,
        9,
        47,
        36,
        9,
        9,
        40,
        40,
        29,
        36,
        37,
        172,
        34,
        40,
        57,
        40,
        9,
        22,
        23,
        125,
        21,
        37,
        64,
        39,
        41,
        68,
        63,
        48,
        180,
        135,
        35,
        41,
        193,
        38,
        79,
        80,
        81,
        42,
        43,
        9,
        37,
        37,
        42,
        37,
        86,
        82,
        43,
        43,
        85,
        43,
        202,
        3,
        4,
        5,
        36,
        207,
        93,
        9,
        36,
        37,
        97,
        89,
        214,
        42,
        101,
        21,
        27,
        28,
        220,
        221,
        22,
        23,
        3,
        4,
        5,
        10,
        11,
        12,
        9,
        42,
        36,
        37,
        38,
        35,
        40,
        40,
        38,
        144,
        125,
        40,
        42,
        22,
        23,
        8,
        131,
        10,
        11,
        12,
        135,
        29,
        30,
        31,
        32,
        42,
        35,
        20,
        38,
        38,
        39,
        22,
        23,
        3,
        4,
        5,
        171,
        172,
        173,
        9,
        161,
        36,
        37,
        163,
        3,
        4,
        5,
        24,
        25,
        26,
        9,
        166,
        22,
        23,
        38,
        38,
        40,
        178,
        21,
        73,
        74,
        75,
        76,
        22,
        23,
        35,
        36,
        38,
        38,
        204,
        205,
        36,
        37,
        36,
        37,
        196,
        35,
        40,
        36,
        38,
        215,
        216,
        203,
        3,
        4,
        5,
        36,
        37,
        8,
        9,
        10,
        11,
        37,
        13,
        39,
        15,
        16,
        17,
        18,
        19,
        20,
        36,
        22,
        23,
        37,
        37,
        39,
        39,
        37,
        37,
        39,
        39,
        37,
        36,
        39,
        35,
        36,
        41,
        38,
        3,
        4,
        5,
        42,
        43,
        8,
        9,
        10,
        11,
        36,
        13,
        36,
        15,
        16,
        17,
        18,
        19,
        20,
        37,
        22,
        23,
        36,
        37,
        10,
        11,
        36,
        37,
        36,
        37,
        36,
        37,
        14,
        35,
        36,
        147,
        38,
        3,
        4,
        5,
        42,
        43,
        8,
        9,
        10,
        11,
        7,
        13,
        88,
        15,
        16,
        17,
        18,
        19,
        20,
        89,
        22,
        23,
        36,
        37,
        36,
        37,
        36,
        37,
        36,
        37,
        71,
        72,
        166,
        35,
        36,
        69,
        38,
        3,
        4,
        5,
        42,
        43,
        8,
        9,
        10,
        11,
        70,
        13,
        -1,
        15,
        16,
        17,
        18,
        19,
        20,
        -1,
        22,
        23,
        77,
        78,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        35,
        36,
        -1,
        38,
        3,
        4,
        5,
        42,
        43,
        8,
        9,
        10,
        11,
        -1,
        13,
        -1,
        15,
        16,
        17,
        18,
        19,
        20,
        -1,
        22,
        23,
        3,
        4,
        5,
        -1,
        -1,
        -1,
        9,
        10,
        11,
        -1,
        -1,
        35,
        36,
        -1,
        38,
        47,
        -1,
        20,
        42,
        22,
        23,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        -1,
        35,
        -1,
        -1,
        38,
        -1,
        69,
        70,
        71,
        72,
        73,
        74,
        75,
        76,
        77,
        78,
        79,
        80,
        81};

    const signed char YaccParser ::yystos_[] = {0,
        8,
        10,
        11,
        12,
        20,
        46,
        47,
        48,
        85,
        85,
        0,
        48,
        9,
        9,
        21,
        36,
        37,
        38,
        40,
        64,
        65,
        21,
        36,
        37,
        65,
        3,
        4,
        5,
        9,
        22,
        23,
        35,
        38,
        72,
        73,
        74,
        75,
        76,
        77,
        78,
        79,
        80,
        81,
        82,
        83,
        84,
        87,
        9,
        66,
        67,
        62,
        63,
        85,
        72,
        21,
        36,
        37,
        64,
        72,
        67,
        21,
        36,
        38,
        65,
        71,
        72,
        36,
        37,
        34,
        33,
        27,
        28,
        29,
        30,
        31,
        32,
        22,
        23,
        24,
        25,
        26,
        21,
        79,
        83,
        21,
        65,
        36,
        37,
        37,
        39,
        9,
        41,
        42,
        67,
        36,
        36,
        42,
        39,
        70,
        72,
        37,
        39,
        67,
        74,
        75,
        76,
        76,
        77,
        77,
        77,
        77,
        78,
        78,
        79,
        79,
        79,
        72,
        72,
        21,
        66,
        62,
        42,
        55,
        40,
        42,
        68,
        69,
        72,
        36,
        69,
        37,
        39,
        72,
        36,
        42,
        8,
        10,
        11,
        13,
        15,
        16,
        17,
        18,
        19,
        20,
        36,
        42,
        43,
        49,
        50,
        51,
        52,
        54,
        56,
        57,
        58,
        59,
        60,
        61,
        71,
        86,
        3,
        41,
        43,
        69,
        37,
        43,
        43,
        72,
        69,
        38,
        38,
        38,
        36,
        36,
        36,
        71,
        86,
        43,
        49,
        43,
        50,
        36,
        67,
        41,
        64,
        43,
        68,
        36,
        36,
        43,
        71,
        20,
        53,
        71,
        86,
        71,
        36,
        67,
        43,
        36,
        39,
        86,
        36,
        36,
        67,
        39,
        36,
        50,
        67,
        71,
        71,
        50,
        14,
        36,
        36,
        50,
        71,
        71,
        39,
        39,
        50,
        50};

    const signed char YaccParser ::yyr1_[] = {0,
        45,
        46,
        47,
        47,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        48,
        49,
        49,
        50,
        50,
        50,
        50,
        50,
        50,
        50,
        50,
        50,
        50,
        50,
        51,
        52,
        53,
        53,
        54,
        54,
        55,
        55,
        56,
        56,
        57,
        57,
        58,
        59,
        59,
        60,
        61,
        61,
        62,
        62,
        62,
        62,
        63,
        63,
        63,
        64,
        65,
        65,
        66,
        66,
        66,
        66,
        67,
        67,
        68,
        68,
        68,
        69,
        69,
        69,
        70,
        70,
        71,
        71,
        72,
        72,
        73,
        73,
        74,
        74,
        75,
        75,
        75,
        76,
        76,
        76,
        76,
        76,
        77,
        77,
        77,
        78,
        78,
        78,
        78,
        79,
        79,
        80,
        80,
        80,
        80,
        81,
        81,
        82,
        83,
        83,
        84,
        84,
        84,
        85,
        85,
        85,
        86,
        86,
        87,
        87,
        87};

    const signed char YaccParser ::yyr2_[] = {0,
        2,
        1,
        1,
        2,
        6,
        3,
        5,
        4,
        8,
        5,
        7,
        6,
        4,
        6,
        5,
        9,
        6,
        1,
        1,
        2,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        2,
        2,
        2,
        3,
        3,
        4,
        2,
        3,
        9,
        9,
        5,
        7,
        5,
        2,
        3,
        2,
        2,
        3,
        2,
        4,
        5,
        5,
        1,
        3,
        0,
        3,
        1,
        2,
        1,
        3,
        2,
        6,
        1,
        3,
        1,
        3,
        2,
        1,
        3,
        2,
        1,
        3,
        1,
        3,
        1,
        1,
        1,
        3,
        1,
        3,
        1,
        3,
        3,
        1,
        3,
        3,
        3,
        3,
        1,
        3,
        3,
        1,
        3,
        3,
        3,
        1,
        2,
        1,
        1,
        3,
        1,
        3,
        4,
        3,
        1,
        2,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1,
        1};

#if YYDEBUG || 1
    // YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
    // First, the terminals, then, starting at \a YYNTOKENS, nonterminals.
    const char* const YaccParser ::yytname_[] = {"END",
        "error",
        "\"invalid token\"",
        "INT_CONST",
        "LL_CONST",
        "FLOAT_CONST",
        "STR_CONST",
        "ERR_TOKEN",
        "SLASH_COMMENT",
        "IDENT",
        "INT",
        "FLOAT",
        "VOID",
        "IF",
        "ELSE",
        "FOR",
        "WHILE",
        "CONTINUE",
        "BREAK",
        "RETURN",
        "CONST",
        "ASSIGN",
        "PLUS",
        "MINUS",
        "STAR",
        "SLASH",
        "MOD",
        "EQ",
        "NEQ",
        "LT",
        "GT",
        "LE",
        "GE",
        "AND",
        "OR",
        "NOT",
        "SEMICOLON",
        "COMMA",
        "LPAREN",
        "RPAREN",
        "LBRACKET",
        "RBRACKET",
        "LBRACE",
        "RBRACE",
        "THEN",
        "$accept",
        "PROGRAM",
        "GLOBAL_DECL_LIST",
        "GLOBAL_DECL",
        "STMT_LIST",
        "STMT",
        "CONTINUE_STMT",
        "EXPR_STMT",
        "VAR_DECLARATION",
        "LOCAL_VAR_DECL",
        "FUNC_BODY",
        "FOR_STMT",
        "IF_STMT",
        "WHILE_STMT",
        "RETURN_STMT",
        "BREAK_STMT",
        "BLOCK_STMT",
        "PARAM_DECLARATOR",
        "PARAM_DECLARATOR_LIST",
        "ARRAY_DIM_EXPR",
        "ARRAY_DIM_LIST",
        "VAR_DECLARATOR",
        "VAR_DECLARATOR_LIST",
        "INITIALIZER",
        "INITIALIZER_LIST",
        "EXPR_LIST",
        "EXPR",
        "NOCOMMA_EXPR",
        "LOGICAL_OR_EXPR",
        "LOGICAL_AND_EXPR",
        "EQUALITY_EXPR",
        "RELATIONAL_EXPR",
        "ADDSUB_EXPR",
        "MULDIV_EXPR",
        "UNARY_EXPR",
        "BASIC_EXPR",
        "FUNC_CALL_EXPR",
        "ASSIGN_EXPR",
        "LEFT_VAL_EXPR",
        "LITERAL_EXPR",
        "TYPE",
        "VAR_TYPE",
        "UNARY_OP",
        YY_NULLPTR};
#endif

#if YYDEBUG
    const short YaccParser ::yyrline_[] = {0,
        182,
        182,
        189,
        193,
        202,
        208,
        221,
        235,
        248,
        262,
        275,
        288,
        300,
        312,
        325,
        337,
        350,
        362,
        366,
        370,
        378,
        379,
        380,
        381,
        382,
        383,
        384,
        385,
        386,
        387,
        389,
        398,
        404,
        411,
        414,
        423,
        429,
        438,
        441,
        448,
        452,
        459,
        462,
        468,
        474,
        477,
        483,
        489,
        492,
        499,
        503,
        509,
        515,
        526,
        530,
        534,
        541,
        548,
        552,
        560,
        565,
        571,
        576,
        586,
        590,
        598,
        601,
        604,
        611,
        615,
        619,
        626,
        630,
        638,
        641,
        656,
        657,
        662,
        663,
        670,
        671,
        678,
        679,
        682,
        689,
        690,
        693,
        696,
        699,
        706,
        707,
        710,
        717,
        718,
        721,
        724,
        731,
        732,
        739,
        740,
        741,
        742,
        747,
        755,
        762,
        769,
        773,
        781,
        784,
        787,
        794,
        795,
        796,
        801,
        802,
        807,
        808,
        809};

    void YaccParser ::yy_stack_print_() const
    {
        *yycdebug_ << "Stack now";
        for (stack_type::const_iterator i = yystack_.begin(), i_end = yystack_.end(); i != i_end; ++i)
            *yycdebug_ << ' ' << int(i->state);
        *yycdebug_ << '\n';
    }

    void YaccParser ::yy_reduce_print_(int yyrule) const
    {
        int yylno  = yyrline_[yyrule];
        int yynrhs = yyr2_[yyrule];
        // Print the symbols being reduced, and their result.
        *yycdebug_ << "Reducing stack by rule " << yyrule - 1 << " (line " << yylno << "):\n";
        // The symbols being reduced.
        for (int yyi = 0; yyi < yynrhs; yyi++)
            YY_SYMBOL_PRINT("   $" << yyi + 1 << " =", yystack_[(yynrhs) - (yyi + 1)]);
    }
#endif  // YYDEBUG

#line 5 "frontend/parser/yacc.y"
}  // namespace FE
#line 2759 "frontend/parser/yacc.cpp"

#line 812 "frontend/parser/yacc.y"

void FE::YaccParser::error(const FE::location& location, const std::string& message)
{
    std::cerr << "语法错误: " << message << ", 位置: " << location << std::endl;
}
