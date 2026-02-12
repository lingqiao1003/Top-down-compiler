/**
 * @file parser.cpp
 * @brief 语法分析器实现 - LL(1)分析 + 递归下降
 */

#include "../include/parser.h"

namespace Compiler {

// AST节点打印
void ASTNode::print(std::ostream& out, int indent) const {
    std::string prefix(indent * 2, ' ');
    out << prefix << type;
    if (!value.empty()) {
        out << ": " << value;
    }
    out << "\n";
    for (const auto& child : children) {
        child->print(out, indent + 1);
    }
}

Parser::Parser() : lexer_(nullptr), startSymbol_("program") {}

void Parser::initGrammar() {
    // 清空
    terminals_.clear();
    nonTerminals_.clear();
    grammar_.clear();
    rules_.clear();
    
    // 终结符集合
    terminals_ = {
        "{", "}", "=", "(", ")", "<", "<=", ">", ">=", "==", "!=",
        "+", "-", "*", "/", "ID", "NUM", ";", "else", "if", "while", "#"
    };
    
    // 非终结符集合
    nonTerminals_ = {
        "program", "block", "stmts", "stmt", "A", "bl", "B", "C", 
        "expr", "D", "E", "term", "F", "factor"
    };
    
    // 文法规则（已消除左递归）
    // program -> block
    grammar_["program"].push_back({"block"});
    rules_.push_back({"program", {"block"}});
    
    // block -> { stmts }
    grammar_["block"].push_back({"{", "stmts", "}"});
    rules_.push_back({"block", {"{", "stmts", "}"}});
    
    // stmts -> stmt stmts | ε
    grammar_["stmts"].push_back({"stmt", "stmts"});
    rules_.push_back({"stmts", {"stmt", "stmts"}});
    grammar_["stmts"].push_back({"$"});
    rules_.push_back({"stmts", {"$"}});
    
    // stmt -> ID = expr ; | if ( bl ) stmt A | while ( bl ) stmt | block
    grammar_["stmt"].push_back({"ID", "=", "expr", ";"});
    rules_.push_back({"stmt", {"ID", "=", "expr", ";"}});
    grammar_["stmt"].push_back({"if", "(", "bl", ")", "stmt", "A"});
    rules_.push_back({"stmt", {"if", "(", "bl", ")", "stmt", "A"}});
    grammar_["stmt"].push_back({"while", "(", "bl", ")", "stmt"});
    rules_.push_back({"stmt", {"while", "(", "bl", ")", "stmt"}});
    grammar_["stmt"].push_back({"block"});
    rules_.push_back({"stmt", {"block"}});
    
    // A -> ε | else stmt
    grammar_["A"].push_back({"$"});
    rules_.push_back({"A", {"$"}});
    grammar_["A"].push_back({"else", "stmt"});
    rules_.push_back({"A", {"else", "stmt"}});
    
    // bl -> expr B
    grammar_["bl"].push_back({"expr", "B"});
    rules_.push_back({"bl", {"expr", "B"}});
    
    // B -> < expr | <= expr | > expr | >= expr | == expr | != expr | ε
    grammar_["B"].push_back({"<", "expr"});
    rules_.push_back({"B", {"<", "expr"}});
    grammar_["B"].push_back({"<=", "expr"});
    rules_.push_back({"B", {"<=", "expr"}});
    grammar_["B"].push_back({">", "expr"});
    rules_.push_back({"B", {">", "expr"}});
    grammar_["B"].push_back({">=", "expr"});
    rules_.push_back({"B", {">=", "expr"}});
    grammar_["B"].push_back({"==", "expr"});
    rules_.push_back({"B", {"==", "expr"}});
    grammar_["B"].push_back({"!=", "expr"});
    rules_.push_back({"B", {"!=", "expr"}});
    grammar_["B"].push_back({"$"});
    rules_.push_back({"B", {"$"}});
    
    // C -> + | -
    grammar_["C"].push_back({"+"});
    rules_.push_back({"C", {"+"}});
    grammar_["C"].push_back({"-"});
    rules_.push_back({"C", {"-"}});
    
    // expr -> term D
    grammar_["expr"].push_back({"term", "D"});
    rules_.push_back({"expr", {"term", "D"}});
    
    // D -> C term D | ε
    grammar_["D"].push_back({"C", "term", "D"});
    rules_.push_back({"D", {"C", "term", "D"}});
    grammar_["D"].push_back({"$"});
    rules_.push_back({"D", {"$"}});
    
    // E -> * | /
    grammar_["E"].push_back({"*"});
    rules_.push_back({"E", {"*"}});
    grammar_["E"].push_back({"/"});
    rules_.push_back({"E", {"/"}});
    
    // term -> factor F
    grammar_["term"].push_back({"factor", "F"});
    rules_.push_back({"term", {"factor", "F"}});
    
    // F -> E factor F | ε
    grammar_["F"].push_back({"E", "factor", "F"});
    rules_.push_back({"F", {"E", "factor", "F"}});
    grammar_["F"].push_back({"$"});
    rules_.push_back({"F", {"$"}});
    
    // factor -> ( expr ) | ID | NUM
    grammar_["factor"].push_back({"(", "expr", ")"});
    rules_.push_back({"factor", {"(", "expr", ")"}});
    grammar_["factor"].push_back({"ID"});
    rules_.push_back({"factor", {"ID"}});
    grammar_["factor"].push_back({"NUM"});
    rules_.push_back({"factor", {"NUM"}});
}

void Parser::computeFirst(const std::string& symbol) {
    if (terminals_.count(symbol)) {
        firstSets_[symbol].insert(symbol);
        return;
    }
    
    if (!grammar_.count(symbol)) return;
    
    for (const auto& production : grammar_[symbol]) {
        if (production.empty()) continue;
        
        if (production[0] == "$") {
            firstSets_[symbol].insert("$");
        }
        else if (terminals_.count(production[0])) {
            firstSets_[symbol].insert(production[0]);
        }
        else {
            // 对于非终结符序列Y1Y2...Yk
            size_t i = 0;
            bool allHaveEpsilon = true;
            
            while (i < production.size() && allHaveEpsilon) {
                const std::string& Yi = production[i];
                
                // 递归计算First(Yi)
                if (firstSets_[Yi].empty() && nonTerminals_.count(Yi)) {
                    computeFirst(Yi);
                }
                
                // 添加First(Yi) - {ε}到First(symbol)
                for (const auto& f : firstSets_[Yi]) {
                    if (f != "$") {
                        firstSets_[symbol].insert(f);
                    }
                }
                
                // 检查Yi是否能推出ε
                if (!firstSets_[Yi].count("$")) {
                    allHaveEpsilon = false;
                }
                i++;
            }
            
            // 如果Y1...Yk都能推出ε，则ε也在First(symbol)中
            if (allHaveEpsilon) {
                firstSets_[symbol].insert("$");
            }
        }
    }
}

void Parser::computeFirstSets() {
    firstSets_.clear();
    
    // 终结符的First集就是它本身
    for (const auto& t : terminals_) {
        firstSets_[t].insert(t);
    }
    
    // 计算所有非终结符的First集
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& nt : nonTerminals_) {
            size_t sizeBefore = firstSets_[nt].size();
            computeFirst(nt);
            if (firstSets_[nt].size() != sizeBefore) {
                changed = true;
            }
        }
    }
}

