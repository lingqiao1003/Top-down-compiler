/**
 * @file lexer.cpp
 * @brief 词法分析器实现
 */

#include "../include/lexer.h"

namespace Compiler {

// 关键字表
const std::map<std::string, TokenType> Lexer::keywords_ = {
    {"if", TokenType::KEYWORD_IF},
    {"else", TokenType::KEYWORD_ELSE},
    {"while", TokenType::KEYWORD_WHILE},
    {"do", TokenType::KEYWORD_DO},
    {"for", TokenType::KEYWORD_FOR},
    {"break", TokenType::KEYWORD_BREAK},
    {"continue", TokenType::KEYWORD_CONTINUE},
    {"return", TokenType::KEYWORD_RETURN},
    {"int", TokenType::KEYWORD_INT},
    {"float", TokenType::KEYWORD_FLOAT},
    {"void", TokenType::KEYWORD_VOID}
};

Lexer::Lexer() : pos_(0), line_(1), column_(1), currentTokenIndex_(0) {}

void Lexer::setSource(const std::string& source) {
    source_ = source;
    pos_ = 0;
    line_ = 1;
    column_ = 1;
    tokens_.clear();
    errors_.clear();
    currentTokenIndex_ = 0;
}

bool Lexer::loadFromFile(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        errors_.push_back(CompileError(ErrorType::LEXICAL_ERROR, 
            "无法打开文件: " + filename));
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    setSource(buffer.str());
    file.close();
    return true;
}

char Lexer::currentChar() const {
    if (pos_ >= source_.size()) return '\0';
    return source_[pos_];
}

char Lexer::peekChar(int offset) const {
    size_t newPos = pos_ + offset;
    if (newPos >= source_.size()) return '\0';
    return source_[newPos];
}

void Lexer::advance() {
    if (pos_ < source_.size()) {
        if (source_[pos_] == '\n') {
            line_++;
            column_ = 1;
        } else {
            column_++;
        }
        pos_++;
    }
}

void Lexer::skipWhitespace() {
    while (pos_ < source_.size()) {
        char c = currentChar();
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            advance();
        } else {
            break;
        }
    }
}

void Lexer::skipComment() {
    // 单行注释 //
    if (currentChar() == '/' && peekChar() == '/') {
        while (currentChar() != '\n' && currentChar() != '\0') {
            advance();
        }
    }
    // 多行注释 /* */
    else if (currentChar() == '/' && peekChar() == '*') {
        advance(); // skip /
        advance(); // skip *
        while (!(currentChar() == '*' && peekChar() == '/') && currentChar() != '\0') {
            advance();
        }
        if (currentChar() != '\0') {
            advance(); // skip *
            advance(); // skip /
        } else {
            addError("未闭合的多行注释");
        }
    }
}

Token Lexer::scanIdentifierOrKeyword() {
    int startLine = line_;
    int startCol = column_;
    std::string value;
    
    while (isalnum(currentChar()) || currentChar() == '_') {
        value += currentChar();
        advance();
    }
    
    // 检查是否为关键字
    auto it = keywords_.find(value);
    if (it != keywords_.end()) {
        return Token(it->second, value, startLine, startCol);
    }
    
    return Token(TokenType::IDENTIFIER, value, startLine, startCol);
}

Token Lexer::scanNumber() {
    int startLine = line_;
    int startCol = column_;
    std::string value;
    bool isFloat = false;
    
    // 整数部分
    while (isdigit(currentChar())) {
        value += currentChar();
        advance();
    }
    
    // 小数部分
    if (currentChar() == '.' && isdigit(peekChar())) {
        isFloat = true;
        value += currentChar();
        advance();
        while (isdigit(currentChar())) {
            value += currentChar();
            advance();
        }
    }
    
    // 检查是否有非法字符
    if (isalpha(currentChar()) || currentChar() == '_') {
        while (isalnum(currentChar()) || currentChar() == '_') {
            value += currentChar();
            advance();
        }
        addError("非法的数字格式: " + value);
        return Token(TokenType::ERROR, value, startLine, startCol);
    }
    
    return Token(isFloat ? TokenType::FLOAT_LITERAL : TokenType::INTEGER_LITERAL, 
                 value, startLine, startCol);
}

