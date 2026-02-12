/**
 * @file codegen.cpp
 * @brief 中间代码生成器实现
 * 
 * 采用四元式作为中间代码表示，使用回填技术处理跳转地址
 */

#include "../include/codegen.h"
#include <iomanip>
#include <cstdlib>

namespace Compiler {

CodeGenerator::CodeGenerator() 
    : symbolTable_(nullptr), tempCount_(0), labelCount_(0) {}

void CodeGenerator::clear() {
    quads_.clear();
    errors_.clear();
    tempCount_ = 0;
    labelCount_ = 0;
    trueList_.clear();
    falseList_.clear();
    nextList_.clear();
    while (!loopStack_.empty()) loopStack_.pop();
}

std::string CodeGenerator::newTemp() {
    return "T" + std::to_string(tempCount_++);
}

int CodeGenerator::newLabel() {
    return labelCount_++;
}

int CodeGenerator::emit(QuadOp op, const std::string& arg1, 
                        const std::string& arg2, const std::string& result) {
    int addr = static_cast<int>(quads_.size());
    quads_.push_back(Quadruple(op, arg1, arg2, result, addr));
    return addr;
}

void CodeGenerator::backpatch(const std::vector<int>& list, int target) {
    for (int addr : list) {
        if (addr >= 0 && addr < static_cast<int>(quads_.size())) {
            quads_[addr].result = std::to_string(target);
        }
    }
}

std::vector<int> CodeGenerator::merge(const std::vector<int>& list1, 
                                      const std::vector<int>& list2) {
    std::vector<int> result = list1;
    result.insert(result.end(), list2.begin(), list2.end());
    return result;
}

bool CodeGenerator::isConstant(const std::string& s) {
    if (s.empty()) return false;
    size_t start = 0;
    if (s[0] == '-') start = 1;
    for (size_t i = start; i < s.size(); i++) {
        if (!isdigit(s[i])) return false;
    }
    return start < s.size();
}

int CodeGenerator::getConstValue(const std::string& s) {
    return std::atoi(s.c_str());
}

std::string CodeGenerator::foldConstants(QuadOp op, const std::string& a, 
                                         const std::string& b) {
    if (!isConstant(a) || !isConstant(b)) return "";
    
    int va = getConstValue(a);
    int vb = getConstValue(b);
    int result;
    
    switch (op) {
        case QuadOp::ADD: result = va + vb; break;
        case QuadOp::SUB: result = va - vb; break;
        case QuadOp::MUL: result = va * vb; break;
        case QuadOp::DIV: 
            if (vb == 0) return "";
            result = va / vb; 
            break;
        case QuadOp::MOD:
            if (vb == 0) return "";
            result = va % vb;
            break;
        default: return "";
    }
    
    return std::to_string(result);
}

// ==================== AST遍历生成代码 ====================

bool CodeGenerator::generate(ASTNodePtr ast) {
    clear();
    
    if (!ast) {
        addError("空的语法树");
        return false;
    }
    
    genProgram(ast);
    
    return errors_.empty();
}

void CodeGenerator::genProgram(ASTNodePtr node) {
    if (!node) return;
    
    for (const auto& child : node->children) {
        if (child->type == "Block") {
            genBlock(child);
        }
    }
}

void CodeGenerator::genBlock(ASTNodePtr node) {
    if (!node) return;
    
    for (const auto& child : node->children) {
        if (child->type == "Stmts") {
            genStmts(child);
        }
    }
}

void CodeGenerator::genStmts(ASTNodePtr node) {
    if (!node) return;
    
    for (const auto& child : node->children) {
        genStmt(child);
    }
}

void CodeGenerator::genStmt(ASTNodePtr node) {
    if (!node) return;
    
    if (node->type == "AssignStmt") {
        genAssign(node);
    }
    else if (node->type == "IfStmt") {
        genIf(node);
    }
    else if (node->type == "WhileStmt") {
        genWhile(node);
    }
    else if (node->type == "Block") {
        genBlock(node);
    }
    else {
        // 递归处理子节点
        for (const auto& child : node->children) {
            genStmt(child);
        }
    }
}

void CodeGenerator::genAssign(ASTNodePtr node) {
    if (!node || node->children.size() < 2) return;
    
    // 获取左值（标识符）
    std::string id;
    ASTNodePtr exprNode;
    
    for (const auto& child : node->children) {
        if (child->type == "Identifier") {
            id = child->value;
        }
        else if (child->type == "Expr") {
            exprNode = child;
        }
    }
    
    if (id.empty() || !exprNode) {
        addError("无效的赋值语句");
        return;
    }
    
    // 计算右值表达式
    std::string result = genExpr(exprNode);
    
    // 生成赋值四元式
    emit(QuadOp::ASSIGN, result, "_", id);
}

std::string CodeGenerator::genExpr(ASTNodePtr node) {
    if (!node) return "";
    
    // 如果是单个子节点，递归处理
    if (node->children.size() == 1) {
        ASTNodePtr child = node->children[0];
        
        if (child->type == "BinaryOp") {
            // 二元运算
            if (child->children.size() >= 2) {
                std::string left = genExpr(child->children[0]);
                std::string right = genExpr(child->children[1]);
                
                QuadOp op;
                if (child->value == "+") op = QuadOp::ADD;
                else if (child->value == "-") op = QuadOp::SUB;
                else if (child->value == "*") op = QuadOp::MUL;
                else if (child->value == "/") op = QuadOp::DIV;
                else {
                    addError("未知运算符: " + child->value);
                    return left;
                }
                
                // 尝试常量折叠
                std::string folded = foldConstants(op, left, right);
                if (!folded.empty()) {
                    return folded;
                }
                
                std::string temp = newTemp();
                emit(op, left, right, temp);
                return temp;
            }
        }
        else if (child->type == "Identifier") {
            return child->value;
        }
        else if (child->type == "Number") {
            return child->value;
        }
        else if (child->type == "Expr") {
            return genExpr(child);
        }
        else {
            // 递归处理
            return genExpr(child);
        }
    }
    
    // 处理其他情况
    for (const auto& child : node->children) {
        if (child->type == "Identifier") {
            return child->value;
        }
        else if (child->type == "Number") {
            return child->value;
        }
    }
    
    return "";
}

void CodeGenerator::genCondition(ASTNodePtr node) {
    if (!node) return;
    
    trueList_.clear();
    falseList_.clear();
    
    for (const auto& child : node->children) {
        if (child->type == "Relop") {
            // 关系运算
            if (child->children.size() >= 2) {
                std::string left = genExpr(child->children[0]);
                std::string right = genExpr(child->children[1]);
                
                QuadOp op;
                if (child->value == "<") op = QuadOp::JLT;
                else if (child->value == "<=") op = QuadOp::JLE;
                else if (child->value == ">") op = QuadOp::JGT;
                else if (child->value == ">=") op = QuadOp::JGE;
                else if (child->value == "==") op = QuadOp::JEQ;
                else if (child->value == "!=") op = QuadOp::JNE;
                else {
                    addError("未知关系运算符: " + child->value);
                    return;
                }
                
                // 生成条件跳转：如果条件为真，跳转到真出口
                int trueJump = emit(op, left, right, "");
                trueList_.push_back(trueJump);
                
                // 生成无条件跳转：跳转到假出口
                int falseJump = emit(QuadOp::JMP, "_", "_", "");
                falseList_.push_back(falseJump);
                
                return;
            }
        }
        else if (child->type == "Expr") {
            // 可能只是一个表达式，非零为真
            std::string val = genExpr(child);
            
            // 生成条件跳转：val != 0 则为真
            int trueJump = emit(QuadOp::JNE, val, "0", "");
            trueList_.push_back(trueJump);
            
            int falseJump = emit(QuadOp::JMP, "_", "_", "");
            falseList_.push_back(falseJump);
            
            return;
        }
    }
}

void CodeGenerator::genIf(ASTNodePtr node) {
    if (!node) return;
    
    ASTNodePtr condNode = nullptr;
    ASTNodePtr thenNode = nullptr;
    ASTNodePtr elseNode = nullptr;
    
    for (const auto& child : node->children) {
        if (child->type == "Condition") {
            condNode = child;
        }
        else if (child->type == "Then") {
            thenNode = child;
        }
        else if (child->type == "Else") {
            elseNode = child;
        }
    }
    
    if (!condNode) {
        addError("if语句缺少条件");
        return;
    }
    
    // 生成条件代码
    genCondition(condNode);
    
    // 保存trueList和falseList
    std::vector<int> condTrueList = trueList_;
    std::vector<int> condFalseList = falseList_;
    
    // 回填trueList到then分支开始位置
    backpatch(condTrueList, nextQuad());
    
    // 生成then分支代码
    if (thenNode && !thenNode->children.empty()) {
        genStmt(thenNode->children[0]);
    }
    
    if (elseNode && !elseNode->children.empty()) {
        // 有else分支
        // then分支结束后跳过else分支
        int skipElse = emit(QuadOp::JMP, "_", "_", "");
        
        // 回填falseList到else分支开始位置
        backpatch(condFalseList, nextQuad());
        
        // 生成else分支代码
        genStmt(elseNode->children[0]);
        
        // 回填skipElse到else分支结束位置
        backpatch({skipElse}, nextQuad());
    }
    else {
        // 没有else分支
        // 回填falseList到if语句结束位置
        backpatch(condFalseList, nextQuad());
    }
}

void CodeGenerator::genWhile(ASTNodePtr node) {
    if (!node) return;
    
    ASTNodePtr condNode = nullptr;
    ASTNodePtr bodyNode = nullptr;
    
    for (const auto& child : node->children) {
        if (child->type == "Condition") {
            condNode = child;
        }
        else if (child->type == "Body") {
            bodyNode = child;
        }
    }
    
    if (!condNode) {
        addError("while语句缺少条件");
        return;
    }
    
    // 记录循环开始位置
    int beginAddr = nextQuad();
    
    // 入循环栈
    LoopInfo loopInfo;
    loopInfo.beginLabel = beginAddr;
    loopStack_.push(loopInfo);
    
    // 生成条件代码
    genCondition(condNode);
    
    std::vector<int> condTrueList = trueList_;
    std::vector<int> condFalseList = falseList_;
    
    // 回填trueList到循环体开始位置
    backpatch(condTrueList, nextQuad());
    
    // 生成循环体代码
    if (bodyNode && !bodyNode->children.empty()) {
        genStmt(bodyNode->children[0]);
    }
    
    // 生成跳回循环开始的跳转
    emit(QuadOp::JMP, "_", "_", std::to_string(beginAddr));
    
    // 回填falseList到循环结束位置
    backpatch(condFalseList, nextQuad());
    
    // 回填break语句
    if (!loopStack_.empty()) {
        backpatch(loopStack_.top().breakList, nextQuad());
    }
    
    // 出循环栈
    loopStack_.pop();
}

// ==================== 从Token序列直接生成代码（向后兼容） ====================

bool CodeGenerator::generateFromTokens(const std::vector<Token>& tokens) {
    clear();
    
    if (tokens.empty()) {
        addError("空的Token序列");
        return false;
    }
    
    genFromTokens(tokens);
    
    return errors_.empty();
}

void CodeGenerator::genFromTokens(const std::vector<Token>& tokens) {
    std::stack<std::string> numStack;
    std::stack<char> opStack;
    
    // 用于回填的结构
    struct BackpatchInfo {
        int addr;          // 需要回填的四元式地址
        int type;          // 1: if的{结束, 2: if的单语句结束, -1: while的{结束, -2: while的单语句结束
        int loopStart;     // while循环的开始地址
    };
    std::stack<BackpatchInfo> bpStack;
    
    auto evalOp = [&]() {
        if (numStack.size() < 2 || opStack.empty()) return;
        
        std::string b = numStack.top(); numStack.pop();
        std::string a = numStack.top(); numStack.pop();
        char c = opStack.top(); opStack.pop();
        
        QuadOp quadOp;
        switch (c) {
            case '+': quadOp = QuadOp::ADD; break;
            case '-': quadOp = QuadOp::SUB; break;
            case '*': quadOp = QuadOp::MUL; break;
            case '/': quadOp = QuadOp::DIV; break;
            default: return;
        }
        
        // 常量折叠
        std::string folded = foldConstants(quadOp, a, b);
        if (!folded.empty()) {
            numStack.push(folded);
            return;
        }
        
        std::string temp = newTemp();
        emit(quadOp, a, b, temp);
        numStack.push(temp);
    };
    
    std::map<char, int> precedence = {
        {'+', 1}, {'-', 1}, {'*', 2}, {'/', 2}
    };
    
    for (size_t i = 0; i < tokens.size(); i++) {
        const Token& tok = tokens[i];
        
        // 处理赋值语句: ID = expr ;
        if (tok.type == TokenType::OP_ASSIGN && i > 0 && 
            tokens[i-1].type == TokenType::IDENTIFIER) {
            
            std::string id = tokens[i-1].value;
            size_t j = i + 1;
            
            // 解析表达式直到分号
            while (j < tokens.size() && tokens[j].type != TokenType::SEMICOLON) {
                const Token& t = tokens[j];
                
                if (t.type == TokenType::OP_PLUS || t.type == TokenType::OP_MINUS ||
                    t.type == TokenType::OP_MULTIPLY || t.type == TokenType::OP_DIVIDE) {
                    char op = t.value[0];
                    while (!opStack.empty() && precedence[opStack.top()] >= precedence[op]) {
                        evalOp();
                    }
                    opStack.push(op);
                }
                else if (t.type == TokenType::IDENTIFIER || 
                         t.type == TokenType::INTEGER_LITERAL ||
                         t.type == TokenType::FLOAT_LITERAL) {
                    numStack.push(t.value);
                }
                else if (t.type == TokenType::LPAREN) {
                    opStack.push('(');
                }
                else if (t.type == TokenType::RPAREN) {
                    while (!opStack.empty() && opStack.top() != '(') {
                        evalOp();
                    }
                    if (!opStack.empty()) opStack.pop();
                }
                j++;
            }
            
            while (!opStack.empty()) {
                evalOp();
            }
            
            if (!numStack.empty()) {
                std::string result = numStack.top();
                numStack.pop();
                emit(QuadOp::ASSIGN, result, "_", id);
            }
            
            // 处理回填
            while (!bpStack.empty() && abs(bpStack.top().type) == 2) {
                BackpatchInfo bp = bpStack.top();
                bpStack.pop();
                
                if (bp.type < 0) {
                    // while循环：跳回循环开始
                    emit(QuadOp::JMP, "_", "_", std::to_string(bp.loopStart));
                }
                
                // 回填假跳转地址
                quads_[bp.addr].result = std::to_string(nextQuad());
                
                // 检查else
                if (j + 1 < tokens.size() && tokens[j + 1].type == TokenType::KEYWORD_ELSE) {
                    // 有else分支
                    int skipElse = emit(QuadOp::JMP, "_", "_", "");
                    int newType = (j + 2 < tokens.size() && tokens[j + 2].type == TokenType::LBRACE) ? 1 : 2;
                    bpStack.push({skipElse, newType, -1});
                }
            }
            
            i = j;
        }
        // 处理if语句
        else if (tok.type == TokenType::KEYWORD_IF) {
            size_t j = i + 1;
            
            // 跳过左括号
            if (tokens[j].type == TokenType::LPAREN) j++;
            
            // 解析条件左操作数
            while (j < tokens.size() && 
                   tokens[j].type != TokenType::OP_LT && tokens[j].type != TokenType::OP_LE &&
                   tokens[j].type != TokenType::OP_GT && tokens[j].type != TokenType::OP_GE &&
                   tokens[j].type != TokenType::OP_EQ && tokens[j].type != TokenType::OP_NE) {
                const Token& t = tokens[j];
                
                if (t.type == TokenType::OP_PLUS || t.type == TokenType::OP_MINUS ||
                    t.type == TokenType::OP_MULTIPLY || t.type == TokenType::OP_DIVIDE) {
                    char op = t.value[0];
                    while (!opStack.empty() && opStack.top() != '(' && 
                           precedence[opStack.top()] >= precedence[op]) {
                        evalOp();
                    }
                    opStack.push(op);
                }
                else if (t.type == TokenType::IDENTIFIER || 
                         t.type == TokenType::INTEGER_LITERAL) {
                    numStack.push(t.value);
                }
                else if (t.type == TokenType::LPAREN) {
                    opStack.push('(');
                }
                else if (t.type == TokenType::RPAREN) {
                    while (!opStack.empty() && opStack.top() != '(') {
                        evalOp();
                    }
                    if (!opStack.empty()) opStack.pop();
                }
                j++;
            }
            
            while (!opStack.empty() && opStack.top() != '(') {
                evalOp();
            }
            
            std::string left = numStack.empty() ? "" : numStack.top();
            if (!numStack.empty()) numStack.pop();
            
            // 获取关系运算符
            QuadOp relOp = QuadOp::JLT;
            if (j < tokens.size()) {
                if (tokens[j].value == "<") relOp = QuadOp::JLT;
                else if (tokens[j].value == "<=") relOp = QuadOp::JLE;
                else if (tokens[j].value == ">") relOp = QuadOp::JGT;
                else if (tokens[j].value == ">=") relOp = QuadOp::JGE;
                else if (tokens[j].value == "==") relOp = QuadOp::JEQ;
                else if (tokens[j].value == "!=") relOp = QuadOp::JNE;
                j++;
            }
            
            // 解析条件右操作数
            while (j < tokens.size() && tokens[j].type != TokenType::RPAREN) {
                const Token& t = tokens[j];
                
                if (t.type == TokenType::OP_PLUS || t.type == TokenType::OP_MINUS ||
                    t.type == TokenType::OP_MULTIPLY || t.type == TokenType::OP_DIVIDE) {
                    char op = t.value[0];
                    while (!opStack.empty() && opStack.top() != '(' && 
                           precedence[opStack.top()] >= precedence[op]) {
                        evalOp();
                    }
                    opStack.push(op);
                }
                else if (t.type == TokenType::IDENTIFIER || 
                         t.type == TokenType::INTEGER_LITERAL) {
                    numStack.push(t.value);
                }
                j++;
            }
            
            while (!opStack.empty() && opStack.top() != '(') {
                evalOp();
            }
            
            std::string right = numStack.empty() ? "" : numStack.top();
            if (!numStack.empty()) numStack.pop();
            
            // 生成条件跳转
            emit(relOp, left, right, std::to_string(nextQuad() + 2));
            int falseJump = emit(QuadOp::JMP, "_", "_", "");
            
            // 跳过右括号
            while (j < tokens.size() && tokens[j].type == TokenType::RPAREN) j++;
            
            // 确定分支类型
            int branchType = (j < tokens.size() && tokens[j].type == TokenType::LBRACE) ? 1 : 2;
            bpStack.push({falseJump, branchType, -1});
            
            i = j - 1;
        }
        // 处理while语句
        else if (tok.type == TokenType::KEYWORD_WHILE) {
            int loopStart = nextQuad();
            size_t j = i + 1;
            
            // 跳过左括号
            if (tokens[j].type == TokenType::LPAREN) j++;
            
            // 解析条件左操作数
            while (j < tokens.size() && 
                   tokens[j].type != TokenType::OP_LT && tokens[j].type != TokenType::OP_LE &&
                   tokens[j].type != TokenType::OP_GT && tokens[j].type != TokenType::OP_GE &&
                   tokens[j].type != TokenType::OP_EQ && tokens[j].type != TokenType::OP_NE) {
                const Token& t = tokens[j];
                
                if (t.type == TokenType::OP_PLUS || t.type == TokenType::OP_MINUS ||
                    t.type == TokenType::OP_MULTIPLY || t.type == TokenType::OP_DIVIDE) {
                    char op = t.value[0];
                    while (!opStack.empty() && opStack.top() != '(' && 
                           precedence[opStack.top()] >= precedence[op]) {
                        evalOp();
                    }
                    opStack.push(op);
                }
                else if (t.type == TokenType::IDENTIFIER || 
                         t.type == TokenType::INTEGER_LITERAL) {
                    numStack.push(t.value);
                }
                else if (t.type == TokenType::LPAREN) {
                    opStack.push('(');
                }
                else if (t.type == TokenType::RPAREN) {
                    while (!opStack.empty() && opStack.top() != '(') {
                        evalOp();
                    }
                    if (!opStack.empty()) opStack.pop();
                }
                j++;
            }
            
            while (!opStack.empty() && opStack.top() != '(') {
                evalOp();
            }
            
            std::string left = numStack.empty() ? "" : numStack.top();
            if (!numStack.empty()) numStack.pop();
            
            // 获取关系运算符
            QuadOp relOp = QuadOp::JLT;
            if (j < tokens.size()) {
                if (tokens[j].value == "<") relOp = QuadOp::JLT;
                else if (tokens[j].value == "<=") relOp = QuadOp::JLE;
                else if (tokens[j].value == ">") relOp = QuadOp::JGT;
                else if (tokens[j].value == ">=") relOp = QuadOp::JGE;
                else if (tokens[j].value == "==") relOp = QuadOp::JEQ;
                else if (tokens[j].value == "!=") relOp = QuadOp::JNE;
                j++;
            }
            
            // 解析条件右操作数
            while (j < tokens.size() && tokens[j].type != TokenType::RPAREN) {
                const Token& t = tokens[j];
                
                if (t.type == TokenType::OP_PLUS || t.type == TokenType::OP_MINUS ||
                    t.type == TokenType::OP_MULTIPLY || t.type == TokenType::OP_DIVIDE) {
                    char op = t.value[0];
                    while (!opStack.empty() && opStack.top() != '(' && 
                           precedence[opStack.top()] >= precedence[op]) {
                        evalOp();
                    }
                    opStack.push(op);
                }
                else if (t.type == TokenType::IDENTIFIER || 
                         t.type == TokenType::INTEGER_LITERAL) {
                    numStack.push(t.value);
                }
                j++;
            }
            
            while (!opStack.empty() && opStack.top() != '(') {
                evalOp();
            }
            
            std::string right = numStack.empty() ? "" : numStack.top();
            if (!numStack.empty()) numStack.pop();
            
            // 生成条件跳转
            emit(relOp, left, right, std::to_string(nextQuad() + 2));
            int falseJump = emit(QuadOp::JMP, "_", "_", "");
            
            // 跳过右括号
            while (j < tokens.size() && tokens[j].type == TokenType::RPAREN) j++;
            
            // 确定分支类型
            int branchType = (j < tokens.size() && tokens[j].type == TokenType::LBRACE) ? -1 : -2;
            bpStack.push({falseJump, branchType, loopStart});
            
            i = j - 1;
        }
        // 处理右花括号
        else if (tok.type == TokenType::RBRACE) {
            while (!bpStack.empty() && abs(bpStack.top().type) == 1) {
                BackpatchInfo bp = bpStack.top();
                bpStack.pop();
                
                if (bp.type < 0) {
                    // while循环：跳回循环开始
                    emit(QuadOp::JMP, "_", "_", std::to_string(bp.loopStart));
                }
                
                // 回填假跳转地址
                int targetAddr = nextQuad();
                
                // 检查else
                if (i + 1 < tokens.size() && tokens[i + 1].type == TokenType::KEYWORD_ELSE) {
                    // 有else分支
                    int skipElse = emit(QuadOp::JMP, "_", "_", "");
                    targetAddr = nextQuad();
                    quads_[bp.addr].result = std::to_string(targetAddr);
                    
                    int newType = (i + 2 < tokens.size() && tokens[i + 2].type == TokenType::LBRACE) ? 1 : 2;
                    bpStack.push({skipElse, newType, -1});
                }
                else {
                    quads_[bp.addr].result = std::to_string(targetAddr);
                }
                
                break;
            }
        }
    }
}

void CodeGenerator::optimize() {
    // 简单的窥孔优化
    for (size_t i = 0; i < quads_.size(); i++) {
        // 优化连续赋值
        if (quads_[i].op == QuadOp::ASSIGN && i + 1 < quads_.size() &&
            quads_[i + 1].op == QuadOp::ASSIGN) {
            // T0 = a, b = T0 -> b = a
            if (quads_[i].result == quads_[i + 1].arg1 &&
                quads_[i].result[0] == 'T') {
                quads_[i + 1].arg1 = quads_[i].arg1;
                quads_[i].op = QuadOp::NOP;
            }
        }
    }
}

void CodeGenerator::addError(const std::string& msg, int line) {
    errors_.push_back(CompileError(ErrorType::SEMANTIC_ERROR, msg, line));
}

void CodeGenerator::printQuadruples(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════════════════╗\n";
    out << "║                           中间代码（四元式）                             ║\n";
    out << "╠══════════════════════════════════════════════════════════════════════════╣\n";
    out << "║  序号  │    操作    │   参数1    │   参数2    │   结果     ║\n";
    out << "╠══════════════════════════════════════════════════════════════════════════╣\n";
    
    for (size_t i = 0; i < quads_.size(); i++) {
        const Quadruple& q = quads_[i];
        if (q.op == QuadOp::NOP) continue;
        
        out << "║ [" << std::setw(3) << i << "] │ "
            << std::setw(10) << std::left << Quadruple::opToString(q.op) << " │ "
            << std::setw(10) << q.arg1 << " │ "
            << std::setw(10) << q.arg2 << " │ "
            << std::setw(10) << q.result << " ║\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════════════════╝\n\n";
    
    // 统计信息
    int arithCount = 0, assignCount = 0, jumpCount = 0;
    for (const auto& q : quads_) {
        if (q.op == QuadOp::NOP) continue;
        if (q.op == QuadOp::ADD || q.op == QuadOp::SUB ||
            q.op == QuadOp::MUL || q.op == QuadOp::DIV) arithCount++;
        else if (q.op == QuadOp::ASSIGN) assignCount++;
        else jumpCount++;
    }
    
    out << "统计信息:\n";
    out << "  - 算术运算: " << arithCount << " 条\n";
    out << "  - 赋值语句: " << assignCount << " 条\n";
    out << "  - 跳转语句: " << jumpCount << " 条\n";
    out << "  - 总计: " << quads_.size() << " 条四元式\n";
    out << "  - 使用临时变量: " << tempCount_ << " 个\n\n";
}

void CodeGenerator::printOptimizedCode(std::ostream& out) const {
    out << "\n优化后的中间代码:\n";
    printQuadruples(out);
}

} // namespace Compiler
