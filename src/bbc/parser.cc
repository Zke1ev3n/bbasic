#include "parser.h"
#include "ast.h"
#include "symbol.h"

Token Parser::NextToken()
{
    current_token_ = lexer_->NextToken();
    return current_token_;
}

Token Parser::LookAhead()
{
    return lexer_->LookAhead();
}

Program *Parser::ParseProgram()
{
    EnterScope();
    NextToken();
    vector<Line *> lines = ParseLines();
    if (current_token_.type_ != TokenType::T_EOF)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect EOF, but get ", current_token_.lexeme_);
    }
    LeaveScope();
    return new Program(lines);
}

// TODO 前看符号
vector<Line *> Parser::ParseLines()
{
    vector<Line *> lines;
    while (current_token_.type_ != TokenType::T_EOF &&
           !(current_token_.type_ == TokenType::T_END && LookAhead().type_ == TokenType::T_IF) &&       // 当遇到END IF时，结束解析
           !(current_token_.type_ == TokenType::T_END && LookAhead().type_ == TokenType::T_FUNCTION) && // 当遇到END FUNCTION时，结束解析
           current_token_.type_ != TokenType::T_ELSE &&
           current_token_.type_ != TokenType::T_WEND)
    { // 当遇到ELSE时，结束解析
        Line *line = ParseLine();
        if (line)
        {
            lines.push_back(line);
        }
        if (current_token_.type_ == TokenType::T_EOL)
        {
            NextToken();
        }
    }
    return lines;
}

Line *Parser::ParseLine()
{
    Line *line = nullptr;

    // 处理空行
    if (current_token_.type_ == TokenType::T_EOL)
    {
        return nullptr;
    }

    // 解析行号或标签
    int line_number = -1;
    string label;

    if (current_token_.type_ == TokenType::T_INTEGER)
    {
        line_number = current_token_.inum_;
        NextToken();
    }
    else if (current_token_.type_ == TokenType::T_IDENTIFIER &&
             LookAhead().type_ == TokenType::T_COLON)
    {
        label = current_token_.lexeme_;
        NextToken(); // skip identifier
        NextToken(); // skip colon
    }

    // 解析语句
    vector<Statement *> statements = ParseStatements();

    // 创建适当的 Line 对象
    if (!statements.empty())
    {
        if (line_number != -1)
        {
            line = new Line(statements, line_number);
        }
        else if (!label.empty())
        {
            line = new Line(statements, label);
        }
        else
        {
            line = new Line(statements);
        }
    }

    // 确保行正确终止
    if (current_token_.type_ != TokenType::T_EOL &&
        current_token_.type_ != TokenType::T_EOF)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect EOL or EOF, but get ", current_token_.lexeme_);
    }

    return line;
}

// 解析一行的多个语句
vector<Statement *> Parser::ParseStatements()
{
    vector<Statement *> statements;

    do
    {
        Statement *stmt = ParseStatement();
        if (stmt)
        {
            statements.push_back(stmt);
        }

        // 检查是否有更多语句（由冒号分隔）
        if (current_token_.type_ != TokenType::T_COLON)
        {
            break;
        }
        NextToken(); // 跳过冒号

        // 处理行尾的冒号
        if (current_token_.type_ == TokenType::T_EOL ||
            current_token_.type_ == TokenType::T_EOF)
        {
            break;
        }
    } while (true);

    return statements;
}

bool Parser::IsStatementTerminator(TokenType type)
{
    return type == TokenType::T_EOL ||
           type == TokenType::T_EOF ||
           type == TokenType::T_COLON;
}

