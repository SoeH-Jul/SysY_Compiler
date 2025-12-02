#include "frontend/symbol/symbol_table.h"
#include <debug.h>
#include <vector>
#include <map>
#include <memory>

namespace FE::Sym
{
    //作用域
    struct Scope {
        std::map<std::string, FE::AST::VarAttr> symbols;//符号名称映射为属性
        std::map<std::string, Entry*> entries;//符号-指针
        bool isGlobal;//判断全局
        
        Scope(bool global = false) : isGlobal(global) {}
    };

    static std::vector<Scope> scopes;
    static int scopeDepth = 0;//作用域深度

    //重置
    void SymTable::reset_impl() { 
        //TODO("Lab3-1: Reset symbol table"); 
        scopes.clear();
        scopeDepth = 0;
        
        // 创建全局作用域（调用进入函数
        enterScope_impl();
    }

    //进入退出
    void SymTable::enterScope_impl() { 
        //TODO("Lab3-1: Enter new scope"); 
        bool isGlobal = scopes.empty();//没有作用域时，新作用域是全局
        scopes.push_back(Scope(isGlobal));//新作用域入栈
        scopeDepth++;
    }

    void SymTable::exitScope_impl() { 
        //TODO("Lab3-1: Exit current scope"); 
        if (scopes.size() > 1) {  // 不能退出全局作用域
            scopes.pop_back();
            scopeDepth--;
        }
    }

    //添加符号
    void SymTable::addSymbol_impl(Entry* entry, FE::AST::VarAttr& attr)
    {
        (void)entry;
        (void)attr;
        //TODO("Lab3-1: Add symbol to current scope");
        if (scopes.empty()) {
            enterScope_impl();  // 确保至少有一个作用域
        }
        
        Scope& currentScope = scopes.back();//获取当前作用域（栈顶）

        // name：私有成员，访问
        std::string symbolName = entry->getName();
        
        // 检查当前作用域是否存在同名符号
        if (currentScope.symbols.find(symbolName) != currentScope.symbols.end()) {
            // 返回错误(在语义分析阶段)
            return;
        }

        // 添加符号到当前作用域
        currentScope.symbols[symbolName] = attr;
        currentScope.entries[symbolName] = entry;
    }

    //查找符号
    FE::AST::VarAttr* SymTable::getSymbol_impl(Entry* entry)
    {
        (void)entry;
        //TODO("Lab3-1: Get symbol from symbol table");
        std::string symbolName = entry->getName();
        
        // 从当前作用域逐级向上查找符号（栈顶到栈底） - it：反向迭代器
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            //scopes.rbegin()最后一个元素：当前作用域；scopes.rend()第一个元素；++it向前移动
            auto symbolIt = it->symbols.find(symbolName);//查找符号
            if (symbolIt != it->symbols.end()) {
                return &symbolIt->second;
            }
        }
        return nullptr;  //没找到
    }

    bool SymTable::isGlobalScope_impl() { 
        //TODO("Lab3-1: Check if current scope is global scope"); 
        return !scopes.empty() && scopes.back().isGlobal;
    }

    int SymTable::getScopeDepth_impl() { 
        //TODO("Lab3-1: Get current scope depth"); 
        return scopeDepth;
    }
}  // namespace FE::Sym