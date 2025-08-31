#pragma once
#include "lexer.h"
#include "ast.h"
#include "exception.h"
#include "symbol.h"
#include "scope.h"
#include "stringident.h"

class Parser {
    Lexer* lexer_;
    //当前token的类型
    Token current_token_;
    //前看
    Token next_token_;

    Scope *top_;

private:

    VariableProxy* LocalVariable();

    ExprType ReadType(); 
    Token NextToken();
    Token LookAhead();

    vector<Line*> ParseLines();
    Line* ParseLine();
    Statement* ParseStatement();
    std::vector<Statement*> ParseStatements();

    VariableDeclaration* ParseVariableDeclare();
    FunctionDeclaration* ParseFunctionDeclare();
    Function* ParseFunction();
    ConstDeclaration* ParseConstDeclare();
    AssignVariable* ParseAssignVariable();
    IFStatement* ParseIFStatement();
    WhileStatement* ParseWhileStatement();
    GOTOStatement* ParseGOTOStatement(int callf);
    PrintStatement* ParsePrintStatement();
    InputStatement* ParseInputStatement();
    FileStatement* ParseFileStatement();
    VASMStatement* ParseVASMStatement();
    FunctionCall* ParseFunctionCall(bool is_statement);
    LoadPtrStatement* ParseLoadPtrStatement();
    ClsStatement* ParseClsStatement();
    ReturnStatement* ParseReturnStatement();

    Expression* ParseExpression();
    Expression* ParseOrExp();
    Expression* ParseAndExp();
    Expression* ParseNotExp();
    Expression* ParseRelExp();
    Expression* ParseAddExp();
    Expression* ParseMultExp();
    Expression* ParseUnaryExp();
    Expression* ParsePrimary();
    std::vector<Expression*> ParseExpressionList();

    bool IsStatementTerminator(TokenType type);
    void EnterScope();
    void LeaveScope();

public:
    Parser(Lexer* lexer): lexer_(lexer), top_(nullptr) {};
    Program* ParseProgram();
};