std::set<std::string> Parser::getFirstOfSequence(const std::vector<std::string>& seq) {
    std::set<std::string> result;
    
    if (seq.empty() || (seq.size() == 1 && seq[0] == "$")) {
        result.insert("$");
        return result;
    }
    
    bool allHaveEpsilon = true;
    for (size_t i = 0; i < seq.size() && allHaveEpsilon; i++) {
        const std::string& symbol = seq[i];
        
        if (symbol == "$") continue;
        
        for (const auto& f : firstSets_[symbol]) {
            if (f != "$") {
                result.insert(f);
            }
        }
        
        if (!firstSets_[symbol].count("$")) {
            allHaveEpsilon = false;
        }
    }
    
    if (allHaveEpsilon) {
        result.insert("$");
    }
    
    return result;
}

void Parser::computeFollowSets() {
    followSets_.clear();
    
    // 将#加入开始符号的Follow集
    followSets_[startSymbol_].insert("#");
    
    bool changed = true;
    while (changed) {
        changed = false;
        
        for (const auto& rule : rules_) {
            const std::string& A = rule.first;
            const std::vector<std::string>& production = rule.second;
            
            if (production[0] == "$") continue;
            
            // 收集Follow(A)
            std::set<std::string> trailer = followSets_[A];
            
            // 从右向左遍历产生式
            for (int i = production.size() - 1; i >= 0; i--) {
                const std::string& B = production[i];
                
                if (nonTerminals_.count(B)) {
                    // 将trailer加入Follow(B)
                    for (const auto& f : trailer) {
                        if (!followSets_[B].count(f)) {
                            followSets_[B].insert(f);
                            changed = true;
                        }
                    }
                    
                    // 如果B能推出ε，保持trailer并添加First(B)-{ε}
                    if (firstSets_[B].count("$")) {
                        for (const auto& f : firstSets_[B]) {
                            if (f != "$") {
                                trailer.insert(f);
                            }
                        }
                    } else {
                        // 否则，trailer = First(B)
                        trailer.clear();
                        for (const auto& f : firstSets_[B]) {
                            trailer.insert(f);
                        }
                    }
                } else {
                    // 终结符：trailer = {B}
                    trailer.clear();
                    trailer.insert(B);
                }
            }
        }
    }
}

