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
#define YYLLOC_DEFAULT(Current, Rhs, N)                             \
    do                                                              \
        if (N)                                                      \
        {                                                           \
            (Current).begin = YYRHSLOC(Rhs, 1).begin;               \
            (Current).end   = YYRHSLOC(Rhs, N).end;                 \
        }                                                           \
        else                                                        \
        {                                                           \
            (Current).begin = (Current).end = YYRHSLOC(Rhs, 0).end; \
        }                                                           \
    while (false)
#endif

// Enable debugging if requested.
#if YYDEBUG

// A pseudo ostream that takes yydebug_ into account.
#define YYCDEBUG \
    if (yydebug_) (*yycdebug_)

#define YY_SYMBOL_PRINT(Title, Symbol)     \
    do                                     \
    {                                      \
        if (yydebug_)                      \
        {                                  \
            *yycdebug_ << Title << ' ';    \
            yy_print_(*yycdebug_, Symbol); \
            *yycdebug_ << '\n';            \
        }                                  \
    } while (false)

#define YY_REDUCE_PRINT(Rule)                 \
    do                                        \
    {                                         \
        if (yydebug_) yy_reduce_print_(Rule); \
    } while (false)

#define YY_STACK_PRINT()                 \
    do                                   \
    {                                    \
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
#line 178 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Root*>() =
                                new Root(yystack_[0].value.as<std::vector<FE::AST::StmtNode*>*>());
                            parser.ast = yylhs.value.as<FE::AST::Root*>();
                        }
#line 1070 "frontend/parser/yacc.cpp"
                        break;

                        case 3:  // GLOBAL_DECL_LIST: GLOBAL_DECL
#line 185 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() = new std::vector<StmtNode*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1079 "frontend/parser/yacc.cpp"
                        break;

                        case 4:  // GLOBAL_DECL_LIST: GLOBAL_DECL_LIST GLOBAL_DECL
#line 189 "frontend/parser/yacc.y"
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
#line 198 "frontend/parser/yacc.y"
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
#line 204 "frontend/parser/yacc.y"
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
#line 217 "frontend/parser/yacc.y"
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
#line 231 "frontend/parser/yacc.y"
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
#line 244 "frontend/parser/yacc.y"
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

                        case 10:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE SEMICOLON
#line 258 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[5].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                yystack_[4].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            auto           emptyList = new std::vector<InitDecl*>();
                            InitDecl*      init      = new InitializerList(emptyList,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                            VarDeclarator* varDecl   = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[6].value.as<FE::AST::Type*>(),
                                declList,
                                false,
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[6].location.begin.line),
                                static_cast<int>(yystack_[6].location.begin.column));
                        }
#line 1181 "frontend/parser/yacc.cpp"
                        break;

                        case 11:  // GLOBAL_DECL: TYPE IDENT COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 273 "frontend/parser/yacc.y"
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
#line 1197 "frontend/parser/yacc.cpp"
                        break;

                        case 12:  // GLOBAL_DECL: TYPE IDENT ASSIGN NOCOMMA_EXPR COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 286 "frontend/parser/yacc.y"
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
#line 1213 "frontend/parser/yacc.cpp"
                        break;

                        case 13:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 299 "frontend/parser/yacc.y"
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
#line 1228 "frontend/parser/yacc.cpp"
                        break;

                        case 14:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE COMMA
                                  // VAR_DECLARATOR_LIST SEMICOLON
#line 311 "frontend/parser/yacc.y"
                        {
                            Entry*    entry = Entry::getEntry(yystack_[8].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                yystack_[7].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                            InitDecl* init =
                                new InitializerList(yystack_[4].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[5].location.begin.line),
                                    static_cast<int>(yystack_[5].location.begin.column));
                            VarDeclarator* firstDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));

                            // 注意：此处 VAR_DECLARATOR_LIST 是第 9 项，不是第 8 项！
                            yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->insert(
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->begin(), firstDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[9].value.as<FE::AST::Type*>(),
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                false,
                                static_cast<int>(yystack_[9].location.begin.line),
                                static_cast<int>(yystack_[9].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[9].location.begin.line),
                                static_cast<int>(yystack_[9].location.begin.column));
                        }
#line 1245 "frontend/parser/yacc.cpp"
                        break;

                        case 15:  // GLOBAL_DECL: TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE COMMA
                                  // VAR_DECLARATOR_LIST SEMICOLON
#line 325 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[7].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                yystack_[6].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                            auto           emptyList = new std::vector<InitDecl*>();
                            InitDecl*      init      = new InitializerList(emptyList,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                            VarDeclarator* firstDecl = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));

                            // 注意：此处 VAR_DECLARATOR_LIST 是第 8 项
                            yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->insert(
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>()->begin(), firstDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[8].value.as<FE::AST::Type*>(),
                                yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                false,
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[8].location.begin.line),
                                static_cast<int>(yystack_[8].location.begin.column));
                        }
#line 1263 "frontend/parser/yacc.cpp"
                        break;

                        case 16:  // GLOBAL_DECL: CONST TYPE IDENT SEMICOLON
#line 340 "frontend/parser/yacc.y"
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
#line 1279 "frontend/parser/yacc.cpp"
                        break;

                        case 17:  // GLOBAL_DECL: CONST TYPE IDENT ASSIGN NOCOMMA_EXPR SEMICOLON
#line 352 "frontend/parser/yacc.y"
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
#line 1296 "frontend/parser/yacc.cpp"
                        break;

                        case 18:  // GLOBAL_DECL: CONST TYPE IDENT ARRAY_DIM_LIST SEMICOLON
#line 365 "frontend/parser/yacc.y"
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
#line 1312 "frontend/parser/yacc.cpp"
                        break;

                        case 19:  // GLOBAL_DECL: CONST TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE
                                  // SEMICOLON
#line 377 "frontend/parser/yacc.y"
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
#line 1329 "frontend/parser/yacc.cpp"
                        break;

                        case 20:  // GLOBAL_DECL: CONST TYPE IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE SEMICOLON
#line 391 "frontend/parser/yacc.y"
                        {
                            Entry*         entry     = Entry::getEntry(yystack_[5].value.as<std::string>());
                            ExprNode*      lval      = new LeftValExpr(entry,
                                yystack_[4].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            auto           emptyList = new std::vector<InitDecl*>();
                            InitDecl*      init      = new InitializerList(emptyList,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column));
                            VarDeclarator* varDecl   = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));

                            std::vector<VarDeclarator*>* declList = new std::vector<VarDeclarator*>();
                            declList->push_back(varDecl);

                            VarDeclaration* decl = new VarDeclaration(yystack_[6].value.as<FE::AST::Type*>(),
                                declList,
                                true,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                        }