Statement *Parser::ParseStatement()
{
    Statement *statement = nullptr;

    switch (current_token_.type_)
    {
    case TokenType::T_IF:
        statement = ParseIFStatement();
        break;

    case TokenType::T_PRINT:
        statement = ParsePrintStatement();
        break;

    case TokenType::T_DIM:
        statement = ParseVariableDeclare();
        break;

    case TokenType::T_END:
        if (LookAhead().type_ == TokenType::T_IF || LookAhead().type_ == TokenType::T_FUNCTION)
        {
            // skip if
            break;
        }
        statement = new EndStatement();
        NextToken();
        break;

    case TokenType::T_WHILE:
        statement = ParseWhileStatement();
        break;

    case TokenType::T_IDENTIFIER:
        if (top_->resolveFunction(current_token_.lexeme_))
        {
            statement = ParseFunctionCall(true);
        }
        else
        {
            statement = ParseAssignVariable();
        }
        break;

    case TokenType::T_CONST:
        statement = ParseConstDeclare();
        break;

    case TokenType::T_ELSE:
        break;

    case TokenType::T_GOTO:
        statement = ParseGOTOStatement(0);
        break;

    case TokenType::T_INPUT:
        statement = ParseInputStatement();
        break;

    case TokenType::T_WEND:
        break;
    case TokenType::T_DECLARE:
        statement = ParseFunctionDeclare();
        break;
    case TokenType::T_FUNCTION:
        statement = ParseFunction();
        break;
    case TokenType::T_RETURN:
        statement = ParseReturnStatement();
        break;
    case TokenType::T_OPEN:
    case TokenType::T_PUT:
    case TokenType::T_GET:
    case TokenType::T_CLOSE:
        statement = ParseFileStatement();
        break;
    case TokenType::T_VASM:
        statement = ParseVASMStatement();
        break;

    case TokenType::T_LOADPTR:
        statement = ParseLoadPtrStatement();
        break;

    case TokenType::T_CLS:
        statement = ParseClsStatement();
        break;
    case TokenType::T_CFLINE:
        NextToken();
        if (current_token_.type_ != TokenType::T_INTEGER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer, but get ", current_token_.lexeme_);
        }
        lexer_->ResetLine(current_token_.inum_);
        NextToken();
        break;

    default:
        // 可以选择抛出异常或返回 nullptr
        if (!IsStatementTerminator(current_token_.type_))
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "unexpected token in statement: ", current_token_.lexeme_);
        }
    }

    return statement;
}

ExprType Parser::ReadType()
{
    ExprType type = ExprType::VARINT;
    if (current_token_.type_ == TokenType::T_INTTYPE)
    {
        NextToken();
        type = ExprType::VARINT;
    }
    else if (current_token_.type_ == TokenType::T_FLOATTYPE)
    {
        NextToken();
        type = ExprType::VARFLOAT;
    }
    else if (current_token_.type_ == TokenType::T_STRINGTYPE)
    {
        NextToken();
        type = ExprType::VARSTRING;
    }
    return type;
}

/*
CONST PI = 3.141596
const not support multi value
*/
ConstDeclaration *Parser::ParseConstDeclare()
{
    ConstantSymbol *constant = nullptr;
    NextToken();
    if (current_token_.type_ != TokenType::T_IDENTIFIER)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
    }
    std::string name = current_token_.lexeme_;
    NextToken();
    if (current_token_.type_ != TokenType::T_EQ)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect =, but get ", current_token_.lexeme_);
    }
    NextToken();

    if (current_token_.type_ == TokenType::T_INTEGER)
    {
        ExprType type = ExprType::IMMINT;
        ConstantSymbol::Value v;
        v.i = current_token_.inum_;
        constant = top_->defineConstant(name, type, v);
    }
    else if (current_token_.type_ == TokenType::T_FLOAT)
    {
        ExprType type = ExprType::IMMFLOAT;
        ConstantSymbol::Value v;
        v.f = current_token_.fnum_;
        constant = top_->defineConstant(name, type, v);
    }
    else if (current_token_.type_ == TokenType::T_STRING)
    {
        ExprType type = ExprType::CSTRING;
        ConstantSymbol::Value v;
        v.s = current_token_.lexeme_.c_str();
        constant = top_->defineConstant(name, type, v);
    }
    else if (current_token_.type_ == TokenType::T_MINUS)
    {
        NextToken();
        if (current_token_.type_ == TokenType::T_INTEGER)
        {
            ExprType type = ExprType::IMMINT;
            ConstantSymbol::Value v;
            v.i = -current_token_.inum_;
            constant = top_->defineConstant(name, type, v);
        }
        else if (current_token_.type_ == TokenType::T_FLOAT)
        {
            ExprType type = ExprType::IMMFLOAT;
            ConstantSymbol::Value v;
            v.f = -current_token_.fnum_;
            constant = top_->defineConstant(name, type, v);
        }
        else
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer or float, but get ", current_token_.lexeme_);
        }
    }
    else
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer or float or string, but get ", current_token_.lexeme_);
    }

    NextToken();
    return new ConstDeclaration(constant);
}