Token Lexer::scanString() {
    int startLine = line_;
    int startCol = column_;
    std::string value;
    
    advance(); // skip opening quote
    
    while (currentChar() != '"' && currentChar() != '\0') {
        if (currentChar() == '\\') {
            advance();
            switch (currentChar()) {
                case 'n': value += '\n'; break;
                case 't': value += '\t'; break;
                case 'r': value += '\r'; break;
                case '\\': value += '\\'; break;
                case '"': value += '"'; break;
                default: value += currentChar();
            }
        } else {
            value += currentChar();
        }
        advance();
    }
    
    if (currentChar() == '"') {
        advance(); // skip closing quote
    } else {
        addError("未闭合的字符串");
        return Token(TokenType::ERROR, value, startLine, startCol);
    }
    
    return Token(TokenType::STRING_LITERAL, value, startLine, startCol);
}

Token Lexer::scanOperator() {
    int startLine = line_;
    int startCol = column_;
    char c = currentChar();
    char next = peekChar();
    
    // 双字符运算符
    if (c == '=' && next == '=') {
        advance(); advance();
        return Token(TokenType::OP_EQ, "==", startLine, startCol);
    }
    if (c == '!' && next == '=') {
        advance(); advance();
        return Token(TokenType::OP_NE, "!=", startLine, startCol);
    }
    if (c == '<' && next == '=') {
        advance(); advance();
        return Token(TokenType::OP_LE, "<=", startLine, startCol);
    }
    if (c == '>' && next == '=') {
        advance(); advance();
        return Token(TokenType::OP_GE, ">=", startLine, startCol);
    }
    if (c == '&' && next == '&') {
        advance(); advance();
        return Token(TokenType::OP_AND, "&&", startLine, startCol);
    }
    if (c == '|' && next == '|') {
        advance(); advance();
        return Token(TokenType::OP_OR, "||", startLine, startCol);
    }
    if (c == '+' && next == '+') {
        advance(); advance();
        return Token(TokenType::OP_INC, "++", startLine, startCol);
    }
    if (c == '-' && next == '-') {
        advance(); advance();
        return Token(TokenType::OP_DEC, "--", startLine, startCol);
    }
    if (c == '+' && next == '=') {
        advance(); advance();
        return Token(TokenType::OP_PLUS_ASSIGN, "+=", startLine, startCol);
    }
    if (c == '-' && next == '=') {
        advance(); advance();
        return Token(TokenType::OP_MINUS_ASSIGN, "-=", startLine, startCol);
    }
    
    // 单字符运算符和分隔符
    advance();
    std::string value(1, c);
    
    switch (c) {
        case '+': return Token(TokenType::OP_PLUS, value, startLine, startCol);
        case '-': return Token(TokenType::OP_MINUS, value, startLine, startCol);
        case '*': return Token(TokenType::OP_MULTIPLY, value, startLine, startCol);
        case '/': return Token(TokenType::OP_DIVIDE, value, startLine, startCol);
        case '%': return Token(TokenType::OP_MOD, value, startLine, startCol);
        case '=': return Token(TokenType::OP_ASSIGN, value, startLine, startCol);
        case '<': return Token(TokenType::OP_LT, value, startLine, startCol);
        case '>': return Token(TokenType::OP_GT, value, startLine, startCol);
        case '!': return Token(TokenType::OP_NOT, value, startLine, startCol);
        case '(': return Token(TokenType::LPAREN, value, startLine, startCol);
        case ')': return Token(TokenType::RPAREN, value, startLine, startCol);
        case '{': return Token(TokenType::LBRACE, value, startLine, startCol);
        case '}': return Token(TokenType::RBRACE, value, startLine, startCol);
        case '[': return Token(TokenType::LBRACKET, value, startLine, startCol);
        case ']': return Token(TokenType::RBRACKET, value, startLine, startCol);
        case ';': return Token(TokenType::SEMICOLON, value, startLine, startCol);
        case ',': return Token(TokenType::COMMA, value, startLine, startCol);
        default:
            addError("未知字符: " + value);
            return Token(TokenType::ERROR, value, startLine, startCol);
    }
}

