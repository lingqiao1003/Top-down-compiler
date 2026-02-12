/**
 * @file common.cpp
 * @brief 公共函数实现
 */

#include "../include/common.h"

namespace Compiler {

// ==================== Token 实现 ====================

std::string Token::toString() const {
    std::ostringstream oss;
    oss << "Token(" << typeToString(type) << ", \"" << value << "\", line " << line << ", col " << column << ")";
    return oss.str();
}

std::string Token::typeToString(TokenType type) {
    switch (type) {
        // 关键字
        case TokenType::KEYWORD_IF: return "IF";
        case TokenType::KEYWORD_ELSE: return "ELSE";
        case TokenType::KEYWORD_WHILE: return "WHILE";
        case TokenType::KEYWORD_DO: return "DO";
        case TokenType::KEYWORD_FOR: return "FOR";
        case TokenType::KEYWORD_BREAK: return "BREAK";
        case TokenType::KEYWORD_CONTINUE: return "CONTINUE";
        case TokenType::KEYWORD_RETURN: return "RETURN";
        case TokenType::KEYWORD_INT: return "INT";
        case TokenType::KEYWORD_FLOAT: return "FLOAT";
        case TokenType::KEYWORD_VOID: return "VOID";
        
        // 标识符和字面量
        case TokenType::IDENTIFIER: return "ID";
        case TokenType::INTEGER_LITERAL: return "NUM";
        case TokenType::FLOAT_LITERAL: return "FLOAT_NUM";
        case TokenType::STRING_LITERAL: return "STRING";
        
        // 运算符
        case TokenType::OP_PLUS: return "+";
        case TokenType::OP_MINUS: return "-";
        case TokenType::OP_MULTIPLY: return "*";
        case TokenType::OP_DIVIDE: return "/";
        case TokenType::OP_MOD: return "%";
        case TokenType::OP_ASSIGN: return "=";
        case TokenType::OP_EQ: return "==";
        case TokenType::OP_NE: return "!=";
        case TokenType::OP_LT: return "<";
        case TokenType::OP_LE: return "<=";
        case TokenType::OP_GT: return ">";
        case TokenType::OP_GE: return ">=";
        case TokenType::OP_AND: return "&&";
        case TokenType::OP_OR: return "||";
        case TokenType::OP_NOT: return "!";
        case TokenType::OP_PLUS_ASSIGN: return "+=";
        case TokenType::OP_MINUS_ASSIGN: return "-=";
        case TokenType::OP_INC: return "++";
        case TokenType::OP_DEC: return "--";
        
        // 分隔符
        case TokenType::LPAREN: return "(";
        case TokenType::RPAREN: return ")";
        case TokenType::LBRACE: return "{";
        case TokenType::RBRACE: return "}";
        case TokenType::LBRACKET: return "[";
        case TokenType::RBRACKET: return "]";
        case TokenType::SEMICOLON: return ";";
        case TokenType::COMMA: return ",";
        
        // 特殊标记
        case TokenType::END_OF_FILE: return "EOF";
        case TokenType::UNKNOWN: return "UNKNOWN";
        case TokenType::ERROR: return "ERROR";
        
        default: return "UNKNOWN";
    }
}

// ==================== Quadruple 实现 ====================

std::string Quadruple::toString() const {
    std::ostringstream oss;
    oss << "(" << opToString(op) << ", " << arg1 << ", " << arg2 << ", " << result << ")";
    return oss.str();
}

std::string Quadruple::opToString(QuadOp op) {
    switch (op) {
        case QuadOp::ADD: return "+";
        case QuadOp::SUB: return "-";
        case QuadOp::MUL: return "*";
        case QuadOp::DIV: return "/";
        case QuadOp::MOD: return "%";
        case QuadOp::NEG: return "NEG";
        case QuadOp::ASSIGN: return "=";
        case QuadOp::JLT: return "j<";
        case QuadOp::JLE: return "j<=";
        case QuadOp::JGT: return "j>";
        case QuadOp::JGE: return "j>=";
        case QuadOp::JEQ: return "j==";
        case QuadOp::JNE: return "j!=";
        case QuadOp::JMP: return "j";
        case QuadOp::JMPF: return "jf";
        case QuadOp::JMPT: return "jt";
        case QuadOp::CALL: return "call";
        case QuadOp::PARAM: return "param";
        case QuadOp::RET: return "ret";
        case QuadOp::ARRAY_LOAD: return "[]=";
        case QuadOp::ARRAY_STORE: return "=[]";
        case QuadOp::LABEL: return "label";
        case QuadOp::NOP: return "nop";
        default: return "?";
    }
}

// ==================== CompileError 实现 ====================

std::string CompileError::toString() const {
    std::ostringstream oss;
    switch (type) {
        case ErrorType::LEXICAL_ERROR: oss << "[词法错误]"; break;
        case ErrorType::SYNTAX_ERROR: oss << "[语法错误]"; break;
        case ErrorType::SEMANTIC_ERROR: oss << "[语义错误]"; break;
        case ErrorType::WARNING: oss << "[警告]"; break;
    }
    if (line > 0) {
        oss << " 第" << line << "行";
        if (column > 0) {
            oss << ", 第" << column << "列";
        }
        oss << ":";
    }
    oss << " " << message;
    return oss.str();
}

// ==================== 工具函数实现 ====================

std::string dataTypeToString(DataType type) {
    switch (type) {
        case DataType::INT: return "int";
        case DataType::FLOAT: return "float";
        case DataType::VOID: return "void";
        default: return "unknown";
    }
}

DataType stringToDataType(const std::string& str) {
    if (str == "int") return DataType::INT;
    if (str == "float") return DataType::FLOAT;
    if (str == "void") return DataType::VOID;
    return DataType::UNKNOWN;
}

std::string symbolKindToString(SymbolKind kind) {
    switch (kind) {
        case SymbolKind::VARIABLE: return "变量";
        case SymbolKind::CONSTANT: return "常量";
        case SymbolKind::FUNCTION: return "函数";
        case SymbolKind::PARAMETER: return "参数";
        case SymbolKind::ARRAY: return "数组";
        default: return "未知";
    }
}

} // namespace Compiler
