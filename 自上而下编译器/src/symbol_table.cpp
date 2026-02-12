/**
 * @file symbol_table.cpp
 * @brief 符号表管理器实现
 */

#include "../include/symbol_table.h"
#include <iomanip>

namespace Compiler {

SymbolTable::SymbolTable() 
    : currentScopeId_(0), nextScopeId_(1), nextAddress_(0) {
    // 创建全局作用域
    scopes_.push_back(Scope(0, -1));
}

void SymbolTable::enterScope() {
    int newScopeId = nextScopeId_++;
    scopes_.push_back(Scope(newScopeId, currentScopeId_));
    currentScopeId_ = newScopeId;
}

void SymbolTable::exitScope() {
    if (currentScopeId_ > 0) {
        // 找到当前作用域并获取父作用域ID
        for (const auto& scope : scopes_) {
            if (scope.id == currentScopeId_) {
                currentScopeId_ = scope.parentId;
                break;
            }
        }
    }
}

bool SymbolTable::insert(const std::string& name, SymbolKind kind, 
                         DataType type, int size) {
    // 检查当前作用域是否已存在
    if (lookupLocal(name)) {
        return false; // 重复定义
    }
    
    Symbol symbol;
    symbol.name = name;
    symbol.kind = kind;
    symbol.type = type;
    symbol.size = size;
    symbol.address = nextAddress_;
    symbol.scope = currentScopeId_;
    symbol.arraySize = 0;
    
    nextAddress_ += size;
    
    // 找到当前作用域并添加符号
    for (auto& scope : scopes_) {
        if (scope.id == currentScopeId_) {
            scope.symbols[name] = symbol;
            return true;
        }
    }
    
    return false;
}

Symbol* SymbolTable::lookup(const std::string& name) {
    int scopeId = currentScopeId_;
    
    while (scopeId >= 0) {
        for (auto& scope : scopes_) {
            if (scope.id == scopeId) {
                auto it = scope.symbols.find(name);
                if (it != scope.symbols.end()) {
                    return &(it->second);
                }
                scopeId = scope.parentId;
                break;
            }
        }
    }
    
    return nullptr;
}

Symbol* SymbolTable::lookupLocal(const std::string& name) {
    for (auto& scope : scopes_) {
        if (scope.id == currentScopeId_) {
            auto it = scope.symbols.find(name);
            if (it != scope.symbols.end()) {
                return &(it->second);
            }
            break;
        }
    }
    return nullptr;
}

std::vector<Symbol> SymbolTable::getAllSymbols() const {
    std::vector<Symbol> result;
    for (const auto& scope : scopes_) {
        for (const auto& pair : scope.symbols) {
            result.push_back(pair.second);
        }
    }
    return result;
}

void SymbolTable::print(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════════════════╗\n";
    out << "║                              符 号 表                                    ║\n";
    out << "╠══════════════════════════════════════════════════════════════════════════╣\n";
    out << "║  名称     │  类型  │  种类  │  作用域  │  地址  │  大小  ║\n";
    out << "╠══════════════════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& scope : scopes_) {
        for (const auto& pair : scope.symbols) {
            const Symbol& sym = pair.second;
            out << "║ " << std::setw(9) << std::left << sym.name 
                << " │ " << std::setw(6) << dataTypeToString(sym.type)
                << " │ " << std::setw(6) << symbolKindToString(sym.kind)
                << " │ " << std::setw(8) << sym.scope
                << " │ " << std::setw(6) << sym.address
                << " │ " << std::setw(6) << sym.size << " ║\n";
        }
    }
    
    out << "╚══════════════════════════════════════════════════════════════════════════╝\n\n";
}

void SymbolTable::clear() {
    scopes_.clear();
    scopes_.push_back(Scope(0, -1));
    currentScopeId_ = 0;
    nextScopeId_ = 1;
    nextAddress_ = 0;
}

} // namespace Compiler