void Parser::buildParseTable() {
    parseTable_.clear();
    
    for (const auto& rule : rules_) {
        const std::string& A = rule.first;
        const std::vector<std::string>& production = rule.second;
        
        std::set<std::string> firstAlpha = getFirstOfSequence(production);
        
        // 对于First(α)中的每个终结符a，将A->α加入M[A,a]
        for (const auto& a : firstAlpha) {
            if (a != "$") {
                parseTable_[{A, a}] = production;
            }
        }
        
        // 如果ε在First(α)中，对于Follow(A)中的每个b，将A->α加入M[A,b]
        if (firstAlpha.count("$")) {
            for (const auto& b : followSets_[A]) {
                parseTable_[{A, b}] = production;
            }
        }
    }
}

std::string Parser::tokenToGrammarSymbol(const Token& token) {
    switch (token.type) {
        case TokenType::IDENTIFIER: return "ID";
        case TokenType::INTEGER_LITERAL:
        case TokenType::FLOAT_LITERAL: return "NUM";
        case TokenType::KEYWORD_IF: return "if";
        case TokenType::KEYWORD_ELSE: return "else";
        case TokenType::KEYWORD_WHILE: return "while";
        case TokenType::END_OF_FILE: return "#";
        default: return token.value;
    }
}

bool Parser::ll1Parse() {
    parseSteps_.clear();
    lexer_->reset();
    
    std::vector<std::string> stack;
    stack.push_back("#");
    stack.push_back(startSymbol_);
    
    Token token = lexer_->getNextToken();
    std::string a = tokenToGrammarSymbol(token);
    
    while (!stack.empty()) {
        std::string X = stack.back();
        
        // 记录分析步骤
        std::stringstream ss;
        ss << "栈: ";
        for (const auto& s : stack) ss << s << " ";
        ss << " | 输入: " << a;
        parseSteps_.push_back(ss.str());
        
        if (terminals_.count(X) || X == "#") {
            if (X == a) {
                stack.pop_back();
                if (a != "#") {
                    token = lexer_->getNextToken();
                    a = tokenToGrammarSymbol(token);
                }
            } else {
                addError("语法错误: 期望 '" + X + "', 得到 '" + a + "'", 
                         token.line, token.column);
                return false;
            }
        } else if (parseTable_.count({X, a})) {
            stack.pop_back();
            std::vector<std::string> production = parseTable_[{X, a}];
            
            // 记录使用的产生式
            std::stringstream prodStr;
            prodStr << X << " -> ";
            for (const auto& s : production) prodStr << s << " ";
            parseSteps_.back() += " | 使用: " + prodStr.str();
            
            if (production[0] != "$") {
                for (int i = production.size() - 1; i >= 0; i--) {
                    stack.push_back(production[i]);
                }
            }
        } else {
            addError("语法错误: 无法处理 '" + X + "' 和 '" + a + "'", 
                     token.line, token.column);
            return false;
        }
    }
    
    return true;
}

Token Parser::currentToken() {
    return lexer_->peek();
}

bool Parser::match(TokenType type) {
    if (currentToken().type == type) {
        lexer_->getNextToken();
        return true;
    }
    return false;
}

bool Parser::match(const std::string& value) {
    if (currentToken().value == value) {
        lexer_->getNextToken();
        return true;
    }
    return false;
}

bool Parser::expect(TokenType type, const std::string& context) {
    if (match(type)) return true;
    addError("期望 " + Token::typeToString(type) + 
             (context.empty() ? "" : " 在 " + context), 
             currentToken().line, currentToken().column);
    return false;
}