#line 1347 "frontend/parser/yacc.cpp"
                        break;

                        case 21:  // GLOBAL_DECL: CONST TYPE IDENT COMMA VAR_DECLARATOR_LIST SEMICOLON
#line 405 "frontend/parser/yacc.y"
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
#line 1362 "frontend/parser/yacc.cpp"
                        break;

                        case 22:  // GLOBAL_DECL: CONST TYPE IDENT ASSIGN NOCOMMA_EXPR COMMA VAR_DECLARATOR_LIST
                                  // SEMICOLON
#line 417 "frontend/parser/yacc.y"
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
                                true,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                            yylhs.value.as<FE::AST::StmtNode*>() = new VarDeclStmt(decl,
                                static_cast<int>(yystack_[7].location.begin.line),
                                static_cast<int>(yystack_[7].location.begin.column));
                        }
#line 1378 "frontend/parser/yacc.cpp"
                        break;

                        case 23:  // GLOBAL_DECL: SLASH_COMMENT
#line 430 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = nullptr;
                        }
#line 1384 "frontend/parser/yacc.cpp"
                        break;

                        case 24:  // STMT_LIST: STMT
#line 434 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() = new std::vector<StmtNode*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1393 "frontend/parser/yacc.cpp"
                        break;

                        case 25:  // STMT_LIST: STMT_LIST STMT
#line 438 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::StmtNode*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>();
                            if (yystack_[0].value.as<FE::AST::StmtNode*>())
                                yylhs.value.as<std::vector<FE::AST::StmtNode*>*>()->push_back(
                                    yystack_[0].value.as<FE::AST::StmtNode*>());
                        }
#line 1402 "frontend/parser/yacc.cpp"
                        break;

                        case 26:  // STMT: EXPR_STMT
#line 446 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1408 "frontend/parser/yacc.cpp"
                        break;

                        case 27:  // STMT: BLOCK_STMT
#line 447 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1414 "frontend/parser/yacc.cpp"
                        break;

                        case 28:  // STMT: RETURN_STMT
#line 448 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1420 "frontend/parser/yacc.cpp"
                        break;

                        case 29:  // STMT: IF_STMT
#line 449 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1426 "frontend/parser/yacc.cpp"
                        break;

                        case 30:  // STMT: WHILE_STMT
#line 450 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1432 "frontend/parser/yacc.cpp"
                        break;

                        case 31:  // STMT: FOR_STMT
#line 451 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1438 "frontend/parser/yacc.cpp"
                        break;

                        case 32:  // STMT: BREAK_STMT
#line 452 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1444 "frontend/parser/yacc.cpp"
                        break;

                        case 33:  // STMT: CONTINUE_STMT
#line 453 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = yystack_[0].value.as<FE::AST::StmtNode*>();
                        }
#line 1450 "frontend/parser/yacc.cpp"
                        break;

                        case 34:  // STMT: SEMICOLON
#line 454 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = nullptr;
                        }
#line 1456 "frontend/parser/yacc.cpp"
                        break;

                        case 35:  // STMT: SLASH_COMMENT
#line 455 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = nullptr;
                        }
#line 1462 "frontend/parser/yacc.cpp"
                        break;

                        case 36:  // STMT: LOCAL_VAR_DECL
#line 458 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new VarDeclStmt(yystack_[0].value.as<FE::AST::VarDeclaration*>(),
                                    static_cast<int>(yystack_[0].location.begin.line),
                                    static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 1472 "frontend/parser/yacc.cpp"
                        break;

                        case 37:  // CONTINUE_STMT: CONTINUE SEMICOLON
#line 466 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new ContinueStmt(static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1480 "frontend/parser/yacc.cpp"
                        break;

                        case 38:  // EXPR_STMT: EXPR SEMICOLON
#line 472 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new ExprStmt(yystack_[1].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[1].value.as<FE::AST::ExprNode*>()->col_num));
                        }
#line 1488 "frontend/parser/yacc.cpp"
                        break;

                        case 39:  // VAR_DECLARATION: VAR_TYPE VAR_DECLARATOR_LIST
