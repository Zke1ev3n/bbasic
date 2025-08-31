//
// Created by 梁玉林 on 2021/6/9.
//

#ifndef BBC_CODEGEN_H
#define BBC_CODEGEN_H

#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdarg>
#include "ast.h"
#include "stringident.h"
#include "utils.h"


class OutputStream {
    public:
    OutputStream() {
        bind_stream_ = nullptr;
    }

    std::stringstream* getBind() {
        return bind_stream_;
    }
   
    OutputStream& operator<<(const std::string& str) {
        (*bind_stream_) << str;
        return *this;
    }
    OutputStream& operator<<(const char* str) {
        (*bind_stream_) << str;
        return *this;
    }

    int bind(std::stringstream* stream) {
        bind_stream_ = stream;
        return 0;
    }

    private:
    std::stringstream* bind_stream_;
};


class CodeGen : public ASTVisitor<CodeGen>
{
private:
    // std::stringstream stream_;
    OutputStream output_;
    vector<stringstream> function_streams_; //保存每个函数的code
    FunctionSymbol* current_function_;
    int LABEL_ID;
    vector<VariableSymbol *>  global_vars_;

    IStringIdent labels_;
    IStringIdent strings_;

    DEFINE_AST_VISITOR_SUBCLASS_MEMBERS()

    void visitRightValue(VariableProxy *node);
    void visitLeftValue(VariableProxy *node);

public:
    CodeGen(std::stringstream* stream) { LABEL_ID = 0; output_.bind(stream); current_function_ = nullptr; }
    DECLARE_VISIT_METHODS

    // std::string GetStream() { return stream_.str(); }
};

#endif // BBC_CODEGEN_H
