#include <fstream>
#include <iostream>
#include <string>
#include <filesystem>
#include <sstream>
#include <set>
#include <regex>

#include "lexer.h"
#include "parser.h"
#include "ast_dumper.h"
#include "codegen.h"
#include "assember.h"
using namespace std;

string get_output_path(const string& input_path, const string& extension) {
    // 简单的路径处理，不依赖 filesystem
    size_t last_dot = input_path.find_last_of('.');
    if (last_dot != string::npos) {
        return input_path.substr(0, last_dot) + extension;
    }
    return input_path + extension;
}

// 从StdLib.lib中提取函数名
set<string> extract_function_names(const string& stdlib_content) {
    set<string> function_names;
    regex func_pattern(R"(FUNCTION\s+(\w+[!%$]?)\s*\()");
    smatch matches;
    string::const_iterator search_start(stdlib_content.cbegin());
    
    while (regex_search(search_start, stdlib_content.cend(), matches, func_pattern)) {
        function_names.insert(matches[1]);
        search_start = matches.suffix().first;
    }
    
    return function_names;
}

// 从源代码中提取函数调用
set<string> extract_function_calls(const string& source_code) {
    set<string> function_calls;
    regex call_pattern(R"(\b(\w+[!%$]?)\s*\()");
    smatch matches;
    string::const_iterator search_start(source_code.cbegin());
    
    while (regex_search(search_start, source_code.cend(), matches, call_pattern)) {
        function_calls.insert(matches[1]);
        search_start = matches.suffix().first;
    }
    
    return function_calls;
}

// 从StdLib.lib中提取特定函数的代码
string extract_function_code(const string& stdlib_content, const string& function_name) {
    string function_code;
    
    // 使用正则表达式匹配函数定义，\s+ 匹配一个或多个空白字符
    string escaped_name = function_name;
    size_t pos = 0;
    while ((pos = escaped_name.find('$', pos)) != string::npos) {
        escaped_name.insert(pos, "\\");
        pos += 2;
    }
    
    string pattern = "FUNCTION\\s+" + escaped_name + "\\s*\\([^)]*\\)[\\s\\S]*?END\\s+FUNCTION";
    regex func_pattern(pattern, regex::multiline | regex::icase);
    smatch matches;
    
    if (regex_search(stdlib_content, matches, func_pattern)) {
        function_code = matches[0];
    }
    
    return function_code;
}

// 从StdLib.lib中提取常量定义
string extract_constant_definitions(const string& stdlib_content) {
    string constant_code;
    regex const_pattern(R"(Const\s+(\w+)\s*=\s*(.+))");
    smatch matches;
    string::const_iterator search_start(stdlib_content.cbegin());
    
    while (regex_search(search_start, stdlib_content.cend(), matches, const_pattern)) {
        constant_code += string(matches[0].first, matches[0].second) + "\n";
        search_start = matches.suffix().first;
    }
    
    return constant_code;
}

string prepprcoss(ifstream& fin) {
    string main_code;
    string line;

    // 读取主代码文件
    while (getline(fin, line)) {
        main_code += line + "\n";
    }

    // 读取StdLib.lib
    ifstream stdlib_file("StdLib.lib");
    if (!stdlib_file) {
        // cerr << "Failed to open StdLib.lib: " << strerror(errno) << endl;
        return main_code;
    }

    // 读取整个StdLib.lib内容
    string stdlib_content;
    while (getline(stdlib_file, line)) {
        stdlib_content += line + "\n";
    }

    // 提取StdLib中的函数名
    set<string> stdlib_functions = extract_function_names(stdlib_content);
    
    // 提取源代码中的函数调用
    set<string> used_functions = extract_function_calls(main_code);
    // 找出需要导入的函数
    set<string> functions_to_import;
    for (const auto& func : used_functions) {
        if (stdlib_functions.find(func) != stdlib_functions.end()) {
            functions_to_import.insert(func);
        }
    }


    string imported_code;
     // 默认提取所有常量
    string constant_code = extract_constant_definitions(stdlib_content);
    if (!constant_code.empty()) {
        imported_code += constant_code + "\n";
    }

    for (const auto& func : functions_to_import) {
        string func_code = extract_function_code(stdlib_content, func);
        if (!func_code.empty()) {
            imported_code += func_code + "\n";
        }
    }

    imported_code += "CFLINE 1\n"; //词法分析行号重置

    // cout << imported_code + main_code << endl;
    
    // 返回合并后的代码
    return imported_code + main_code;
}

int main(int argc, char* argv[]) {
    if(argc < 2) {
        cout << "Usage: bbc <input_file>" << endl;
        return -1;
    }

    string input_path = argv[1];
    string obj_path = get_output_path(input_path, ".obj");
    string bin_path = get_output_path(input_path, ".bin");

    try {
        ifstream fin(input_path);
        if (!fin) {
            cerr << "Failed to open input file: " << strerror(errno) << endl;
            return -1;
        }

        // 预处理代码
        string combined_code = prepprcoss(fin);
        fin.close();

        // 使用stringstream创建新的输入流
        stringstream code_stream(combined_code);
        Lexer lex(&code_stream);
        Parser parser(&lex);
        Program* program;
        try {
            program = parser.ParseProgram();
        } catch (SyntaxException &exception) {
            cerr << "(line:" << exception.line() << ", column:" << exception.column() << "): " << exception.message() << endl;
            return -1;
        }

        // Dump AST if needed
        // ASTDumper ast_dumper(cout);
        // ast_dumper.VisitProgram(program);

        // Generate assembly code
        stringstream asm_code;
        CodeGen code_gen(&asm_code);
        code_gen.VisitProgram(program);
        //string asm_code = code_gen.GetStream();

        // Write assembly code to file
        ofstream obj_file(obj_path);
        if (!obj_file) {
            cerr << "Failed to create object file: " << strerror(errno) << endl;
            return -1;
        }
        obj_file << asm_code.str();
        if (!obj_file) {
            cerr << "Failed to write object file: " << strerror(errno) << endl;
            return -1;
        }
        obj_file.close();

        // cout << asm_code.str() << endl;

        // Assemble to binary
        // stringstream asm_stream(asm_code.str());
        Assembler assembler;
        int load_ok = assembler.LoadAsm(asm_code);
        if (load_ok != 1) {
            cerr << "Assembler error: " << assembler.GetErrorMsg() << endl;
            return -1;
        }

        assembler.Output(bin_path);
        
        cout << "Successfully compiled " << input_path << " to " << bin_path << endl;

        return 0;

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return -1;
    }
}