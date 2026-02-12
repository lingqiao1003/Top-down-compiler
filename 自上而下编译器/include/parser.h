/**
 * @file parser.h
 * @brief 语法分析器头文件 - 基于LL(1)分析
 */

#ifndef PARSER_H
#define PARSER_H

#include "common.h"
#include "lexer.h"

namespace Compiler {

// 语法分析树节点
struct ASTNode {
    std::string type;           // 节点类型
    std::string value;          // 节点值
    std::vector<std::shared_ptr<ASTNode>> children;
    int line;
    int column;
    
    ASTNode(const std::string& t, const std::string& v = "", int l = 0, int c = 0)
        : type(t), value(v), line(l), column(c) {}
    
    void addChild(std::shared_ptr<ASTNode> child) {
        if (child) children.push_back(child);
    }
    
    void print(std::ostream& out, int indent = 0) const;
};

using ASTNodePtr = std::shared_ptr<ASTNode>;

/**
 * @brief LL(1)语法分析器
 */
class Parser {
public:
    Parser();
    ~Parser() = default;
    
    /**
     * @brief 设置词法分析器
     */
    void setLexer(Lexer* lexer) { lexer_ = lexer; }
    
    /**
     * @brief 执行语法分析
     * @return 是否成功
     */
    bool parse();
    
    /**
     * @brief 获取AST根节点
     */
    ASTNodePtr getAST() const { return ast_; }
    
    /**
     * @brief 获取错误列表
     */
    const std::vector<CompileError>& getErrors() const { return errors_; }
    
    /**
     * @brief 打印First集合
     */
    void printFirstSets(std::ostream& out = std::cout) const;
    
    /**
     * @brief 打印Follow集合
     */
    void printFollowSets(std::ostream& out = std::cout) const;
    
    /**
     * @brief 打印分析表
     */
    void printParseTable(std::ostream& out = std::cout) const;
    
    /**
     * @brief 打印分析过程
     */
    void printParseProcess(std::ostream& out = std::cout) const;
    
    /**
     * @brief 打印AST
     */
    void printAST(std::ostream& out = std::cout) const;
    
    bool hasErrors() const { return !errors_.empty(); }

private:
    Lexer* lexer_;
    ASTNodePtr ast_;
    std::vector<CompileError> errors_;
    
    // 文法定义
    std::string startSymbol_;
    std::set<std::string> terminals_;
    std::set<std::string> nonTerminals_;
    std::map<std::string, std::vector<std::vector<std::string>>> grammar_;
    std::vector<std::pair<std::string, std::vector<std::string>>> rules_;
    
    // First和Follow集合
    std::map<std::string, std::set<std::string>> firstSets_;
    std::map<std::string, std::set<std::string>> followSets_;
    
    // LL(1)分析表
    std::map<std::pair<std::string, std::string>, std::vector<std::string>> parseTable_;
    
    // 分析过程记录
    std::vector<std::string> parseSteps_;
    
    // 初始化文法
    void initGrammar();
    
    // 计算First集合
    void computeFirstSets();
    void computeFirst(const std::string& symbol);
    std::set<std::string> getFirstOfSequence(const std::vector<std::string>& seq);
    
    // 计算Follow集合
    void computeFollowSets();
    
    // 构建分析表
    void buildParseTable();
    
    // LL(1)分析
    bool ll1Parse();
    
    // 递归下降分析（生成AST）
    ASTNodePtr parseProgram();
    ASTNodePtr parseBlock();
    ASTNodePtr parseStmts();
    ASTNodePtr parseStmt();
    ASTNodePtr parseIfStmt();
    ASTNodePtr parseWhileStmt();
    ASTNodePtr parseAssignStmt();
    ASTNodePtr parseExpr();
    ASTNodePtr parseTerm();
    ASTNodePtr parseFactor();
    ASTNodePtr parseCondition();
    ASTNodePtr parseRelop();
    
    // Token操作
    Token currentToken();
    bool match(TokenType type);
    bool match(const std::string& value);
    bool expect(TokenType type, const std::string& context = "");
    bool expect(const std::string& value, const std::string& context = "");
    
    void addError(const std::string& msg, int line = 0, int col = 0);
    std::string tokenToGrammarSymbol(const Token& token);
};

} // namespace Compiler

#endif // PARSER_H
