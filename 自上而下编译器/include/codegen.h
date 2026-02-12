/**
 * @file codegen.h
 * @brief 中间代码生成器
 */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "common.h"
#include "parser.h"
#include "symbol_table.h"

namespace Compiler {

/**
 * @brief 中间代码生成器
 * 
 * 采用四元式作为中间代码表示形式
 * 支持：
 * - 算术表达式
 * - 赋值语句
 * - if-else条件语句
 * - while循环语句
 * - 嵌套结构
 */
class CodeGenerator {
public:
    CodeGenerator();
    ~CodeGenerator() = default;
    
    /**
     * @brief 设置符号表
     */
    void setSymbolTable(SymbolTable* symTable) { symbolTable_ = symTable; }
    
    /**
     * @brief 从AST生成中间代码
     */
    bool generate(ASTNodePtr ast);
    
    /**
     * @brief 从Token序列直接生成中间代码（用于向后兼容）
     */
    bool generateFromTokens(const std::vector<Token>& tokens);
    
    /**
     * @brief 获取生成的四元式
     */
    const std::vector<Quadruple>& getQuadruples() const { return quads_; }
    
    /**
     * @brief 获取错误列表
     */
    const std::vector<CompileError>& getErrors() const { return errors_; }
    
    /**
     * @brief 打印四元式
     */
    void printQuadruples(std::ostream& out = std::cout) const;
    
    /**
     * @brief 打印优化后的四元式
     */
    void printOptimizedCode(std::ostream& out = std::cout) const;
    
    /**
     * @brief 简单的代码优化
     */
    void optimize();
    
    bool hasErrors() const { return !errors_.empty(); }
    
    /**
     * @brief 清空
     */
    void clear();

private:
    SymbolTable* symbolTable_;
    std::vector<Quadruple> quads_;
    std::vector<CompileError> errors_;
    
    int tempCount_;      // 临时变量计数器
    int labelCount_;     // 标签计数器
    
    // 用于回填的跳转指令链表
    std::vector<int> trueList_;   // 真出口
    std::vector<int> falseList_;  // 假出口
    std::vector<int> nextList_;   // 下一条指令
    
    // 循环控制栈
    struct LoopInfo {
        int beginLabel;       // 循环开始位置
        std::vector<int> breakList;   // break语句待回填列表
        std::vector<int> continueList; // continue语句待回填列表
    };
    std::stack<LoopInfo> loopStack_;
    
    // 生成新的临时变量名
    std::string newTemp();
    
    // 生成新的标签
    int newLabel();
    
    // 生成四元式
    int emit(QuadOp op, const std::string& arg1, const std::string& arg2, 
             const std::string& result);
    
    // 回填跳转地址
    void backpatch(const std::vector<int>& list, int target);
    
    // 合并链表
    std::vector<int> merge(const std::vector<int>& list1, const std::vector<int>& list2);
    
    // 获取下一条指令地址
    int nextQuad() const { return static_cast<int>(quads_.size()); }
    
    // AST遍历生成代码
    void genProgram(ASTNodePtr node);
    void genBlock(ASTNodePtr node);
    void genStmts(ASTNodePtr node);
    void genStmt(ASTNodePtr node);
    void genAssign(ASTNodePtr node);
    void genIf(ASTNodePtr node);
    void genWhile(ASTNodePtr node);
    
    // 表达式求值，返回存储结果的临时变量/变量名
    std::string genExpr(ASTNodePtr node);
    std::string genTerm(ASTNodePtr node);
    std::string genFactor(ASTNodePtr node);
    
    // 条件表达式，设置trueList和falseList
    void genCondition(ASTNodePtr node);
    
    // 从Token序列生成代码的辅助函数
    void genFromTokens(const std::vector<Token>& tokens);
    
    void addError(const std::string& msg, int line = 0);
    
    // 常量折叠优化
    bool isConstant(const std::string& s);
    int getConstValue(const std::string& s);
    std::string foldConstants(QuadOp op, const std::string& a, const std::string& b);
};

} // namespace Compiler

#endif // CODEGEN_H