#line 479 "frontend/parser/yacc.y"
                        {  // 确保变量声明的优先级
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[1].value.as<FE::AST::Type*>(),
                                    yystack_[0].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    false,
                                    static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1496 "frontend/parser/yacc.cpp"
                        break;

                        case 40:  // VAR_DECLARATION: CONST VAR_TYPE VAR_DECLARATOR_LIST
#line 482 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[1].value.as<FE::AST::Type*>(),
                                    yystack_[0].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    true,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1504 "frontend/parser/yacc.cpp"
                        break;

                        case 41:  // LOCAL_VAR_DECL: VAR_TYPE VAR_DECLARATOR_LIST SEMICOLON
#line 496 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[2].value.as<FE::AST::Type*>(),
                                    yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    false,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1514 "frontend/parser/yacc.cpp"
                        break;

                        case 42:  // LOCAL_VAR_DECL: CONST VAR_TYPE VAR_DECLARATOR_LIST SEMICOLON
#line 502 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::VarDeclaration*>() =
                                new VarDeclaration(yystack_[2].value.as<FE::AST::Type*>(),
                                    yystack_[1].value.as<std::vector<FE::AST::VarDeclarator*>*>(),
                                    true,
                                    static_cast<int>(yystack_[3].location.begin.line),
                                    static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 1524 "frontend/parser/yacc.cpp"
                        break;

                        case 43:  // FUNC_BODY: LBRACE RBRACE
#line 511 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = new BlockStmt(new std::vector<StmtNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1532 "frontend/parser/yacc.cpp"
                        break;

                        case 44:  // FUNC_BODY: LBRACE STMT_LIST RBRACE
#line 514 "frontend/parser/yacc.y"
                        {
                            if (!yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>())
                                yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>() = new std::vector<StmtNode*>();
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new BlockStmt(yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1541 "frontend/parser/yacc.cpp"
                        break;

                        case 45:  // FOR_STMT: FOR LPAREN VAR_DECLARATION SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 521 "frontend/parser/yacc.y"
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
#line 1550 "frontend/parser/yacc.cpp"
                        break;

                        case 46:  // FOR_STMT: FOR LPAREN EXPR SEMICOLON EXPR SEMICOLON EXPR RPAREN STMT
#line 525 "frontend/parser/yacc.y"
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
#line 1559 "frontend/parser/yacc.cpp"
                        break;

                        case 47:  // IF_STMT: IF LPAREN EXPR RPAREN STMT
#line 532 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new IfStmt(yystack_[2].value.as<FE::AST::ExprNode*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    nullptr,
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1567 "frontend/parser/yacc.cpp"
                        break;

                        case 48:  // IF_STMT: IF LPAREN EXPR RPAREN STMT ELSE STMT
#line 535 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new IfStmt(yystack_[4].value.as<FE::AST::ExprNode*>(),
                                    yystack_[2].value.as<FE::AST::StmtNode*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    static_cast<int>(yystack_[6].location.begin.line),
                                    static_cast<int>(yystack_[6].location.begin.column));
                        }
#line 1575 "frontend/parser/yacc.cpp"
                        break;

                        case 49:  // WHILE_STMT: WHILE LPAREN EXPR RPAREN STMT
#line 541 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new WhileStmt(yystack_[2].value.as<FE::AST::ExprNode*>(),
                                    yystack_[0].value.as<FE::AST::StmtNode*>(),
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1583 "frontend/parser/yacc.cpp"
                        break;

                        case 50:  // RETURN_STMT: RETURN SEMICOLON
#line 547 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = new ReturnStmt(nullptr,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1591 "frontend/parser/yacc.cpp"
                        break;

                        case 51:  // RETURN_STMT: RETURN EXPR SEMICOLON
#line 550 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new ReturnStmt(yystack_[1].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1599 "frontend/parser/yacc.cpp"
                        break;

                        case 52:  // BREAK_STMT: BREAK SEMICOLON
#line 556 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new BreakStmt(static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1607 "frontend/parser/yacc.cpp"
                        break;

                        case 53:  // BLOCK_STMT: LBRACE RBRACE
#line 562 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() = new BlockStmt(new std::vector<StmtNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1615 "frontend/parser/yacc.cpp"
                        break;

                        case 54:  // BLOCK_STMT: LBRACE STMT_LIST RBRACE
#line 565 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::StmtNode*>() =
                                new BlockStmt(yystack_[1].value.as<std::vector<FE::AST::StmtNode*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1623 "frontend/parser/yacc.cpp"
                        break;

                        case 55:  // PARAM_DECLARATOR: TYPE IDENT
#line 572 "frontend/parser/yacc.y"
                        {
                            Entry* entry = Entry::getEntry(yystack_[0].value.as<std::string>());
                            yylhs.value.as<FE::AST::ParamDeclarator*>() =
                                new ParamDeclarator(yystack_[1].value.as<FE::AST::Type*>(),
                                    entry,
                                    nullptr,
                                    static_cast<int>(yystack_[1].location.begin.line),
                                    static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1632 "frontend/parser/yacc.cpp"
                        break;

                        case 56:  // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET
#line 576 "frontend/parser/yacc.y"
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
#line 1643 "frontend/parser/yacc.cpp"
                        break;

                        case 57:  // PARAM_DECLARATOR: TYPE IDENT LBRACKET INT_CONST RBRACKET
#line 582 "frontend/parser/yacc.y"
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
#line 1654 "frontend/parser/yacc.cpp"
                        break;

                        case 58:  // PARAM_DECLARATOR: TYPE IDENT LBRACKET RBRACKET ARRAY_DIM_LIST
#line 589 "frontend/parser/yacc.y"
                        {
                            std::vector<ExprNode*>* dim = new std::vector<ExprNode*>();
                            // 第一个空维度用 -1 表示
                            dim->emplace_back(new LiteralExpr(-1,
                                static_cast<int>(yystack_[2].location.begin.line),
                                static_cast<int>(yystack_[2].location.begin.column)));
                            // 将后续的所有维度（ARRAY_DIM_LIST）添加到维度列表中
                            dim->insert(dim->end(),
                                yystack_[0].value.as<std::vector<FE::AST::ExprNode*>*>()->begin(),
                                yystack_[0].value.as<std::vector<FE::AST::ExprNode*>*>()->end());
                            Entry* entry = Entry::getEntry(yystack_[3].value.as<std::string>());
                            yylhs.value.as<FE::AST::ParamDeclarator*>() =
                                new ParamDeclarator(yystack_[4].value.as<FE::AST::Type*>(),
                                    entry,
                                    dim,
                                    static_cast<int>(yystack_[4].location.begin.line),
                                    static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1668 "frontend/parser/yacc.cpp"
                        break;

                        case 59:  // PARAM_DECLARATOR_LIST: %empty
#line 602 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>() =
                                new std::vector<ParamDeclarator*>();
                        }
#line 1676 "frontend/parser/yacc.cpp"
                        break;

                        case 60:  // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR
#line 605 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>() =
                                new std::vector<ParamDeclarator*>();
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ParamDeclarator*>());
                        }
#line 1685 "frontend/parser/yacc.cpp"
                        break;

                        case 61:  // PARAM_DECLARATOR_LIST: PARAM_DECLARATOR_LIST COMMA PARAM_DECLARATOR
#line 609 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::ParamDeclarator*>*>();
                            yylhs.value.as<std::vector<FE::AST::ParamDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ParamDeclarator*>());
                        }
#line 1694 "frontend/parser/yacc.cpp"
                        break;

                        case 62:  // ARRAY_DIM_EXPR: LBRACKET NOCOMMA_EXPR RBRACKET
#line 618 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[1].value.as<FE::AST::ExprNode*>();
                        }
#line 1702 "frontend/parser/yacc.cpp"
                        break;

                        case 63:  // ARRAY_DIM_LIST: ARRAY_DIM_EXPR
#line 625 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() = new std::vector<ExprNode*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1711 "frontend/parser/yacc.cpp"
                        break;

                        case 64:  // ARRAY_DIM_LIST: ARRAY_DIM_LIST ARRAY_DIM_EXPR
#line 629 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::ExprNode*>*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1720 "frontend/parser/yacc.cpp"
                        break;

                        case 65:  // VAR_DECLARATOR: IDENT
#line 637 "frontend/parser/yacc.y"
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
#line 1730 "frontend/parser/yacc.cpp"
                        break;

                        case 66:  // VAR_DECLARATOR: IDENT ASSIGN NOCOMMA_EXPR
#line 642 "frontend/parser/yacc.y"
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
#line 1741 "frontend/parser/yacc.cpp"
                        break;

                        case 67:  // VAR_DECLARATOR: IDENT ARRAY_DIM_LIST
#line 648 "frontend/parser/yacc.y"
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
#line 1751 "frontend/parser/yacc.cpp"
                        break;

                        case 68:  // VAR_DECLARATOR: IDENT ARRAY_DIM_LIST ASSIGN LBRACE INITIALIZER_LIST RBRACE
#line 653 "frontend/parser/yacc.y"
                        {  // 数组变量（带列表初始化）
                            Entry*    entry = Entry::getEntry(yystack_[5].value.as<std::string>());
                            ExprNode* lval  = new LeftValExpr(entry,
                                yystack_[4].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                            InitDecl* init =
                                new InitializerList(yystack_[1].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                            yylhs.value.as<FE::AST::VarDeclarator*>() = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[5].location.begin.line),
                                static_cast<int>(yystack_[5].location.begin.column));
                        }
#line 1762 "frontend/parser/yacc.cpp"
                        break;

                        case 69:  // VAR_DECLARATOR: IDENT ARRAY_DIM_LIST ASSIGN LBRACE RBRACE
#line 660 "frontend/parser/yacc.y"
                        {  // int a[5] = {};
                            Entry*    entry     = Entry::getEntry(yystack_[4].value.as<std::string>());
                            ExprNode* lval      = new LeftValExpr(entry,
                                yystack_[3].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                            auto      emptyList = new std::vector<InitDecl*>();
                            InitDecl* init      = new InitializerList(emptyList,
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                            yylhs.value.as<FE::AST::VarDeclarator*>() = new VarDeclarator(lval,
                                init,
                                static_cast<int>(yystack_[4].location.begin.line),
                                static_cast<int>(yystack_[4].location.begin.column));
                        }
#line 1774 "frontend/parser/yacc.cpp"
                        break;

                        case 70:  // VAR_DECLARATOR_LIST: VAR_DECLARATOR
#line 670 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>() = new std::vector<VarDeclarator*>();
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::VarDeclarator*>());
                        }
#line 1783 "frontend/parser/yacc.cpp"
                        break;

                        case 71:  // VAR_DECLARATOR_LIST: VAR_DECLARATOR_LIST COMMA VAR_DECLARATOR
#line 674 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::VarDeclarator*>*>();
                            yylhs.value.as<std::vector<FE::AST::VarDeclarator*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::VarDeclarator*>());
                        }
