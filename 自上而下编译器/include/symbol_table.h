/**
 * @file symbol_table.h
 * @brief 符号表管理器
 */

#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "common.h"

namespace Compiler {

/**
 * @brief 作用域
 */
struct Scope {
    int id;
    int parentId;
    std::map<std::string, Symbol> symbols;
    
    Scope(int i, int p) : id(i), parentId(p) {}
};

/**
 * @brief 符号表管理器
 */
class SymbolTable {
public:
    SymbolTable();
    ~SymbolTable() = default;
    
    /**
     * @brief 进入新作用域
     */
    void enterScope();
    
    /**
     * @brief 离开当前作用域
     */
    void exitScope();
    
    /**
     * @brief 插入符号
     * @return 是否成功（重复定义返回false）
     */
    bool insert(const std::string& name, SymbolKind kind, DataType type, int size = 4);
    
    /**
     * @brief 查找符号（当前作用域及所有父作用域）
     */
    Symbol* lookup(const std::string& name);
    
    /**
     * @brief 在当前作用域查找符号
     */
    Symbol* lookupLocal(const std::string& name);
    
    /**
     * @brief 获取当前作用域ID
     */
    int getCurrentScopeId() const { return currentScopeId_; }
    
    /**
     * @brief 获取所有符号
     */
    std::vector<Symbol> getAllSymbols() const;
    
    /**
     * @brief 打印符号表
     */
    void print(std::ostream& out = std::cout) const;
    
    /**
     * @brief 清空符号表
     */
    void clear();

private:
    std::vector<Scope> scopes_;
    int currentScopeId_;
    int nextScopeId_;
    int nextAddress_;
};

} // namespace Compiler

#endif // SYMBOL_TABLE_H
