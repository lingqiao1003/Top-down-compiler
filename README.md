# 自上而下编译器（基于 LL(1)）


**简介**:
- **项目**: 一个自上而下（LL(1)）编译器实现
- **功能**: 支持词法分析、语法分析（LL(1)）、符号表管理和中间代码（四元式）生成
- **语言**: C++，使用 CMake 构建

**代码结构**:
- `CMakeLists.txt`: 构建脚本。
- `src/`: 源代码实现（词法、语法、代码生成、主程序等）。
- `include/`: 头文件。
- `test/`: 若干示例程序（`test1.txt`, `test2_simple.txt`, `test3_nested.txt`）。
- `bin/`: 构建后可执行文件输出目录（由 CMake 配置）。

**快速开始（使用 CMake）**:

在项目根目录下执行：

```bash
mkdir -p build && cd build
cmake ..
cmake --build . --config Release
```

构建成功后，可执行文件位于项目根的 `bin` 目录下，文件名为 `compiler`。

**运行示例**:

从示例文件编译并查看结果：

```bash
# 假设当前在项目根目录，且已构建
./bin/compiler            # 启动交互式界面
```

示例程序位于 `test/`：
- `test/test1.txt`：包含 if/else 与 while 的综合示例。
- `test/test2_simple.txt`：简单算术与赋值示例。
- `test/test3_nested.txt`：嵌套的 if 与 while 示例。

**模块说明**:
- `Lexer`：词法分析器，生成 token 列表并收集词法错误。
- `Parser`：LL(1) 语法分析，构造 FIRST/FOLLOW、解析表并生成 AST。
- `SymbolTable`：符号表管理（变量符号插入与查询）。
- `CodeGenerator`：基于 AST或 token 序列生成中间代码（四元式），并提供优化接口。
- `CompilerFacade`：门面类，整合上述模块，提供一键编译流程与结果打印接口。