#line 1792 "frontend/parser/yacc.cpp"
                        break;

                        case 72:  // INITIALIZER: NOCOMMA_EXPR
#line 682 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::InitDecl*>() =
                                new Initializer(yystack_[0].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->col_num));
                        }
#line 1800 "frontend/parser/yacc.cpp"
                        break;

                        case 73:  // INITIALIZER: LBRACE INITIALIZER_LIST RBRACE
#line 685 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::InitDecl*>() =
                                new InitializerList(yystack_[1].value.as<std::vector<FE::AST::InitDecl*>*>(),
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                        }
#line 1808 "frontend/parser/yacc.cpp"
                        break;

                        case 74:  // INITIALIZER: LBRACE RBRACE
#line 688 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::InitDecl*>() = new InitializerList(new std::vector<InitDecl*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1816 "frontend/parser/yacc.cpp"
                        break;

                        case 75:  // INITIALIZER_LIST: INITIALIZER
#line 695 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>() = new std::vector<InitDecl*>();
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::InitDecl*>());
                        }
#line 1825 "frontend/parser/yacc.cpp"
                        break;

                        case 76:  // INITIALIZER_LIST: INITIALIZER_LIST COMMA INITIALIZER
#line 699 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::InitDecl*>*>();
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::InitDecl*>());
                        }
#line 1834 "frontend/parser/yacc.cpp"
                        break;

                        case 77:  // INITIALIZER_LIST: INITIALIZER_LIST COMMA
#line 703 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::InitDecl*>*>() =
                                yystack_[1].value.as<std::vector<FE::AST::InitDecl*>*>();
                        }
#line 1842 "frontend/parser/yacc.cpp"
                        break;

                        case 78:  // EXPR_LIST: NOCOMMA_EXPR
#line 710 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() = new std::vector<ExprNode*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1851 "frontend/parser/yacc.cpp"
                        break;

                        case 79:  // EXPR_LIST: EXPR_LIST COMMA NOCOMMA_EXPR
#line 714 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>() =
                                yystack_[2].value.as<std::vector<FE::AST::ExprNode*>*>();
                            yylhs.value.as<std::vector<FE::AST::ExprNode*>*>()->push_back(
                                yystack_[0].value.as<FE::AST::ExprNode*>());
                        }
#line 1860 "frontend/parser/yacc.cpp"
                        break;

                        case 80:  // EXPR: NOCOMMA_EXPR
#line 722 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1868 "frontend/parser/yacc.cpp"
                        break;

                        case 81:  // EXPR: EXPR COMMA NOCOMMA_EXPR
#line 725 "frontend/parser/yacc.y"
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
#line 1885 "frontend/parser/yacc.cpp"
                        break;

                        case 82:  // NOCOMMA_EXPR: LOGICAL_OR_EXPR
#line 740 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1891 "frontend/parser/yacc.cpp"
                        break;

                        case 83:  // NOCOMMA_EXPR: ASSIGN_EXPR
#line 741 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1897 "frontend/parser/yacc.cpp"
                        break;

                        case 84:  // LOGICAL_OR_EXPR: LOGICAL_AND_EXPR
#line 746 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1903 "frontend/parser/yacc.cpp"
                        break;

                        case 85:  // LOGICAL_OR_EXPR: LOGICAL_OR_EXPR OR LOGICAL_AND_EXPR
#line 747 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::OR,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1911 "frontend/parser/yacc.cpp"
                        break;

                        case 86:  // LOGICAL_AND_EXPR: EQUALITY_EXPR
#line 754 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1917 "frontend/parser/yacc.cpp"
                        break;

                        case 87:  // LOGICAL_AND_EXPR: LOGICAL_AND_EXPR AND EQUALITY_EXPR
#line 755 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::AND,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1925 "frontend/parser/yacc.cpp"
                        break;

                        case 88:  // EQUALITY_EXPR: RELATIONAL_EXPR
#line 762 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1931 "frontend/parser/yacc.cpp"
                        break;

                        case 89:  // EQUALITY_EXPR: EQUALITY_EXPR EQ RELATIONAL_EXPR