VariableDeclaration *Parser::ParseVariableDeclare()
{
    // 跳过 DIM 关键字
    NextToken();

    // 检查是否有SHARED修饰符
    bool is_shared = false;
    if (current_token_.type_ == TokenType::T_SHARED)
    {
        is_shared = true;
        NextToken();
    }

    // 如果是SHARED变量，找到最顶层的作用域
    Scope *target_scope = top_;
    if (is_shared)
    {
        while (target_scope->getEnclosingScope())
        {
            target_scope = target_scope->getEnclosingScope();
        }
    }

    // std::vector<*> vars;
    VariableDeclaration::list_type vars;
    while (true)
    {
        if (current_token_.type_ != TokenType::T_IDENTIFIER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expected identifier, but get ", current_token_.lexeme_);
        }

        std::string name = current_token_.lexeme_;
        NextToken(); // 跳过标识符

        // 获取变量类型
        ExprType type = ReadType();

        VariableSymbol *var;

        // 处理数组维度
        if (current_token_.type_ == TokenType::T_LPAREN)
        {
            vector<int> dims;

            NextToken(); // 跳过 (
            while (true)
            {
                if (current_token_.type_ != TokenType::T_INTEGER)
                {
                    throw SyntaxException(current_token_.line_, current_token_.column_, "array dimension must be integer");
                }
                dims.push_back(current_token_.inum_);
                NextToken();

                if (current_token_.type_ == TokenType::T_COMMA)
                {
                    NextToken();
                }
                else if (current_token_.type_ == TokenType::T_RPAREN)
                {
                    NextToken();
                    break;
                }
                else
                {
                    throw SyntaxException(current_token_.line_, current_token_.column_, "expect , or ) in array declaration, but get ", current_token_.lexeme_);
                }
            }

            var = target_scope->defineVariable(name, type, dims, 0);
            if (!var)
            {
                throw SyntaxException(current_token_.line_, current_token_.column_, "variable type mismatch: ", name);
            }
        }
        else
        {
            // 单个变量
            var = target_scope->defineVariable(name, type, {}, 0);
            if (!var)
            {
                throw SyntaxException(current_token_.line_, current_token_.column_, "variable type mismatch: ", name);
            }
        }

        vars.push_back(var);

        if (current_token_.type_ == TokenType::T_COMMA)
        {
            NextToken();
        }
        else
        {
            break;
        }
    }

    return new VariableDeclaration(vars);
}

/*
a = 1
a$ = 'aaa'
a(1,2) = 1
a(1,2) = 'aaa'
func(1,2)
*/
AssignVariable *Parser::ParseAssignVariable()
{

    string id = current_token_.lexeme_;
    VariableProxy *var = nullptr;

    VariableSymbol *symbol = top_->resolveVariable(id);
    if (!symbol)
    {
        ExprType type = ReadType();

        NextToken();

        if (current_token_.type_ != TokenType::T_EQ)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "undefined identifier: ", id);
        }

        NextToken();

        symbol = top_->defineVariable(id, type, {});
        // NextToken();

        auto expr = ParseExpression();

        return new AssignVariable(new VariableProxy(symbol), expr);
    }
    else
    {
        var = LocalVariable();

        if (current_token_.type_ != TokenType::T_EQ)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect =, but get ", current_token_.lexeme_);
        }
        NextToken();

        // 解析右侧表达式
        auto expr = ParseExpression();
        return new AssignVariable(var, expr);
    }
}

PrintStatement *Parser::ParsePrintStatement()
{
    vector<PrintStatement::PrintItem> items;
    NextToken(); // 跳过 PRINT 关键字

    while (true)
    {
        Expression *expr = ParseExpression();

        // 检查分隔符
        bool use_semicolon = false;
        if (current_token_.type_ == TokenType::T_SEMICOLON)
        {
            use_semicolon = true;
            NextToken();
        }
        else if (current_token_.type_ == TokenType::T_COMMA)
        {
            NextToken();
        }

        items.emplace_back(expr, use_semicolon);

        // 如果分隔符后面是行尾，就结束
        if (IsStatementTerminator(current_token_.type_))
        {
            break;
        }
    }

    return new PrintStatement(items);
}

