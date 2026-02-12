/**
 * @file common.h
 * @brief 公共类型定义和常量
 * @author 黎凤
 * @version 2.0
 */

#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>
#include <map>
#include <set>
#include <stack>
#include <queue>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <memory>

namespace Compiler {

// ==================== 词法分析相关 ====================

/**
 * @brief Token类型枚举
 */
enum class TokenType {
    // 关键字
    KEYWORD_IF = 1,
    KEYWORD_ELSE,
    KEYWORD_WHILE,
    KEYWORD_DO,
    KEYWORD_FOR,
    KEYWORD_BREAK,
    KEYWORD_CONTINUE,
    KEYWORD_RETURN,
    KEYWORD_INT,
    KEYWORD_FLOAT,
    KEYWORD_VOID,
    
    // 标识符和字面量
    IDENTIFIER = 50,
    INTEGER_LITERAL,
    FLOAT_LITERAL,
    STRING_LITERAL,
    
    // 运算符
    OP_PLUS = 100,       // +
    OP_MINUS,            // -
    OP_MULTIPLY,         // *
    OP_DIVIDE,           // /
    OP_MOD,              // %
    OP_ASSIGN,           // =
    OP_EQ,               // ==
    OP_NE,               // !=
    OP_LT,               // <
    OP_LE,               // <=
    OP_GT,               // >
    OP_GE,               // >=
    OP_AND,              // &&
    OP_OR,               // ||
    OP_NOT,              // !
    OP_PLUS_ASSIGN,      // +=
    OP_MINUS_ASSIGN,     // -=
    OP_INC,              // ++
    OP_DEC,              // --
    
    // 分隔符
    LPAREN = 150,        // (
    RPAREN,              // )
    LBRACE,              // {
    RBRACE,              // }
    LBRACKET,            // [
    RBRACKET,            // ]
    SEMICOLON,           // ;
    COMMA,               // ,
    
    // 特殊标记
    END_OF_FILE = 200,
    UNKNOWN,
    ERROR
};

/**
 * @brief Token结构体
 */
struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
    
    Token() : type(TokenType::UNKNOWN), line(0), column(0) {}
    Token(TokenType t, const std::string& v, int l, int c) 
        : type(t), value(v), line(l), column(c) {}
    
    std::string toString() const;
    static std::string typeToString(TokenType type);
};

// ==================== 符号表相关 ====================

/**
 * @brief 符号类型
 */
enum class SymbolKind {
    VARIABLE,
    CONSTANT,
    FUNCTION,
    PARAMETER,
    ARRAY
};

/**
 * @brief 数据类型
 */
enum class DataType {
    INT,
    FLOAT,
    VOID,
    UNKNOWN
};

/**
 * @brief 符号表条目
 */
struct Symbol {
    std::string name;
    SymbolKind kind;
    DataType type;
    int address;
    int size;
    int scope;
    int arraySize;  // 数组大小，非数组为0
    
    Symbol() : kind(SymbolKind::VARIABLE), type(DataType::INT), 
               address(0), size(4), scope(0), arraySize(0) {}
};

// ==================== 中间代码相关 ====================

/**
 * @brief 四元式操作类型
 */
enum class QuadOp {
    // 算术运算
    ADD,        // +
    SUB,        // -
    MUL,        // *
    DIV,        // /
    MOD,        // %
    NEG,        // 取负
    
    // 赋值
    ASSIGN,     // =
    
    // 关系运算（用于条件跳转）
    JLT,        // <
    JLE,        // <=
    JGT,        // >
    JGE,        // >=
    JEQ,        // ==
    JNE,        // !=
    
    // 跳转
    JMP,        // 无条件跳转
    JMPF,       // 假跳转
    JMPT,       // 真跳转
    
    // 函数调用
    CALL,
    PARAM,
    RET,
    
    // 数组操作
    ARRAY_LOAD,   // 数组取值 t = a[i]
    ARRAY_STORE,  // 数组赋值 a[i] = t
    
    // 标签
    LABEL,
    
    // 空操作
    NOP
};

/**
 * @brief 四元式结构
 */
struct Quadruple {
    QuadOp op;
    std::string arg1;
    std::string arg2;
    std::string result;
    int label;  // 行号标签
    
    Quadruple() : op(QuadOp::NOP), label(-1) {}
    Quadruple(QuadOp o, const std::string& a1, const std::string& a2, 
              const std::string& r, int l = -1)
        : op(o), arg1(a1), arg2(a2), result(r), label(l) {}
    
    std::string toString() const;
    static std::string opToString(QuadOp op);
};

// ==================== 错误处理相关 ====================

/**
 * @brief 编译错误类型
 */
enum class ErrorType {
    LEXICAL_ERROR,
    SYNTAX_ERROR,
    SEMANTIC_ERROR,
    WARNING
};

/**
 * @brief 编译错误
 */
struct CompileError {
    ErrorType type;
    std::string message;
    int line;
    int column;
    
    CompileError(ErrorType t, const std::string& msg, int l = 0, int c = 0)
        : type(t), message(msg), line(l), column(c) {}
    
    std::string toString() const;
};

// ==================== 工具函数 ====================

std::string dataTypeToString(DataType type);
DataType stringToDataType(const std::string& str);
std::string symbolKindToString(SymbolKind kind);

} // namespace Compiler

#endif // COMMON_H
