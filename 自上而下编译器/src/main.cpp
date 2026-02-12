/**
 * @file main.cpp
 * @brief 编译器主程序入口
 * @author 黎凤
 * @version 2.0
 * 
 * 一个基于LL(1)的自上而下编译器
 * 支持: 词法分析、语法分析、符号表管理、中间代码生成
 */

#include "../include/compiler.h"
#include <iostream>
#include <string>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#include <cstdlib>
#endif

using namespace Compiler;
using namespace std;

// ==================== 界面显示函数 ====================

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void setConsoleColor() {
#ifdef _WIN32
    system("color F9");
#endif
}

void printBanner() {
    cout << "\n";
    cout << "  ╔═══════════════════════════════════════════════════════════════════════╗\n";
    cout << "  ║                                                                       ║\n";
    cout << "  ║     ██████╗ ██████╗ ███╗   ███╗██████╗ ██╗██╗     ███████╗██████╗     ║\n";
    cout << "  ║    ██╔════╝██╔═══██╗████╗ ████║██╔══██╗██║██║     ██╔════╝██╔══██╗    ║\n";
    cout << "  ║    ██║     ██║   ██║██╔████╔██║██████╔╝██║██║     █████╗  ██████╔╝    ║\n";
    cout << "  ║    ██║     ██║   ██║██║╚██╔╝██║██╔═══╝ ██║██║     ██╔══╝  ██╔══██╗    ║\n";
    cout << "  ║    ╚██████╗╚██████╔╝██║ ╚═╝ ██║██║     ██║███████╗███████╗██║  ██║    ║\n";
    cout << "  ║     ╚═════╝ ╚═════╝ ╚═╝     ╚═╝╚═╝     ╚═╝╚══════╝╚══════╝╚═╝  ╚═╝    ║\n";
    cout << "  ║                                                                       ║\n";
    cout << "  ║                    自上而下编译器 (基于LL(1))                         ║\n";
    cout << "  ║                          Version 2.0                                  ║\n";
    cout << "  ║                                                                       ║\n";
    cout << "  ╚═══════════════════════════════════════════════════════════════════════╝\n";
    cout << "\n";
}

void printMenu() {
    cout << "  ┌───────────────────────────────────────────────────────────────────────┐\n";
    cout << "  │                            功 能 菜 单                                │\n";
    cout << "  ├───────────────────────────────────────────────────────────────────────┤\n";
    cout << "  │                                                                       │\n";
    cout << "  │    [1] 从文件加载代码            [2] 从键盘输入代码                   │\n";
    cout << "  │                                                                       │\n";
    cout << "  │    [3] 词法分析                  [4] 语法分析                         │\n";
    cout << "  │                                                                       │\n";
    cout << "  │    [5] 生成中间代码              [6] 一键编译                         │\n";
    cout << "  │                                                                       │\n";
    cout << "  │    [7] 显示源代码                [8] 显示符号表                       │\n";
    cout << "  │                                                                       │\n";
    cout << "  │    [9] 显示所有结果              [0] 退出系统                         │\n";
    cout << "  │                                                                       │\n";
    cout << "  └───────────────────────────────────────────────────────────────────────┘\n";
    cout << "\n";
}

