/**
 * @file compiler.cpp
 * @brief 编译器门面类实现
 */

#include "../include/compiler.h"

namespace Compiler {

CompilerFacade::CompilerFacade() 
    : lexerDone_(false), parserDone_(false), codeGenDone_(false) {
    parser_.setLexer(&lexer_);
    codeGen_.setSymbolTable(&symbolTable_);
}

void CompilerFacade::loadSource(const std::string& source) {
    reset();
    source_ = source;
    lexer_.setSource(source);
}

bool CompilerFacade::loadFromFile(const std::string& filename) {
    reset();
    if (!lexer_.loadFromFile(filename)) {
        return false;
    }
    
    // 读取文件内容到source_
    std::ifstream file(filename);
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        source_ = buffer.str();
        file.close();
    }
    
    return true;
}

void CompilerFacade::reset() {
    source_.clear();
    lexerDone_ = false;
    parserDone_ = false;
    codeGenDone_ = false;
    symbolTable_.clear();
    codeGen_.clear();
}

bool CompilerFacade::runLexicalAnalysis() {
    lexerDone_ = false;
    parserDone_ = false;
    codeGenDone_ = false;
    
    if (!lexer_.analyze()) {
        return false;
    }
    
    lexerDone_ = true;
    buildSymbolTable();
    return true;
}

void CompilerFacade::buildSymbolTable() {
    symbolTable_.clear();
    
    const auto& tokens = lexer_.getTokens();
    for (const auto& token : tokens) {
        if (token.type == TokenType::IDENTIFIER) {
            // 尝试插入，如果已存在则忽略
            symbolTable_.insert(token.value, SymbolKind::VARIABLE, DataType::INT);
        }
    }
}

bool CompilerFacade::runSyntaxAnalysis() {
    if (!lexerDone_) {
        if (!runLexicalAnalysis()) {
            return false;
        }
    }
    
    parserDone_ = false;
    codeGenDone_ = false;
    
    if (!parser_.parse()) {
        return false;
    }
    
    parserDone_ = true;
    return true;
}

bool CompilerFacade::runCodeGeneration() {
    if (!parserDone_) {
        if (!runSyntaxAnalysis()) {
            return false;
        }
    }
    
    codeGenDone_ = false;
    
    // 优先使用AST生成代码，如果失败则使用Token序列
    auto ast = parser_.getAST();
    if (ast) {
        if (!codeGen_.generate(ast)) {
            // 尝试使用Token序列方式
            const auto& tokens = lexer_.getTokens();
            if (!codeGen_.generateFromTokens(tokens)) {
                return false;
            }
        }
    }
    else {
        // 使用Token序列方式
        const auto& tokens = lexer_.getTokens();
        if (!codeGen_.generateFromTokens(tokens)) {
            return false;
        }
    }
    
    codeGen_.optimize();
    codeGenDone_ = true;
    return true;
}

bool CompilerFacade::compile() {
    return runLexicalAnalysis() && runSyntaxAnalysis() && runCodeGeneration();
}

std::vector<CompileError> CompilerFacade::getAllErrors() const {
    std::vector<CompileError> errors;
    
    const auto& lexErrors = lexer_.getErrors();
    errors.insert(errors.end(), lexErrors.begin(), lexErrors.end());
    
    const auto& parseErrors = parser_.getErrors();
    errors.insert(errors.end(), parseErrors.begin(), parseErrors.end());
    
    const auto& codeGenErrors = codeGen_.getErrors();
    errors.insert(errors.end(), codeGenErrors.begin(), codeGenErrors.end());
    
    return errors;
}

bool CompilerFacade::hasAnyErrors() const {
    return hasLexerErrors() || hasParserErrors() || hasCodeGenErrors();
}

void CompilerFacade::printLexerResult(std::ostream& out) const {
    lexer_.printTokens(out);
}

void CompilerFacade::printParserResult(std::ostream& out) const {
    parser_.printFirstSets(out);
    parser_.printFollowSets(out);
    parser_.printParseTable(out);
    parser_.printParseProcess(out);
    parser_.printAST(out);
}

void CompilerFacade::printSymbolTable(std::ostream& out) const {
    symbolTable_.print(out);
}

void CompilerFacade::printIntermediateCode(std::ostream& out) const {
    codeGen_.printQuadruples(out);
}

void CompilerFacade::printAllResults(std::ostream& out) const {
    out << "\n";
    out << "╔════════════════════════════════════════════════════════════════════════════╗\n";
    out << "║                           编 译 结 果 汇 总                               ║\n";
    out << "╚════════════════════════════════════════════════════════════════════════════╝\n";
    
    if (lexerDone_) {
        printLexerResult(out);
        printSymbolTable(out);
    }
    
    if (parserDone_) {
        printParserResult(out);
    }
    
    if (codeGenDone_) {
        printIntermediateCode(out);
    }
    
    printErrors(out);
}

void CompilerFacade::printErrors(std::ostream& out) const {
    auto errors = getAllErrors();
    
    if (errors.empty()) {
        out << "\n✓ 编译成功，无错误\n\n";
        return;
    }
    
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                        错 误 列 表                           ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& error : errors) {
        out << "║ " << error.toString() << "\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n";
    out << "\n✗ 编译失败，共 " << errors.size() << " 个错误\n\n";
}

} // namespace Compiler
