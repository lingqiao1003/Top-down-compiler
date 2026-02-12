/**
 * @file lexer.h
 * @brief 词法分析器头文件
 */

#ifndef LEXER_H
#define LEXER_H

#include "common.h"

namespace Compiler {

/**
 * @brief 词法分析器类
 */
class Lexer {
public:
    Lexer();
    ~Lexer() = default;
    
    /**
     * @brief 设置源代码
     * @param source 源代码字符串
     */
    void setSource(const std::string& source);
    
    /**
     * @brief 从文件加载源代码
     * @param filename 文件路径
     * @return 是否成功
     */
    bool loadFromFile(const std::string& filename);
    
    /**
     * @brief 执行词法分析
     * @return 分析是否成功
     */
    bool analyze();
    
    /**
     * @brief 获取所有Token
     */
    const std::vector<Token>& getTokens() const { return tokens_; }
    
    /**
     * @brief 获取下一个Token
     */
    Token getNextToken();
    
    /**
     * @brief 查看下一个Token（不移动指针）
     */
    Token peek() const;
    
    /**
     * @brief 查看第n个Token（不移动指针）
     */
    Token peek(int n) const;
    
    /**
     * @brief 获取当前位置
     */
    size_t getPosition() const { return currentTokenIndex_; }
    
    /**
     * @brief 设置当前位置
     */
    void setPosition(size_t pos) { currentTokenIndex_ = pos; }
    
    /**
     * @brief 重置Token读取位置
     */
    void reset() { currentTokenIndex_ = 0; }
    
    /**
     * @brief 获取错误列表
     */
    const std::vector<CompileError>& getErrors() const { return errors_; }
    
    /**
     * @brief 打印Token列表
     */
    void printTokens(std::ostream& out = std::cout) const;
    
    /**
     * @brief 是否分析成功
     */
    bool hasErrors() const { return !errors_.empty(); }

private:
    std::string source_;
    size_t pos_;
    int line_;
    int column_;
    std::vector<Token> tokens_;
    std::vector<CompileError> errors_;
    size_t currentTokenIndex_;
    
    // 关键字表
    static const std::map<std::string, TokenType> keywords_;
    
    // 辅助函数
    char currentChar() const;
    char peekChar(int offset = 1) const;
    void advance();
    void skipWhitespace();
    void skipComment();
    
    Token scanIdentifierOrKeyword();
    Token scanNumber();
    Token scanString();
    Token scanOperator();
    
    void addError(const std::string& msg);
    void addToken(TokenType type, const std::string& value);
};

} // namespace Compiler

#endif // LEXER_H