bool Parser::expect(const std::string& value, const std::string& context) {
    if (match(value)) return true;
    addError("期望 '" + value + "'" + 
             (context.empty() ? "" : " 在 " + context),
             currentToken().line, currentToken().column);
    return false;
}

// 递归下降解析器 - 生成AST
ASTNodePtr Parser::parseProgram() {
    auto node = std::make_shared<ASTNode>("Program");
    node->addChild(parseBlock());
    return node;
}

ASTNodePtr Parser::parseBlock() {
    auto node = std::make_shared<ASTNode>("Block");
    
    if (!expect(TokenType::LBRACE, "block开始")) return node;
    
    node->addChild(parseStmts());
    
    if (!expect(TokenType::RBRACE, "block结束")) return node;
    
    return node;
}

ASTNodePtr Parser::parseStmts() {
    auto node = std::make_shared<ASTNode>("Stmts");
    
    // 检查是否还有语句
    while (currentToken().type != TokenType::RBRACE && 
           currentToken().type != TokenType::END_OF_FILE) {
        node->addChild(parseStmt());
    }
    
    return node;
}

ASTNodePtr Parser::parseStmt() {
    Token token = currentToken();
    
    if (token.type == TokenType::KEYWORD_IF) {
        return parseIfStmt();
    }
    else if (token.type == TokenType::KEYWORD_WHILE) {
        return parseWhileStmt();
    }
    else if (token.type == TokenType::LBRACE) {
        return parseBlock();
    }
    else if (token.type == TokenType::IDENTIFIER) {
        return parseAssignStmt();
    }
    else {
        addError("未知语句类型", token.line, token.column);
        lexer_->getNextToken(); // 跳过错误的token
        return nullptr;
    }
}

ASTNodePtr Parser::parseIfStmt() {
    auto node = std::make_shared<ASTNode>("IfStmt");
    
    expect(TokenType::KEYWORD_IF, "if语句");
    expect(TokenType::LPAREN, "if条件");
    
    node->addChild(parseCondition());
    
    expect(TokenType::RPAREN, "if条件");
    
    auto thenNode = std::make_shared<ASTNode>("Then");
    thenNode->addChild(parseStmt());
    node->addChild(thenNode);
    
    // 检查else分支
    if (currentToken().type == TokenType::KEYWORD_ELSE) {
        lexer_->getNextToken();
        auto elseNode = std::make_shared<ASTNode>("Else");
        elseNode->addChild(parseStmt());
        node->addChild(elseNode);
    }
    
    return node;
}

ASTNodePtr Parser::parseWhileStmt() {
    auto node = std::make_shared<ASTNode>("WhileStmt");
    
    expect(TokenType::KEYWORD_WHILE, "while语句");
    expect(TokenType::LPAREN, "while条件");
    
    node->addChild(parseCondition());
    
    expect(TokenType::RPAREN, "while条件");
    
    auto bodyNode = std::make_shared<ASTNode>("Body");
    bodyNode->addChild(parseStmt());
    node->addChild(bodyNode);
    
    return node;
}

ASTNodePtr Parser::parseAssignStmt() {
    auto node = std::make_shared<ASTNode>("AssignStmt");
    
    Token idToken = currentToken();
    auto idNode = std::make_shared<ASTNode>("Identifier", idToken.value, 
                                            idToken.line, idToken.column);
    node->addChild(idNode);
    
    expect(TokenType::IDENTIFIER, "赋值语句左值");
    expect(TokenType::OP_ASSIGN, "赋值语句");
    
    node->addChild(parseExpr());
    
    expect(TokenType::SEMICOLON, "语句结束");
    
    return node;
}

ASTNodePtr Parser::parseExpr() {
    auto node = std::make_shared<ASTNode>("Expr");
    auto left = parseTerm();
    
    while (currentToken().type == TokenType::OP_PLUS || 
           currentToken().type == TokenType::OP_MINUS) {
        Token opToken = currentToken();
        lexer_->getNextToken();
        
        auto opNode = std::make_shared<ASTNode>("BinaryOp", opToken.value);
        opNode->addChild(left);
        opNode->addChild(parseTerm());
        left = opNode;
    }
    
    node->addChild(left);
    return node;
}

ASTNodePtr Parser::parseTerm() {
    auto left = parseFactor();
    
    while (currentToken().type == TokenType::OP_MULTIPLY || 
           currentToken().type == TokenType::OP_DIVIDE) {
        Token opToken = currentToken();
        lexer_->getNextToken();
        
        auto opNode = std::make_shared<ASTNode>("BinaryOp", opToken.value);
        opNode->addChild(left);
        opNode->addChild(parseFactor());
        left = opNode;
    }
    
    return left;
}