#line 763 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::EQ,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1939 "frontend/parser/yacc.cpp"
                        break;

                        case 90:  // EQUALITY_EXPR: EQUALITY_EXPR NEQ RELATIONAL_EXPR
#line 766 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::NEQ,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1947 "frontend/parser/yacc.cpp"
                        break;

                        case 91:  // RELATIONAL_EXPR: ADDSUB_EXPR
#line 773 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1953 "frontend/parser/yacc.cpp"
                        break;

                        case 92:  // RELATIONAL_EXPR: RELATIONAL_EXPR LT ADDSUB_EXPR
#line 774 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::LT,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1961 "frontend/parser/yacc.cpp"
                        break;

                        case 93:  // RELATIONAL_EXPR: RELATIONAL_EXPR GT ADDSUB_EXPR
#line 777 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::GT,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1969 "frontend/parser/yacc.cpp"
                        break;

                        case 94:  // RELATIONAL_EXPR: RELATIONAL_EXPR LE ADDSUB_EXPR
#line 780 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::LE,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1977 "frontend/parser/yacc.cpp"
                        break;

                        case 95:  // RELATIONAL_EXPR: RELATIONAL_EXPR GE ADDSUB_EXPR
#line 783 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::GE,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1985 "frontend/parser/yacc.cpp"
                        break;

                        case 96:  // ADDSUB_EXPR: MULDIV_EXPR
#line 790 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 1991 "frontend/parser/yacc.cpp"
                        break;

                        case 97:  // ADDSUB_EXPR: ADDSUB_EXPR PLUS MULDIV_EXPR
#line 791 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::ADD,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 1999 "frontend/parser/yacc.cpp"
                        break;

                        case 98:  // ADDSUB_EXPR: ADDSUB_EXPR MINUS MULDIV_EXPR
#line 794 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::SUB,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2007 "frontend/parser/yacc.cpp"
                        break;

                        case 99:  // MULDIV_EXPR: UNARY_EXPR
#line 801 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 2013 "frontend/parser/yacc.cpp"
                        break;

                        case 100:  // MULDIV_EXPR: MULDIV_EXPR STAR UNARY_EXPR
#line 802 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::MUL,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2021 "frontend/parser/yacc.cpp"
                        break;

                        case 101:  // MULDIV_EXPR: MULDIV_EXPR SLASH UNARY_EXPR
#line 805 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::DIV,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2029 "frontend/parser/yacc.cpp"
                        break;

                        case 102:  // MULDIV_EXPR: MULDIV_EXPR MOD UNARY_EXPR
#line 808 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::MOD,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2037 "frontend/parser/yacc.cpp"
                        break;

                        case 103:  // UNARY_EXPR: BASIC_EXPR
#line 815 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 2043 "frontend/parser/yacc.cpp"
                        break;

                        case 104:  // UNARY_EXPR: UNARY_OP UNARY_EXPR
#line 816 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() =
                                new UnaryExpr(yystack_[1].value.as<FE::AST::Operator>(),
                                    yystack_[0].value.as<FE::AST::ExprNode*>(),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->line_num),
                                    static_cast<int>(yystack_[0].value.as<FE::AST::ExprNode*>()->col_num));
                        }
#line 2051 "frontend/parser/yacc.cpp"
                        break;

                        case 105:  // BASIC_EXPR: LITERAL_EXPR
#line 823 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 2057 "frontend/parser/yacc.cpp"
                        break;

                        case 106:  // BASIC_EXPR: LEFT_VAL_EXPR
#line 824 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 2063 "frontend/parser/yacc.cpp"
                        break;

                        case 107:  // BASIC_EXPR: LPAREN EXPR RPAREN
#line 825 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[1].value.as<FE::AST::ExprNode*>();
                        }
#line 2069 "frontend/parser/yacc.cpp"
                        break;

                        case 108:  // BASIC_EXPR: FUNC_CALL_EXPR
#line 826 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::ExprNode*>() = yystack_[0].value.as<FE::AST::ExprNode*>();
                        }
#line 2075 "frontend/parser/yacc.cpp"
                        break;

                        case 109:  // FUNC_CALL_EXPR: IDENT LPAREN RPAREN
#line 831 "frontend/parser/yacc.y"
                        {  // 无参数函数调用
                            std::string funcName = yystack_[2].value.as<std::string>();
                            Entry*      entry    = Entry::getEntry(funcName);

                            if (funcName == "starttime" || funcName == "stoptime")
                            {
                                // A. 也可以 new 一个专门的 BuiltinExpr 节点
                                yylhs.value.as<FE::AST::ExprNode*>() = new CallExpr(entry,
                                    nullptr,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                            }
                            else
                            {
                                yylhs.value.as<FE::AST::ExprNode*>() = new CallExpr(entry,
                                    nullptr,
                                    static_cast<int>(yystack_[2].location.begin.line),
                                    static_cast<int>(yystack_[2].location.begin.column));
                            }
                        }
#line 2095 "frontend/parser/yacc.cpp"
                        break;

                        case 110:  // FUNC_CALL_EXPR: IDENT LPAREN EXPR_LIST RPAREN
#line 846 "frontend/parser/yacc.y"
                        {  // 有参数函数调用
                            Entry* entry                         = Entry::getEntry(yystack_[3].value.as<std::string>());
                            yylhs.value.as<FE::AST::ExprNode*>() = new CallExpr(entry,
                                yystack_[1].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[3].location.begin.line),
                                static_cast<int>(yystack_[3].location.begin.column));
                        }
#line 2106 "frontend/parser/yacc.cpp"
                        break;

                        case 111:  // ASSIGN_EXPR: LEFT_VAL_EXPR ASSIGN NOCOMMA_EXPR
