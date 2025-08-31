cmake_minimum_required(VERSION 3.9)
project(bbc)

set(CMAKE_CXX_STANDARD 17)
#set(CMAKE_CXX_FLAGS "-static-libstdc++")

# 添加所有源文件
set(SOURCES
    main.cc
    token.cc
    lexer.cc
    parser.cc
    codegen.cc
    assembler.cc
    ast_dumper.cc
    identfinder.cc
    utils.cc
    stringident.cc
)

# 创建可执行文件
add_executable(bbc ${SOURCES})

# 添加头文件搜索路径
target_include_directories(bbc PRIVATE ${CMAKE_SOURCE_DIR}/src)