ASTNodePtr Parser::parseFactor() {
    Token token = currentToken();
    
    if (token.type == TokenType::LPAREN) {
        lexer_->getNextToken();
        auto node = parseExpr();
        expect(TokenType::RPAREN, "括号表达式");
        return node;
    }
    else if (token.type == TokenType::IDENTIFIER) {
        lexer_->getNextToken();
        return std::make_shared<ASTNode>("Identifier", token.value, 
                                         token.line, token.column);
    }
    else if (token.type == TokenType::INTEGER_LITERAL || 
             token.type == TokenType::FLOAT_LITERAL) {
        lexer_->getNextToken();
        return std::make_shared<ASTNode>("Number", token.value, 
                                         token.line, token.column);
    }
    else {
        addError("期望表达式", token.line, token.column);
        lexer_->getNextToken();
        return std::make_shared<ASTNode>("Error");
    }
}

ASTNodePtr Parser::parseCondition() {
    auto node = std::make_shared<ASTNode>("Condition");
    
    auto left = parseExpr();
    
    Token opToken = currentToken();
    std::string relop;
    
    switch (opToken.type) {
        case TokenType::OP_LT: relop = "<"; break;
        case TokenType::OP_LE: relop = "<="; break;
        case TokenType::OP_GT: relop = ">"; break;
        case TokenType::OP_GE: relop = ">="; break;
        case TokenType::OP_EQ: relop = "=="; break;
        case TokenType::OP_NE: relop = "!="; break;
        default: 
            // 没有比较运算符，可能只是一个表达式
            node->addChild(left);
            return node;
    }
    
    lexer_->getNextToken();
    
    auto relopNode = std::make_shared<ASTNode>("Relop", relop);
    relopNode->addChild(left);
    relopNode->addChild(parseExpr());
    node->addChild(relopNode);
    
    return node;
}

void Parser::addError(const std::string& msg, int line, int col) {
    errors_.push_back(CompileError(ErrorType::SYNTAX_ERROR, msg, line, col));
}

bool Parser::parse() {
    if (!lexer_) {
        errors_.push_back(CompileError(ErrorType::SYNTAX_ERROR, "词法分析器未设置"));
        return false;
    }
    
    errors_.clear();
    
    // 初始化文法
    initGrammar();
    
    // 计算First集
    computeFirstSets();
    
    // 计算Follow集
    computeFollowSets();
    
    // 构建分析表
    buildParseTable();
    
    // 先进行LL(1)分析验证语法
    if (!ll1Parse()) {
        return false;
    }
    
    // 然后用递归下降生成AST
    lexer_->reset();
    ast_ = parseProgram();
    
    return errors_.empty();
}

void Parser::printFirstSets(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                        FIRST 集合                            ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& nt : nonTerminals_) {
        out << "║ FIRST(" << std::setw(8) << std::left << nt << ") = { ";
        bool first = true;
        if (firstSets_.count(nt)) {
            for (const auto& f : firstSets_.at(nt)) {
                if (!first) out << ", ";
                out << f;
                first = false;
            }
        }
        out << " }\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

void Parser::printFollowSets(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                       FOLLOW 集合                            ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& nt : nonTerminals_) {
        out << "║ FOLLOW(" << std::setw(7) << std::left << nt << ") = { ";
        bool first = true;
        if (followSets_.count(nt)) {
            for (const auto& f : followSets_.at(nt)) {
                if (!first) out << ", ";
                out << f;
                first = false;
            }
        }
        out << " }\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

void Parser::printParseTable(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                      LL(1) 分析表                            ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& entry : parseTable_) {
        out << "║ M[" << std::setw(8) << std::left << entry.first.first 
            << ", " << std::setw(4) << entry.first.second << "] = "
            << entry.first.first << " -> ";
        for (const auto& s : entry.second) {
            out << s << " ";
        }
        out << "\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

void Parser::printParseProcess(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                       分析过程                               ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& step : parseSteps_) {
        out << "║ " << step << "\n";
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

void Parser::printAST(std::ostream& out) const {
    out << "\n╔══════════════════════════════════════════════════════════════╗\n";
    out << "║                      抽象语法树 (AST)                        ║\n";
    out << "╠══════════════════════════════════════════════════════════════╣\n";
    
    if (ast_) {
        ast_->print(out);
    }
    
    out << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

} // namespace Compiler