#line 858 "frontend/parser/yacc.y"
                        {  // 赋值表达式
                            yylhs.value.as<FE::AST::ExprNode*>() = new BinaryExpr(Operator::ASSIGN,
                                yystack_[2].value.as<FE::AST::ExprNode*>(),
                                yystack_[0].value.as<FE::AST::ExprNode*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2114 "frontend/parser/yacc.cpp"
                        break;

                        case 112:  // LEFT_VAL_EXPR: IDENT
#line 865 "frontend/parser/yacc.y"
                        {  // 普通变量（如 a）
                            Entry* entry                         = Entry::getEntry(yystack_[0].value.as<std::string>());
                            yylhs.value.as<FE::AST::ExprNode*>() = new LeftValExpr(entry,
                                nullptr,
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2123 "frontend/parser/yacc.cpp"
                        break;

                        case 113:  // LEFT_VAL_EXPR: IDENT ARRAY_DIM_LIST
#line 869 "frontend/parser/yacc.y"
                        {  // 数组访问（如 a[10][20]）
                            Entry* entry                         = Entry::getEntry(yystack_[1].value.as<std::string>());
                            yylhs.value.as<FE::AST::ExprNode*>() = new LeftValExpr(entry,
                                yystack_[0].value.as<std::vector<FE::AST::ExprNode*>*>(),
                                static_cast<int>(yystack_[1].location.begin.line),
                                static_cast<int>(yystack_[1].location.begin.column));
                        }
#line 2132 "frontend/parser/yacc.cpp"
                        break;

                        case 114:  // LITERAL_EXPR: INT_CONST
#line 877 "frontend/parser/yacc.y"
                        {  // int 常量
                            yylhs.value.as<FE::AST::ExprNode*>() = new LiteralExpr(yystack_[0].value.as<int>(),
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2140 "frontend/parser/yacc.cpp"
                        break;

                        case 115:  // LITERAL_EXPR: LL_CONST
#line 880 "frontend/parser/yacc.y"
                        {  // long long 常量
                            yylhs.value.as<FE::AST::ExprNode*>() = new LiteralExpr(yystack_[0].value.as<long long>(),
                                static_cast<int>(yystack_[0].location.begin.line),
                                static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2148 "frontend/parser/yacc.cpp"
                        break;

                        case 116:  // LITERAL_EXPR: FLOAT_CONST
#line 883 "frontend/parser/yacc.y"
                        {  // float 常量（double 转 float）
                            yylhs.value.as<FE::AST::ExprNode*>() =
                                new LiteralExpr(static_cast<float>(yystack_[0].value.as<double>()),
                                    static_cast<int>(yystack_[0].location.begin.line),
                                    static_cast<int>(yystack_[0].location.begin.column));
                        }
#line 2156 "frontend/parser/yacc.cpp"
                        break;

                        case 117:  // TYPE: INT
#line 890 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::INT);
                        }
#line 2162 "frontend/parser/yacc.cpp"
                        break;

                        case 118:  // TYPE: FLOAT
#line 891 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::FLOAT);
                        }
#line 2168 "frontend/parser/yacc.cpp"
                        break;

                        case 119:  // TYPE: VOID
#line 892 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::VOID);
                        }
#line 2174 "frontend/parser/yacc.cpp"
                        break;

                        case 120:  // VAR_TYPE: INT
#line 897 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::INT);
                        }
#line 2180 "frontend/parser/yacc.cpp"
                        break;

                        case 121:  // VAR_TYPE: FLOAT
#line 898 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Type*>() = TypeFactory::getBasicType(Type_t::FLOAT);
                        }
#line 2186 "frontend/parser/yacc.cpp"
                        break;

                        case 122:  // UNARY_OP: PLUS
#line 903 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Operator>() = Operator::ADD;
                        }
#line 2192 "frontend/parser/yacc.cpp"
                        break;

                        case 123:  // UNARY_OP: MINUS
#line 904 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Operator>() = Operator::SUB;
                        }
#line 2198 "frontend/parser/yacc.cpp"
                        break;

                        case 124:  // UNARY_OP: NOT
#line 905 "frontend/parser/yacc.y"
                        {
                            yylhs.value.as<FE::AST::Operator>() = Operator::NOT;
                        }
#line 2204 "frontend/parser/yacc.cpp"
                        break;

#line 2208 "frontend/parser/yacc.cpp"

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

    const short YaccParser ::yypact_ninf_ = -142;

    const signed char YaccParser ::yytable_ninf_ = -1;

    const short YaccParser ::yypact_[] = {87,
        -142,
        -142,
        -142,
        -142,
        108,
        14,
        87,
        -142,
        17,
        42,
        -142,
        -142,
        -8,
        -3,
        439,
        -142,
        45,
        108,
        439,
        -142,
        41,
        439,
        -142,
        45,
        -5,
        -142,
        -142,
        -142,
        -23,
        -142,
        -142,
        -142,
        439,
        109,
        29,
        38,
        133,
        74,
        165,
        127,
        -142,
        -142,
        -142,
        -142,
        47,
        -142,
        439,
        3,
        -142,
        153,
        -142,
        95,
        81,
        55,
        58,
        -142,
        45,
        -142,
        155,
        157,
        70,
        -142,
        390,
        76,
        128,
        -142,
        -142,
        45,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        439,
        -142,
        -142,
        439,
        24,
        -142,
        45,
        108,
        85,
        101,
        -142,
        18,
        183,
        -142,
        45,
        -142,
        289,
        -142,
        131,
        -142,
        439,
        -142,
        185,
        38,
        133,
        74,
        74,
        165,
        165,
        165,
        165,
        127,
        127,
        -142,
        -142,
        -142,
        -142,
        -142,
        112,
        -142,
        -142,
        120,
        -142,
        5,
        311,
        187,
        -142,
        12,
        -142,
        -142,
        189,
        137,
        30,
        439,
        -142,
        -142,
        -142,
        333,
        -142,
        -142,
        -142,
        126,
        145,
        169,
        141,
        173,
        432,
        191,
        -142,
        195,
        -142,
        231,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        192,
        45,
        140,
        76,
        -142,
        33,
        -142,
        45,
        79,
        219,
        -142,
        -142,
        180,
        -142,
        -142,
        49,
        439,
        411,
        439,
        -142,
        -142,
        -142,
        221,
        45,
        -142,
        267,
        -142,
        -142,
        -142,
        223,
        -142,
        76,
        -142,
        225,
        -142,
        -142,
        45,
        -142,
        -142,
        132,
        191,
        196,
        227,
        45,
        135,
        -142,
        259,
        -142,
        -142,
        -142,
        263,
        369,
        45,
        439,
        439,
        190,
        369,
        -142,
        -142,
        229,
        190,
        270,
        281,
        -142,
        369,
        439,
        439,
        -142,
        139,
        143,
        369,
        369,
        -142,
        -142};

    const signed char YaccParser ::yydefact_[] = {0,
        23,
        117,
        118,
        119,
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
        59,
        0,
        63,
        0,
        0,
        16,
        0,
        0,
        114,
        115,
        116,
        112,
        122,
        123,
        124,
        0,
        0,
        82,
        84,
        86,
        88,
        91,
        96,
        99,
        103,
        108,
        83,
        106,
        105,
        0,
        65,
        70,
        0,
        60,
        0,
        0,
        0,
        0,
        8,
        0,
        64,
        0,
        0,
        0,
        18,
        0,
        113,
        0,
        80,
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
        104,
        106,
        0,
        67,
        11,
        0,
        0,
        0,
        55,
        62,
        0,
        0,
        17,
        0,
        21,
        0,
        109,
        0,
        78,
        0,
        107,
        0,
        85,
        87,
        89,
        90,
        92,
        93,
        94,
        95,
        97,
        98,
        100,
        101,
        102,
        111,
        66,
        0,
        71,
        61,
        0,
        5,
        0,
        0,
        0,
        75,
        0,
        72,
        13,
        0,
        0,
        0,
        0,
        110,
        81,
        12,
        0,
        35,
        120,
        121,
        0,
        0,
        0,
        0,
        0,
        0,
        0,
        34,
        0,
        43,
        0,
        24,
        33,
        26,
        36,
        31,
        29,
        30,
        28,
        32,
        27,
        0,
        0,
        0,
        56,
        74,
        0,
        10,
        0,
        77,
        0,
        22,
        20,
        0,
        79,
        69,
        0,
        0,
        0,
        0,
        37,
        52,
        50,
        0,
        0,
        53,
        0,
        44,
        25,
        38,
        0,
        57,
        58,
        73,
        0,
        76,
        9,
        0,
        19,
        68,
        0,
        0,
        0,
        0,
        0,
        0,
        51,
        0,
        54,
        41,
        15,
        0,
        0,
        0,
        0,
        0,
        39,
        0,
        42,
        14,
        47,
        40,
        0,
        0,
        49,
        0,
        0,
        0,
        48,
        0,
        0,
        0,
        0,
        45,
        46};

    const short YaccParser ::yypgoto_[] = {-142,
        -142,
        -142,
        238,
        114,
        -141,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        -142,
        163,
        -142,
        -20,
        -10,
        193,
        -21,
        96,
        -87,
        -142,
        -33,
        -13,
        -142,
        210,
        218,
        250,
        35,
        248,
        -22,
        -142,
        -142,
        -142,
        409,
        -142,
        2,
        -139,
        -142};

    const unsigned char YaccParser ::yydefgoto_[] = {0,
        6,
        7,
        8,
        153,
        154,
        155,
        156,
        205,
        157,
        124,
        158,
        159,
        160,
        161,
        162,
        163,
        51,
        52,
        20,
        21,
        49,
        50,
        128,
        129,
        100,
        164,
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
        165,
        47};

    const unsigned char YaccParser ::yytable_[] = {65,
        58,
        34,
        60,
        25,
        58,
        54,
        10,
        166,
        59,
        187,
        134,
        191,
        15,
        11,
        63,
        61,
        19,
        22,
        64,
        53,
        26,
        27,
        28,
        85,
        83,
        13,
        29,
        16,
        17,
        18,
        62,
        19,
        23,
        24,
        19,
        94,
        19,
        86,
        169,
        30,
        31,
        207,
        19,
        58,
        120,
        167,
        104,
        191,
        172,
        101,
        14,
        179,
        32,
        48,
        173,
        33,
        115,
        116,
        117,
        126,
        127,
        55,
        69,
        19,
        216,
        58,
        172,
        82,
        118,
        172,
        70,
        119,
        176,
        223,
        132,
        196,
        56,
        57,
        227,
        130,
        19,
        26,
        27,
        28,
        130,
        172,
        231,
        29,
        137,
        91,
        53,
        202,
        236,
        237,
        1,
        92,
        2,
        3,
        4,
        93,
        30,
        31,
        73,
        74,
        75,
        76,
        5,
        109,
        110,
        111,
        112,
        98,
        130,
        32,
        186,
        19,
        33,
        2,
        3,
        4,
        126,
        177,
        26,
        27,
        28,
        130,
        123,
        140,
        29,
        141,
        142,
        89,
        143,
        90,
        144,
        145,
        146,
        147,
        148,
        149,
        125,
        30,
        31,
        193,
        67,
        68,
        203,
        206,
        208,
        197,
        79,
        80,
        81,
        139,
        32,
        150,
        195,
        33,
        130,
        71,
        72,
        151,
        152,
        180,
        102,
        210,
        103,
        135,
        102,
        136,
        215,
        102,
        175,
        220,
        58,
        102,
        183,
        234,
        214,
        102,
        194,
        235,
        181,
        225,
        226,
        219,
        77,
        78,
        87,
        88,
        95,
        96,
        97,
        88,
        224,
        232,
        233,
        26,
        27,
        28,
        141,
        142,
        140,
        29,
        141,
        142,
        182,
        143,
        184,
        144,
        145,
        146,
        147,
        148,
        149,
        201,
        30,
        31,
        131,
        88,
        138,
        88,
        170,
        171,
        174,
        88,
        88,
        192,
        102,
        32,
        150,
        217,
        33,
        26,
        27,
        28,
        151,
        188,
        140,
        29,
        141,
        142,
        228,
        143,
        12,
        144,
        145,
        146,
        147,
        148,
        149,
        122,
        30,
        31,
        199,
        200,
        209,
        102,
        212,
        88,
        213,
        88,
        218,
        102,
        189,
        32,
        150,
        198,
        33,
        26,
        27,
        28,
        151,
        190,
        140,
        29,
        141,
        142,
        105,
        143,
        121,
        144,
        145,
        146,
        147,
        148,
        149,
        106,
        30,
        31,
        0,
        26,
        27,
        28,
        221,
        88,
        0,
        29,
        222,
        88,
        0,
        32,
        150,
        0,
        33,
        229,
        102,
        0,
        151,
        211,
        30,
        31,
        0,
        26,
        27,
        28,
        230,
        102,
        0,
        29,
        107,
        108,
        0,
        32,
        113,
        114,
        33,
        0,
        0,
        0,
        126,
        133,
        30,
        31,
        0,
        26,
        27,
        28,
        0,
        0,
        0,
        29,
        0,
        0,
        0,
        32,
        0,
        0,
        33,
        0,
        0,
        0,
        126,
        168,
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
        26,
        27,
        28,
        126,
        178,
        140,
        29,
        141,
        142,
        0,
        143,
        0,
        144,
        145,
        146,
        147,
        148,
        149,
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
        0,
        0,
        0,
        0,
        32,
        150,
        0,
        33,
        0,
        0,
        0,
        151,
        30,
        31,
        26,
        27,
        28,
        0,
        0,
        0,
        29,
        141,
        142,
        0,
        0,
        32,
        0,
        0,
        33,
        99,
        0,
        204,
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
        26,
        27,
        28,
        0,
        32,
        0,
        29,
        33,
        0,
        0,
        0,
        0,
        30,
        31,
        84,
        0,
        0,
        0,
        0,
        30,
        31,
        0,
        0,
        0,
        0,
        32,
        185,
        0,
        33,
        0,
        0,
        0,
        32,
        0,
        0,
        33,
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
        21,
        15,
        24,
        14,
        25,
        19,
        5,
        3,
        22,
        149,
        98,
        153,
        21,
        0,
        38,
        21,
        40,
        21,
        29,
        18,
        3,
        4,
        5,
        21,
        47,
        9,
        9,
        36,
        37,
        38,
        36,
        40,
        36,
        37,
        40,
        57,
        40,
        48,
        126,
        22,
        23,
        181,
        40,
        64,
        21,
        41,
        68,
        189,
        37,
        63,
        9,
        139,
        35,
        9,
        43,
        38,
        79,
        80,
        81,
        42,
        43,
        21,
        34,
        40,
        204,
        86,
        37,
        21,
        82,
        37,
        33,
        85,
        43,
        215,
        96,
        43,
        36,
        37,
        220,
        93,
        40,
        3,
        4,
        5,
        98,
        37,
        228,
        9,
        102,
        9,
        89,
        43,
        234,
        235,
        8,
        41,
        10,
        11,
        12,
        42,
        22,
        23,
        29,
        30,
        31,
        32,
        20,
        73,
        74,
        75,
        76,
        42,
        126,
        35,
        148,
        40,
        38,
        10,
        11,
        12,
        42,
        135,
        3,
        4,
        5,
        139,
        42,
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
        40,
        22,
        23,
        165,
        36,
        37,
        180,
        181,
        182,
        171,
        24,
        25,
        26,
        42,
        35,
        36,
        167,
        38,
        172,
        27,
        28,
        42,
        43,
        38,
        37,
        187,
        39,
        37,
        37,
        39,
        39,
        37,
        36,
        39,
        195,
        37,
        36,
        39,
        200,
        37,
        41,
        39,
        38,
        217,
        218,
        207,
        22,
        23,
        36,
        37,
        36,
        37,
        36,
        37,
        216,
        229,
        230,
        3,
        4,
        5,
        10,
        11,
        8,
        9,
        10,
        11,
        38,
        13,
        36,
        15,
        16,
        17,
        18,
        19,
        20,
        36,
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
        37,
        36,
        37,
        35,
        36,
        36,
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
        14,
        13,
        7,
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
        36,
        37,
        151,
        35,
        36,
        172,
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
        69,
        13,
        88,
        15,
        16,
        17,
        18,
        19,
        20,
        70,
        22,
        23,
        -1,
        3,
        4,
        5,
        36,
        37,
        -1,
        9,
        36,
        37,
        -1,
        35,
        36,
        -1,
        38,
        36,
        37,
        -1,
        42,
        43,
        22,
        23,
        -1,
        3,
        4,
        5,
        36,
        37,
        -1,
        9,
        71,
        72,
        -1,
        35,
        77,
        78,
        38,
        -1,
        -1,
        -1,
        42,
        43,
        22,
        23,
        -1,
        3,
        4,
        5,
        -1,
        -1,
        -1,
        9,
        -1,
        -1,
        -1,
        35,
        -1,
        -1,
        38,
        -1,
        -1,
        -1,
        42,
        43,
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
        -1,
        -1,
        -1,
        -1,
        35,
        36,
        -1,
        38,
        -1,
        -1,
        -1,
        42,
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
        -1,
        -1,
        38,
        39,
        -1,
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
        3,
        4,
        5,
        -1,
        35,
        -1,
        9,
        38,
        -1,
        -1,
        -1,
        -1,
        22,
        23,
        47,
        -1,
        -1,
        -1,
        -1,
        22,
        23,
        -1,
        -1,
        -1,
        -1,
        35,
        36,
        -1,
        38,
        -1,
        -1,
        -1,
        35,
        -1,
        -1,
        38,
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
        37,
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
        43,
        68,
        69,
        72,
        36,
        67,
        43,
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
        36,
        37,
        37,
        43,
        36,
        36,
        43,
        72,
        43,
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
        65,
        43,
        67,
        68,
        36,
        37,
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
        36,
        67,
        39,
        86,
        36,
        36,
        67,
        39,
        36,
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
        7,
        5,
        7,
        6,
        10,
        9,
        4,
        6,
        5,
        9,
        8,
        6,
        8,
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
        0,
        1,
        3,
        3,
        1,
        2,
        1,
        3,
        2,
        6,
        5,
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
        178,
        178,
        185,
        189,
        198,
        204,
        217,
        231,
        244,
        258,
        273,
        286,
        299,
        311,
        325,
        340,
        352,
        365,
        377,
        391,
        405,
        417,
        430,
        434,
        438,
        446,
        447,
        448,
        449,
        450,
        451,
        452,
        453,
        454,
        455,
        457,
        466,
        472,
        479,
        482,
        495,
        501,
        511,
        514,
        521,
        525,
        532,
        535,
        541,
        547,
        550,
        556,
        562,
        565,
        572,
        576,
        582,
        589,
        602,
        605,
        609,
        618,
        625,
        629,
        637,
        642,
        648,
        653,
        660,
        670,
        674,
        682,
        685,
        688,
        695,
        699,
        703,
        710,
        714,
        722,
        725,
        740,
        741,
        746,
        747,
        754,
        755,
        762,
        763,
        766,
        773,
        774,
        777,
        780,
        783,
        790,
        791,
        794,
        801,
        802,
        805,
        808,
        815,
        816,
        823,
        824,
        825,
        826,
        831,
        846,
        858,
        865,
        869,
        877,
        880,
        883,
        890,
        891,
        892,
        897,
        898,
        903,
        904,
        905};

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
#line 2894 "frontend/parser/yacc.cpp"

#line 908 "frontend/parser/yacc.y"

void FE::YaccParser::error(const FE::location& location, const std::string& message)
{
    std::cerr << "语法错误: " << message << ", 位置: " << location << std::endl;
}