void Lexer::addError(const std::string& msg) {
    errors_.push_back(CompileError(ErrorType::LEXICAL_ERROR, msg, line_, column_));
}

void Lexer::addToken(TokenType type, const std::string& value) {
    tokens_.push_back(Token(type, value, line_, column_));
}

bool Lexer::analyze() {
    tokens_.clear();
    errors_.clear();
    pos_ = 0;
    line_ = 1;
    column_ = 1;
    currentTokenIndex_ = 0;
    
    while (pos_ < source_.size()) {
        skipWhitespace();
        
        if (pos_ >= source_.size()) break;
        
        // 跳过注释
        if (currentChar() == '/') {
            if (peekChar() == '/' || peekChar() == '*') {
                skipComment();
                continue;
            }
        }
        
        char c = currentChar();
        
        if (isalpha(c) || c == '_') {
            // 标识符或关键字
            tokens_.push_back(scanIdentifierOrKeyword());
        }
        else if (isdigit(c)) {
            // 数字
            tokens_.push_back(scanNumber());
        }
        else if (c == '"') {
            // 字符串
            tokens_.push_back(scanString());
        }
        else {
            // 运算符或分隔符
            tokens_.push_back(scanOperator());
        }
    }
    
    // 添加EOF标记
    tokens_.push_back(Token(TokenType::END_OF_FILE, "", line_, column_));
    
    return errors_.empty();
}

Token Lexer::getNextToken() {
    if (currentTokenIndex_ < tokens_.size()) {
        return tokens_[currentTokenIndex_++];
    }
    return Token(TokenType::END_OF_FILE, "", line_, column_);
}

Token Lexer::peek() const {
    if (currentTokenIndex_ < tokens_.size()) {
        return tokens_[currentTokenIndex_];
    }
    return Token(TokenType::END_OF_FILE, "", line_, column_);
}

Token Lexer::peek(int n) const {
    size_t idx = currentTokenIndex_ + n;
    if (idx < tokens_.size()) {
        return tokens_[idx];
    }
    return Token(TokenType::END_OF_FILE, "", line_, column_);
}

void Lexer::printTokens(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                      词法分析结果                            ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    out << "║  序号  │   类型   │     值      │   行   │   列   ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    int idx = 0;
    for (const auto& token : tokens_) {
        if (token.type == TokenType::END_OF_FILE) continue;
        
        out << "║ " << std::setw(5) << idx++ << " │ "
            << std::setw(8) << Token::typeToString(token.type) << " │ "
            << std::setw(11) << token.value << " │ "
            << std::setw(6) << token.line << " │ "
            << std::setw(6) << token.column << " ║\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n\n";
    
    // 统计信息
    int keywords = 0, identifiers = 0, numbers = 0, operators = 0, delimiters = 0;
    for (const auto& token : tokens_) {
        if (static_cast<int>(token.type) >= 1 && static_cast<int>(token.type) <= 11) keywords++;
        else if (token.type == TokenType::IDENTIFIER) identifiers++;
        else if (token.type == TokenType::INTEGER_LITERAL || token.type == TokenType::FLOAT_LITERAL) numbers++;
        else if (static_cast<int>(token.type) >= 100 && static_cast<int>(token.type) < 150) operators++;
        else if (static_cast<int>(token.type) >= 150 && static_cast<int>(token.type) < 200) delimiters++;
    }
    
    out << "统计信息:\n";
    out << "  - 关键字: " << keywords << " 个\n";
    out << "  - 标识符: " << identifiers << " 个\n";
    out << "  - 数字常量: " << numbers << " 个\n";
    out << "  - 运算符: " << operators << " 个\n";
    out << "  - 分隔符: " << delimiters << " 个\n";
    out << "  - 总计: " << tokens_.size() - 1 << " 个Token\n\n";
}

} // namespace Compiler
