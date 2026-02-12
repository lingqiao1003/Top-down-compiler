/**
 * @file compiler.h
 * @brief 编译器门面类 - 整合所有模块
 */

#ifndef COMPILER_H
#define COMPILER_H

#include "common.h"
#include "lexer.h"
#include "parser.h"
#include "symbol_table.h"
#include "codegen.h"

namespace Compiler {

/**
 * @brief 编译器主类
 * 
 * 整合词法分析、语法分析、符号表管理和中间代码生成
 */
class CompilerFacade {
public:
    CompilerFacade();
    ~CompilerFacade() = default;
    
    /**
     * @brief 加载源代码
     */
    void loadSource(const std::string& source);
    
    /**
     * @brief 从文件加载源代码
     */
    bool loadFromFile(const std::string& filename);
    
    /**
     * @brief 执行词法分析
     */
    bool runLexicalAnalysis();
    
    /**
     * @brief 执行语法分析
     */
    bool runSyntaxAnalysis();
    
    /**
     * @brief 生成中间代码
     */
    bool runCodeGeneration();
    
    /**
     * @brief 执行完整编译流程
     */
    bool compile();
    
    /**
     * @brief 重置编译器状态
     */
    void reset();
    
    // 获取各模块
    Lexer& getLexer() { return lexer_; }
    Parser& getParser() { return parser_; }
    SymbolTable& getSymbolTable() { return symbolTable_; }
    CodeGenerator& getCodeGen() { return codeGen_; }
    
    // 获取源代码
    const std::string& getSource() const { return source_; }
    
    // 获取所有错误
    std::vector<CompileError> getAllErrors() const;
    
    // 打印所有结果
    void printLexerResult(std::ostream& out = std::cout) const;
    void printParserResult(std::ostream& out = std::cout) const;
    void printSymbolTable(std::ostream& out = std::cout) const;
    void printIntermediateCode(std::ostream& out = std::cout) const;
    void printAllResults(std::ostream& out = std::cout) const;
    void printErrors(std::ostream& out = std::cout) const;
    
    // 编译状态
    bool hasLexerErrors() const { return lexer_.hasErrors(); }
    bool hasParserErrors() const { return parser_.hasErrors(); }
    bool hasCodeGenErrors() const { return codeGen_.hasErrors(); }
    bool hasAnyErrors() const;
    
    bool lexerCompleted() const { return lexerDone_; }
    bool parserCompleted() const { return parserDone_; }
    bool codeGenCompleted() const { return codeGenDone_; }

private:
    std::string source_;
    Lexer lexer_;
    Parser parser_;
    SymbolTable symbolTable_;
    CodeGenerator codeGen_;
    
    bool lexerDone_;
    bool parserDone_;
    bool codeGenDone_;
    
    // 构建符号表
    void buildSymbolTable();
};

} // namespace Compiler

#endif // COMPILER_H
