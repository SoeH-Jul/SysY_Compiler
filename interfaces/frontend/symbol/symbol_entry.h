#ifndef __FRONTEND_SYMBOL_SYMBOL_ENTRY_H__
#define __FRONTEND_SYMBOL_SYMBOL_ENTRY_H__
//全局唯一符号名管理
#include <string>
#include <unordered_map>

namespace FE::Sym
{
    class Entry
    {
        friend class EntryDeleter;

      private:
        static std::unordered_map<std::string, Entry*> entryMap;//entrymap保存创建过的符号条目
        //符号名，指针
        static void                                    clear();

      public:
        static Entry* getEntry(std::string name);
        //根据符号名获取一个唯一的 Entry 实例；如果该名字已存在于 entryMap 中，直接返回；如果不存在，则创建新对象并记录到 entryMap

      private:
        Entry(std::string name = "NULL");//构造函数为 私有，防止外部直接 new Entry
        ~Entry() = default;
        std::string name;

      public:
        const std::string& getName();
    };

    class EntryDeleter//Entry 的友元，用于管理符号表的销毁
    {
      private:
        EntryDeleter();
        ~EntryDeleter();

      public:
        EntryDeleter(const EntryDeleter&)                   = delete;
        EntryDeleter&        operator=(const EntryDeleter&) = delete;//删除拷贝构造和赋值运算符，禁止拷贝
        static EntryDeleter& getInstance();//返回全局唯一的 EntryDeleter 实例
    };
}  // namespace FE::Sym

#endif  // __FRONTEND_SYMBOL_SYMBOL_ENTRY_H__