/*
    INPUT "prompt"; a, b
    INPUT a, b
*/
InputStatement *Parser::ParseInputStatement()
{
    LiteralString *prompt = nullptr;
    vector<VariableProxy *> variables;

    NextToken();
    if (current_token_.type_ == TokenType::T_STRING)
    {
        prompt = new LiteralString(current_token_.lexeme_);
        NextToken();

        if (current_token_.type_ != TokenType::T_SEMICOLON)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect ;, but get ", current_token_.lexeme_);
        }

        NextToken();
    }

    while (true)
    {
        if (current_token_.type_ == TokenType::T_EOL || current_token_.type_ == TokenType::T_EOF)
        {
            break;
        }
        if (current_token_.type_ == TokenType::T_COMMA)
        {
            NextToken();
            continue;
        }
        VariableProxy *var = LocalVariable();

        variables.push_back(var);
        NextToken();
    }

    return new InputStatement(prompt, variables);
}

IFStatement *Parser::ParseIFStatement()
{
    NextToken(); // 跳过 IF
    Expression *condition = ParseExpression();

    if (current_token_.type_ != TokenType::T_THEN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect THEN, but get ", current_token_.lexeme_);
    }
    NextToken(); // 跳过 THEN

    if (current_token_.type_ == TokenType::T_EOL)
    {
        // 多行 IF
        NextToken();
        std::vector<Line *> then_lines = ParseLines();
        std::vector<Line *> else_lines;
        if (current_token_.type_ == TokenType::T_ELSE)
        {
            NextToken();
            if (current_token_.type_ == TokenType::T_EOL)
                NextToken();
            else_lines = ParseLines();
        }
        if (current_token_.type_ != TokenType::T_END)
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect END, but get ", current_token_.lexeme_);
        NextToken();
        if (current_token_.type_ != TokenType::T_IF)
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect IF, but get ", current_token_.lexeme_);
        NextToken();
        return new IFStatement(condition, then_lines, else_lines);
    }
    else
    {
        // 单行 IF，只允许一个 Statement
        Statement *then_stmt = ParseStatement();
        return new IFStatement(condition, {new Line({then_stmt})}, {});
    }
}

WhileStatement *Parser::ParseWhileStatement()
{
    NextToken(); // 跳过 WHILE
    auto expr = ParseExpression();
    if (expr->expr_type() != ExprType::IMMINT)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "while condition must be integer");
    }

    vector<Line *> lines;

    // 检查是单行还是多行 WHILE
    if (current_token_.type_ == TokenType::T_COLON)
    {
        // 单行 WHILE
        NextToken(); // 跳过冒号
        Statement *stmt = ParseStatement();
        if (stmt)
        {
            lines.push_back(new Line({stmt}));
        }
    }
    else if (current_token_.type_ == TokenType::T_EOL)
    {
        // 多行 WHILE
        NextToken(); // 跳过换行
        lines = ParseLines();
    }
    else
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect : or EOL, but get ", current_token_.lexeme_);
    }

    if (current_token_.type_ != TokenType::T_WEND)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect WEND, but get ", current_token_.lexeme_);
    }
    NextToken(); // 跳过 WEND

    return new WhileStatement(expr, lines);
}

GOTOStatement *Parser::ParseGOTOStatement(int callf)
{
    NextToken(); // 跳过 GOTO
    if (current_token_.type_ != TokenType::T_IDENTIFIER)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
    }

    string label = current_token_.lexeme_;
    NextToken(); // 跳过标识符

    return new GOTOStatement(label, callf);
}

/*
 *
 */
Expression *Parser::ParseExpression()
{
    return ParseOrExp();
}

Expression *Parser::ParseOrExp()
{
    Expression *left = ParseAndExp();
    while (current_token_.type_ == TokenType::T_OR)
    {
        Token op = current_token_;
        NextToken();
        Expression *right = ParseAndExp();
        left = new BinaryOperation(op, left, right);
        if (!left->is_type_accepted())
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "type mismatch in or expression");
        }
    }
    return left;
}

