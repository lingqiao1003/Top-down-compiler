cmake_minimum_required(VERSION 3.10)

# 项目名称和版本
project(Compiler VERSION 2.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加编译选项
if(MSVC)
    add_compile_options(/utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

# 包含头文件目录
include_directories(${PROJECT_SOURCE_DIR}/include)

# 源文件列表
set(SOURCES
    src/common.cpp
    src/lexer.cpp
    src/parser.cpp
    src/symbol_table.cpp
    src/codegen.cpp
    src/compiler_facade.cpp
    src/main.cpp
)

# 添加可执行文件
add_executable(compiler ${SOURCES})

# 设置输出目录
set_target_properties(compiler PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin
)

# 安装规则
install(TARGETS compiler DESTINATION bin)

# 创建测试目录
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/test)

# 如果有测试文件，添加测试
if(EXISTS ${PROJECT_SOURCE_DIR}/test/test_main.cpp)
    enable_testing()
    add_executable(test_compiler test/test_main.cpp
        src/common.cpp
        src/lexer.cpp
        src/parser.cpp
        src/symbol_table.cpp
        src/codegen.cpp
        src/compiler_facade.cpp
    )
    add_test(NAME CompilerTest COMMAND test_compiler)
endif()