void printSourceCode(const string& source) {
    cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
    cout << "║                        源 代 码                             ║\n";
    cout << "╠══════════════════════════════════════════════════════════════╣\n";
    
    // 按行显示，带行号
    istringstream iss(source);
    string line;
    int lineNum = 1;
    while (getline(iss, line)) {
        cout << "║ " << setw(3) << lineNum++ << " │ " << line << "\n";
    }
    
    cout << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

void printHelp() {
    cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
    cout << "║                        使 用 说 明                          ║\n";
    cout << "╠══════════════════════════════════════════════════════════════╣\n";
    cout << "║                                                              ║\n";
    cout << "║  支持的语法:                                                 ║\n";
    cout << "║    - 程序以 { } 包围                                         ║\n";
    cout << "║    - 赋值语句: ID = expr;                                    ║\n";
    cout << "║    - if语句: if (cond) stmt [else stmt]                      ║\n";
    cout << "║    - while语句: while (cond) stmt                            ║\n";
    cout << "║    - 表达式: +, -, *, /, ()                                  ║\n";
    cout << "║    - 关系运算: <, <=, >, >=, ==, !=                          ║\n";
    cout << "║                                                              ║\n";
    cout << "║  示例程序:                                                   ║\n";
    cout << "║    {                                                         ║\n";
    cout << "║      a = 1;                                                  ║\n";
    cout << "║      b = 2;                                                  ║\n";
    cout << "║      if (a < b) c = a + b;                                   ║\n";
    cout << "║      while (a < 10) a = a + 1;                               ║\n";
    cout << "║    }                                                         ║\n";
    cout << "║                                                              ║\n";
    cout << "╚══════════════════════════════════════════════════════════════╝\n\n";
}

void pauseAndClear() {
    cout << "\n按Enter键继续...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
    clearScreen();
}

void waitForEnter() {
    cout << "\n按Enter键继续...";
    cin.get();
}

// ==================== 主程序 ====================

int main() {
    setConsoleColor();
    
    CompilerFacade compiler;
    bool sourceLoaded = false;
    
    while (true) {
        clearScreen();
        printBanner();
        printMenu();
        
        cout << "  请选择功能 [0-9]: ";
        
        int choice;
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        
        switch (choice) {
            case 1: {
                // 从文件加载
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                      从文件加载代码                          ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n\n";
                
                cout << "请输入文件路径 (输入 h 查看帮助): ";
                string filepath;
                getline(cin, filepath);
                
                if (filepath == "h" || filepath == "H") {
                    printHelp();
                    waitForEnter();
                    break;
                }
                
                compiler.reset();
                if (compiler.loadFromFile(filepath)) {
                    sourceLoaded = true;
                    cout << "\n✓ 文件加载成功!\n";
                    printSourceCode(compiler.getSource());
                } else {
                    cout << "\n✗ 文件加载失败，请检查文件路径是否正确。\n";
                    compiler.printErrors();
                }
                waitForEnter();
                break;
            }
            
            case 2: {
                // 键盘输入
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                      从键盘输入代码                          ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n\n";
                
                printHelp();
                
                cout << "请输入源代码 (输入单独的 $ 符号结束输入):\n";
                cout << "────────────────────────────────────────────\n";
                
                string source;
                string line;
                while (getline(cin, line)) {
                    if (line == "$") break;
                    source += line + "\n";
                }
                
                compiler.reset();
                compiler.loadSource(source);
                sourceLoaded = !source.empty();
                
                if (sourceLoaded) {
                    cout << "\n✓ 代码输入成功!\n";
                    printSourceCode(source);
                } else {
                    cout << "\n✗ 代码为空!\n";
                }
                waitForEnter();
                break;
            }
            
            case 3: {
                // 词法分析
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                        词 法 分 析                           ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n";
                
                if (!sourceLoaded) {
                    cout << "\n✗ 请先加载源代码!\n";
                } else {
                    if (compiler.runLexicalAnalysis()) {
                        cout << "\n✓ 词法分析成功!\n";
                        compiler.printLexerResult();
                        compiler.printSymbolTable();
                    } else {
                        cout << "\n✗ 词法分析失败!\n";
                        compiler.printErrors();
                    }
                }
                waitForEnter();
                break;
            }
            
            case 4: {
                // 语法分析
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                        语 法 分 析                           ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n";
                
                if (!sourceLoaded) {
                    cout << "\n✗ 请先加载源代码!\n";
                } else if (!compiler.lexerCompleted()) {
                    cout << "\n✗ 请先进行词法分析!\n";
                } else {
                    if (compiler.runSyntaxAnalysis()) {
                        cout << "\n✓ 语法分析成功!\n";
                        compiler.printParserResult();
                    } else {
                        cout << "\n✗ 语法分析失败!\n";
                        compiler.printErrors();
                    }
                }
                waitForEnter();
                break;
            }
            
            case 5: {
                // 生成中间代码
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                      生 成 中 间 代 码                       ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n";
                
                if (!sourceLoaded) {
                    cout << "\n✗ 请先加载源代码!\n";
                } else if (!compiler.parserCompleted()) {
                    cout << "\n✗ 请先进行语法分析!\n";
                } else {
                    if (compiler.runCodeGeneration()) {
                        cout << "\n✓ 中间代码生成成功!\n";
                        compiler.printIntermediateCode();
                    } else {
                        cout << "\n✗ 中间代码生成失败!\n";
                        compiler.printErrors();
                    }
                }
                waitForEnter();
                break;
            }
            
            case 6: {
                // 一键编译
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                        一 键 编 译                           ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n";
                
                if (!sourceLoaded) {
                    cout << "\n✗ 请先加载源代码!\n";
                } else {
                    cout << "\n正在编译...\n";
                    cout << "────────────────────────────────────────────\n";
                    
                    cout << "  [1/3] 词法分析... ";
                    if (compiler.runLexicalAnalysis()) {
                        cout << "✓\n";
                        
                        cout << "  [2/3] 语法分析... ";
                        if (compiler.runSyntaxAnalysis()) {
                            cout << "✓\n";
                            
                            cout << "  [3/3] 代码生成... ";
                            if (compiler.runCodeGeneration()) {
                                cout << "✓\n";
                                cout << "────────────────────────────────────────────\n";
                                cout << "\n✓ 编译成功!\n";
                                compiler.printAllResults();
                            } else {
                                cout << "✗\n";
                                cout << "\n✗ 中间代码生成失败!\n";
                                compiler.printErrors();
                            }
                        } else {
                            cout << "✗\n";
                            cout << "\n✗ 语法分析失败!\n";
                            compiler.printErrors();
                        }
                    } else {
                        cout << "✗\n";
                        cout << "\n✗ 词法分析失败!\n";
                        compiler.printErrors();
                    }
                }
                waitForEnter();
                break;
            }
            
            case 7: {
                // 显示源代码
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                        源 代 码                              ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n";
                
                if (!sourceLoaded) {
                    cout << "\n✗ 未加载源代码!\n";
                } else {
                    printSourceCode(compiler.getSource());
                }
                waitForEnter();
                break;
            }
            
            case 8: {
                // 显示符号表
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                        符 号 表                              ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n";
                
                if (!compiler.lexerCompleted()) {
                    cout << "\n✗ 请先进行词法分析!\n";
                } else {
                    compiler.printSymbolTable();
                }
                waitForEnter();
                break;
            }
            
            case 9: {
                // 显示所有结果
                clearScreen();
                if (!sourceLoaded) {
                    cout << "\n✗ 未加载源代码!\n";
                } else {
                    printSourceCode(compiler.getSource());
                    compiler.printAllResults();
                }
                waitForEnter();
                break;
            }
            
            case 0: {
                // 退出
                clearScreen();
                cout << "\n╔══════════════════════════════════════════════════════════════╗\n";
                cout << "║                                                              ║\n";
                cout << "║                      感谢使用本编译器!                       ║\n";
                cout << "║                                                              ║\n";
                cout << "║                         再见!                                ║\n";
                cout << "║                                                              ║\n";
                cout << "╚══════════════════════════════════════════════════════════════╝\n\n";
                return 0;
            }
            
            default: {
                cout << "\n✗ 无效选项，请输入 0-9 之间的数字!\n";
                waitForEnter();
                break;
            }
        }
    }
    
    return 0;
}