Expression *Parser::ParseAndExp()
{
    Expression *left = ParseNotExp();
    while (current_token_.type_ == TokenType::T_AND)
    {
        Token op = current_token_;
        NextToken();
        Expression *right = ParseNotExp();
        left = new BinaryOperation(op, left, right);
        if (!left->is_type_accepted())
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "type mismatch in and expression");
        }
    }
    return left;
}

Expression *Parser::ParseNotExp()
{
    if (current_token_.type_ == TokenType::T_NOT)
    {
        Token op = current_token_;
        NextToken();
        Expression *expr = ParseNotExp();
        return new UnaryOperation(op, expr);
    }
    return ParseRelExp();
}

Expression *Parser::ParseRelExp()
{
    Expression *left = ParseAddExp();
    while (current_token_.type_ == TokenType::T_EQ ||
           current_token_.type_ == TokenType::T_NEQ ||
           current_token_.type_ == TokenType::T_GT ||
           current_token_.type_ == TokenType::T_GEQ ||
           current_token_.type_ == TokenType::T_LT ||
           current_token_.type_ == TokenType::T_LEQ)
    {
        Token op = current_token_;
        NextToken();
        Expression *right = ParseAddExp();
        left = new BinaryOperation(op, left, right);
        if (!left->is_type_accepted())
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "type mismatch in rel expression");
        }
    }
    return left;
}

Expression *Parser::ParseAddExp()
{
    Expression *left = ParseMultExp();
    while (current_token_.type_ == TokenType::T_PLUS ||
           current_token_.type_ == TokenType::T_MINUS)
    {
        Token op = current_token_;
        NextToken();
        Expression *right = ParseMultExp();
        left = new BinaryOperation(op, left, right);
        if (!left->is_type_accepted())
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "type mismatch in add/minus expression");
        }
    }
    return left;
}

Expression *Parser::ParseMultExp()
{
    Expression *left = ParseUnaryExp();
    while (current_token_.type_ == TokenType::T_MULTIPLY ||
           current_token_.type_ == TokenType::T_DIVIDE ||
           current_token_.type_ == TokenType::T_MOD)
    {
        Token op = current_token_;
        NextToken();
        Expression *right = ParseUnaryExp();
        left = new BinaryOperation(op, left, right);
        if (!left->is_type_accepted())
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "type mismatch in mult/divide/mod expression");
        }
    }
    return left;
}

Expression *Parser::ParseUnaryExp()
{
    if (current_token_.type_ == TokenType::T_MINUS)
    {
        Token op = current_token_;
        NextToken();
        Expression *expr = ParseUnaryExp();
        if (expr->expr_type() == ExprType::VARSTRING)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "string type not support unary minus");
        }
        return new UnaryOperation(op, expr);
    }
    return ParsePrimary();
}

Expression *Parser::ParsePrimary()
{
    if (current_token_.type_ == TokenType::T_LPAREN)
    {
        NextToken();
        Expression *expr = ParseExpression();
        if (current_token_.type_ != TokenType::T_RPAREN)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect ), but get ", current_token_.lexeme_);
        }
        NextToken();
        return expr;
    }
    else if (current_token_.type_ == TokenType::T_INTEGER)
    {
        int num = current_token_.inum_;
        NextToken();
        return new Literal(num);
    }
    else if (current_token_.type_ == TokenType::T_FLOAT)
    {
        float num = current_token_.fnum_;
        NextToken();
        return new LiteralFloat(num);
    }
    else if (current_token_.type_ == TokenType::T_STRING)
    {
        std::string str = current_token_.lexeme_;
        NextToken();
        return new LiteralString(str);
    }
    else if (current_token_.type_ == TokenType::T_IDENTIFIER)
    {
        std::string id = current_token_.lexeme_;

        FunctionSymbol *func = top_->resolveFunction(id);
        ConstantSymbol *constant = top_->resolveConstant(id);
        VariableSymbol *var = top_->resolveVariable(id);

        if (func)
        {
            return ParseFunctionCall(false);
        }
        else if (constant)
        {
            NextToken();
            if (constant->getType() == ExprType::IMMINT)
            {
                return new Literal(constant->getValue().i);
            }
            else if (constant->getType() == ExprType::IMMFLOAT)
            {
                return new LiteralFloat(constant->getValue().f);
            }
            else if (constant->getType() == ExprType::CSTRING)
            {
                return new LiteralString(constant->getValue().s);
            }
        }
        else if (var)
        {
            return LocalVariable();
        }
        throw SyntaxException(current_token_.line_, current_token_.column_, "unexpected token: ", current_token_.lexeme_);
    }
    // return nullptr;
}

std::vector<Expression *> Parser::ParseExpressionList()
{
    std::vector<Expression *> exprs;
    exprs.push_back(ParseExpression());
    while (current_token_.type_ == TokenType::T_COMMA)
    {
        NextToken();
        exprs.push_back(ParseExpression());
    }
    return exprs;
}

// expressions
VariableProxy *Parser::LocalVariable()
{
    if (current_token_.type_ != TokenType::T_IDENTIFIER)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expected identifier, but get ", current_token_.lexeme_);
    }
    std::string id = current_token_.lexeme_;
    NextToken();
    // 处理类型后缀
    ExprType type = ReadType();

    std::vector<Expression *> indices;
    if (current_token_.type_ == TokenType::T_LPAREN)
    {
        NextToken();
        if (current_token_.type_ != TokenType::T_RPAREN)
        {
            indices = ParseExpressionList();
            for (auto index : indices)
            {
                if (index->expr_type() != ExprType::IMMINT)
                {
                    throw SyntaxException(current_token_.line_, current_token_.column_, "array index must be integer");
                }
            }
        }
        if (current_token_.type_ != TokenType::T_RPAREN)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect ), but get ", current_token_.lexeme_);
        }
        NextToken();
    }

    VariableSymbol *var = top_->resolveVariable(id);
    if (!var)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "undefined variable: ", id);
    }
    if (indices.size() > 0)
    {
        return new VariableProxy(var, indices);
    }
    return new VariableProxy(var);
}

FunctionDeclaration *Parser::ParseFunctionDeclare()
{
    // DECLARE FUNCTION Add(a%,b%)
    NextToken();
    if (current_token_.type_ != TokenType::T_FUNCTION)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect FUNCTION, but get ", current_token_.lexeme_);
    }
    NextToken();

    if (current_token_.type_ != TokenType::T_IDENTIFIER)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
    }
    std::string name = current_token_.lexeme_;

    NextToken();

    ExprType func_type = ReadType();

    if (current_token_.type_ != TokenType::T_LPAREN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect (, but get ", current_token_.lexeme_);
    }
    NextToken();

    vector<ExprType> plist;

    while (current_token_.type_ != TokenType::T_RPAREN)
    {
        if (current_token_.type_ != TokenType::T_IDENTIFIER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
        }
        NextToken();
        ExprType param_type = ReadType();
        plist.push_back(param_type);
        if (current_token_.type_ == TokenType::T_COMMA)
        {
            NextToken();
        }
    }

    NextToken();

    // FunctionSymbol* func = top_->resolveFunction(name);
    // FunctionSymbol* func = new FunctionSymbol(name, func_type, plist.size(), plist, {});
    FunctionSymbol *func = top_->defineFunction(name, func_type, plist.size(), plist);

    return new FunctionDeclaration(func);
}

Function *Parser::ParseFunction()
{
    // FUNCTION Add(a%,b%)
    NextToken();
    if (top_->getCurrentFunction())
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "cannot define function in function");
    }
    string name = current_token_.lexeme_;
    NextToken();
    ExprType func_type = ReadType();
    if (current_token_.type_ != TokenType::T_LPAREN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect (, but get ", current_token_.lexeme_);
    }
    NextToken();

    vector<ExprType> plist;
    // map<string, ExprType> params;
    // IStringIdent params;
    struct Param
    {
        string name;
        ExprType type;
    };
    vector<Param> params;

    while (current_token_.type_ != TokenType::T_RPAREN)
    {
        if (current_token_.type_ != TokenType::T_IDENTIFIER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
        }
        std::string param_name = current_token_.lexeme_;
        NextToken();
        ExprType param_type = ReadType();
        params.push_back({param_name, param_type});
        plist.push_back(param_type);
        if (current_token_.type_ == TokenType::T_COMMA)
        {
            NextToken();
        }
    }

    NextToken();

    FunctionSymbol *func = top_->defineFunction(name, func_type, plist.size(), plist);
    if (!func)
    {
        // 如果定义过函数，但类型不匹配
        throw SyntaxException(current_token_.line_, current_token_.column_, "function type mismatch");
    }

    // function[p]->CompIt();

    // 进入函数作用域
    EnterScope();

    top_->setCurrentFunction(func);

    for (int i = params.size() - 1, p = 12; i >= 0; i--, p += 4)
    {
        //     func
        top_->defineVariable(params[i].name, params[i].type, {}, p);
    }

    top_->setStackp(0);

    top_->defineVariable(name, func_type, {}); // 注册返回值

    vector<Line *> lines = ParseLines();

    // func->setStackp(top_->getStackp());

    LeaveScope();

    // top_->setCurrentFunction(nullptr);

    if (current_token_.type_ != TokenType::T_END)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect END, but get ", current_token_.lexeme_);
    }

    NextToken();

    if (current_token_.type_ != TokenType::T_FUNCTION)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect FUNCTION, but get ", current_token_.lexeme_);
    }
    NextToken();

    return new Function(func, lines);
}

FileStatement *Parser::ParseFileStatement()
{
    // mode: 0: open, 1: put, 2: get, 3: close
    int mode = 0;
    if (current_token_.type_ == TokenType::T_OPEN)
    {
        mode = 0;
        NextToken();

        Expression *filename = nullptr;

        if (current_token_.type_ == TokenType::T_STRING)
        {
            filename = new LiteralString(current_token_.lexeme_);
            NextToken();
        }
        else if (current_token_.type_ == TokenType::T_IDENTIFIER)
        {
            filename = LocalVariable();
        }
        else
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect string or identifier, but get ", current_token_.lexeme_);
        }

        if (current_token_.type_ != TokenType::T_FOR)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect FOR, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_BINARY)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect binary, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_AS)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect AS, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_SHARP)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect #, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_INTEGER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer, but get ", current_token_.lexeme_);
        }
        int file_number = current_token_.inum_;
        NextToken();

        return new FileStatement(file_number, filename, mode);
    }
    else if (current_token_.type_ == TokenType::T_PUT)
    {
        mode = 1;
        Expression *input = nullptr;
        NextToken();
        if (current_token_.type_ != TokenType::T_SHARP)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect #, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_INTEGER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer, but get ", current_token_.lexeme_);
        }
        int file_number = current_token_.inum_;
        NextToken();
        if (current_token_.type_ != TokenType::T_COMMA)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect , but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ == TokenType::T_INTEGER)
        {
            input = new Literal(current_token_.inum_);
            NextToken();
            return new FileStatement(file_number, input, mode);
        }
        else if (current_token_.type_ == TokenType::T_FLOAT)
        {
            input = new LiteralFloat(current_token_.fnum_);
            NextToken();
            return new FileStatement(file_number, input, mode);
        }
        else if (current_token_.type_ == TokenType::T_STRING)
        {
            input = new LiteralString(current_token_.lexeme_);
            NextToken();
            return new FileStatement(file_number, input, mode);
        }
        else if (current_token_.type_ == TokenType::T_IDENTIFIER)
        {
            input = LocalVariable();
            return new FileStatement(file_number, input, mode);
        }
        else
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer, float, string or identifier, but get ", current_token_.lexeme_);
        }
    }
    else if (current_token_.type_ == TokenType::T_GET)
    {
        mode = 2;
        Expression *value = nullptr;
        NextToken();
        if (current_token_.type_ != TokenType::T_SHARP)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect #, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_INTEGER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer, but get ", current_token_.lexeme_);
        }
        int file_number = current_token_.inum_;
        NextToken();
        if (current_token_.type_ != TokenType::T_COMMA)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect , but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_IDENTIFIER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
        }
        value = LocalVariable();
        return new FileStatement(file_number, value, mode);
    }
    else if (current_token_.type_ == TokenType::T_CLOSE)
    {
        mode = 3;
        NextToken();
        if (current_token_.type_ != TokenType::T_SHARP)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect #, but get ", current_token_.lexeme_);
        }
        NextToken();
        if (current_token_.type_ != TokenType::T_INTEGER)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer, but get ", current_token_.lexeme_);
        }
        int file_number = current_token_.inum_;
        NextToken();
        return new FileStatement(file_number, nullptr, mode);
    }
}

VASMStatement *Parser::ParseVASMStatement()
{
    NextToken();
    if (current_token_.type_ != TokenType::T_LPAREN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect (, but get ", current_token_.lexeme_);
    }
    NextToken();
    string code = current_token_.lexeme_;
    NextToken();
    if (current_token_.type_ != TokenType::T_RPAREN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect ), but get ", current_token_.lexeme_);
    }
    NextToken();
    return new VASMStatement(code);
}

FunctionCall *Parser::ParseFunctionCall(bool is_statement)
{
    FunctionSymbol *func = top_->resolveFunction(current_token_.lexeme_);
    if (!func)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "undefined function: ", current_token_.lexeme_);
    }
    NextToken();
    ExprType type = ReadType();
    if (type != func->getType())
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "function call return type mismatch");
    }

    vector<Expression *> args;
    if (current_token_.type_ != TokenType::T_LPAREN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect (, but get ", current_token_.lexeme_);
    }
    NextToken();
    if (current_token_.type_ != TokenType::T_RPAREN)
    {
        args = ParseExpressionList();
    }
    if (args.size() != func->getParamCount())
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "function call parameter count mismatch");
    }
    for (int i = 0; i < args.size(); i++)
    {
        int k = 1;
        if (args[i]->expr_type() == ExprType::IMMINT && func->getParamType(i) != ExprType::VARINT)
        {
            k = 0;
        }
        else if (args[i]->expr_type() == ExprType::IMMFLOAT && func->getParamType(i) != ExprType::VARFLOAT)
        {
            k = 0;
        }
        else if ((args[i]->expr_type() == ExprType::VARSTRING || args[i]->expr_type() == ExprType::CSTRING) && func->getParamType(i) != ExprType::VARSTRING)
        {
            k = 0;
        }
        if (k == 0)
        {
            throw SyntaxException(current_token_.line_, current_token_.column_, "function call parameter type mismatch");
        }
    }

    if (current_token_.type_ != TokenType::T_RPAREN)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect ), but get ", current_token_.lexeme_);
    }
    NextToken();
    return new FunctionCall(func, args, is_statement);
}

// LOADPTR STATIC_INT COLOR
LoadPtrStatement *Parser::ParseLoadPtrStatement()
{
    NextToken();
    if (current_token_.type_ != TokenType::T_IDENTIFIER)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
    }
    string target_name = current_token_.lexeme_;

    NextToken();

    ExprType type = ReadType();

    VariableSymbol *target = top_->resolveVariable(target_name);
    if (!target)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "undefined variable: ", target_name);
    }

    if (type != target->getType())
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "variable type mismatch: ", target_name);
    }

    // TODO 这里检查
    if (type != ExprType::VARINT)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect integer variable, but get ", target_name);
    }

    if (current_token_.type_ != TokenType::T_IDENTIFIER)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "expect identifier, but get ", current_token_.lexeme_);
    }
    string source_name = current_token_.lexeme_;

    NextToken();

    ExprType source_type = ReadType();

    VariableSymbol *source = top_->resolveVariable(source_name);
    if (!source)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "undefined variable: ", source_name);
    }

    if (source_type != source->getType())
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "variable type mismatch: ", source_name);
    }

    return new LoadPtrStatement(new VariableProxy(target), new VariableProxy(source));
}

ClsStatement *Parser::ParseClsStatement()
{
    NextToken();
    return new ClsStatement();
}

ReturnStatement *Parser::ParseReturnStatement()
{
    NextToken();
    FunctionSymbol *func = top_->getCurrentFunction();
    if (func == nullptr)
    {
        throw SyntaxException(current_token_.line_, current_token_.column_, "return statement in main function");
    }

    return new ReturnStatement(func->getFuncName());
}

void Parser::EnterScope()
{
    top_ = new Scope(top_);
}

void Parser::LeaveScope()
{
    Scope *inner = top_;
    top_ = top_->getEnclosingScope();
}