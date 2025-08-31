#ifndef BBC_AST_H
#define BBC_AST_H

#include <vector>
#include <optional>
#include "token.h"
#include "symbol.h"

// class ASTDumper;

#define AST_NODE_LIST(V)   \
    V(Program)             \
    V(Line)                \
    V(VariableDeclaration) \
    V(FunctionDeclaration) \
    V(VariableProxy)       \
    V(AssignVariable)      \
    V(Expression)          \
    V(UnaryOperation)      \
    V(BinaryOperation)     \
    V(Literal)             \
    V(LiteralString)       \
    V(WhileStatement)      \
    V(GOTOStatement)       \
    V(IFStatement)         \
    V(PrintStatement)      \
    V(InputStatement)      \
    V(EndStatement)        \
    V(ConstDeclaration)    \
    V(LiteralFloat)        \
    V(Function)            \
    V(FunctionCall)        \
    V(FileStatement)       \
    V(VASMStatement)       \
    V(LoadPtrStatement)    \
    V(ClsStatement)        \
    V(ReturnStatement)     \

#define DEF_ENUM_AST_NODE_TYPE(type) type,
enum class ASTNodeType
{
    AST_NODE_LIST(DEF_ENUM_AST_NODE_TYPE)
};
#undef DEF_ENUM_AST_NODE_TYP

#define PROPERTY_GETTER(field) \
    decltype(field##_) field() const { return field##_; }

#define PROPERTY_CONST_REF_GETTER(field) \
    const decltype(field##_) &field() const { return field##_; }

class ASTNode
{
    ASTNodeType type_;

public:
    explicit ASTNode(ASTNodeType type) : type_(type) {}

    ASTNodeType type() const
    {
        return type_;
    }

    virtual ~ASTNode() = default;
};

// class ASTNode {
//     ASTNodeType type_;
// public:
//     explicit ASTNode(ASTNodeType type) : type_(type) { }

//     ASTNodeType type() const {
//         return type_;
//     }

//     virtual ~ASTNode() = default;
//     virtual void Accept(ASTVisitor* visitor) = 0;
// };

// #define IMPLEMENT_ACCEPT(type) \
//     void Accept(ASTVisitor* visitor) override { \
//         visitor->Visit##type(this); \
//     }

// 语句
class Statement : public ASTNode
{
public:
    explicit Statement(ASTNodeType type) : ASTNode(type) {}

    ~Statement() override = default;
};

class Line : public ASTNode
{
private:
    const std::vector<Statement *> statements_;
    int line_number_;
    string label_;

public:
    typedef std::vector<Statement *> list_type;

    Line(list_type statements, int line_number, string label) : ASTNode(ASTNodeType::Line), statements_(std::move(statements)), line_number_(line_number), label_(label) {}
    Line(list_type statements, string label) : ASTNode(ASTNodeType::Line), statements_(std::move(statements)), line_number_(0), label_(label) {}
    Line(list_type statements, int line_number) : ASTNode(ASTNodeType::Line), statements_(std::move(statements)), line_number_(line_number) {}
    Line(list_type statements) : ASTNode(ASTNodeType::Line), statements_(std::move(statements)), line_number_(0) {}

    // TODO 理解析构
    ~Line() final
    {
        for (auto stmt : statements_)
        {
            delete stmt;
        }
    }

    PROPERTY_GETTER(statements)
    PROPERTY_GETTER(line_number)
    PROPERTY_GETTER(label)
    // IMPLEMENT_ACCEPT(Line)
};

class Program : public ASTNode
{
private:
    // TODO 这里其实
    // Scope *belonging_scope_;
    vector<Line *> lines_;

public:
    explicit Program(vector<Line *> lines) : ASTNode(ASTNodeType::Program), lines_(std::move(lines)) {}

    // PROPERTY_GETTER(belonging_scope)
    ~Program() final
    {
        for (auto line : lines_)
        {
            delete line;
        }
    }

    PROPERTY_GETTER(lines)
    // IMPLEMENT_ACCEPT(Program)
};

class Expression : public ASTNode
{
protected:
    ExprType expr_type_;
    bool is_type_accepted_;

    // 不允许外部设置类型
    void SetType(ExprType expr_type) { expr_type_ = expr_type; }

public:
    explicit Expression(ASTNodeType type) : ASTNode(type), is_type_accepted_(true) {}

    virtual ~Expression() = default;

    // void SetType(ExprType expr_type) { expr_type_ = expr_type; }
    // ExprType expr_type() const { return expr_type_; }

    // 自定义类型推导方法
    // virtual ExprType InferType() const {
    //     return expr_type_;
    // }

    PROPERTY_GETTER(expr_type)
    PROPERTY_GETTER(is_type_accepted)
};

class UnaryOperation : public Expression
{
    Token op_;
    Expression *expr_;

public:
    UnaryOperation(Token op, Expression *expr) : Expression(ASTNodeType::UnaryOperation), op_(op), expr_(expr)
    {
        SetType(expr_->expr_type());
    }

    ~UnaryOperation() final
    {
        delete expr_;
    }

    PROPERTY_GETTER(op)

    PROPERTY_GETTER(expr)
    // IMPLEMENT_ACCEPT(UnaryOperation)
};

class BinaryOperation : public Expression
{
    Token op_;
    Expression *left_;
    Expression *right_;

public:
    explicit BinaryOperation(Token op, Expression *left, Expression *right)
        : Expression(ASTNodeType::BinaryOperation), op_(op), left_(left), right_(right)
    {
        // 如果是int和float的运算，
        // - 算术运算和逻辑运算返回的类型都为float
        // - 关系运算返回的都是int
        // -
        // 如果是string和string/int/float的运算
        // - 如果是+运算，则返回string
        // - 如果是比较运算，包括=,>,>=,<,<=，返回int
        // - 其他运算非法（比如—）
        // 根据操作符类型推导结果类型
        if (left_->expr_type() != right_->expr_type())
        {
            if ((left_->expr_type() == ExprType::IMMFLOAT && right_->expr_type() == ExprType::IMMINT) ||
                (left_->expr_type() == ExprType::IMMINT && right_->expr_type() == ExprType::IMMFLOAT))
            {
                switch (op_.type_)
                {
                case TokenType::T_PLUS:
                case TokenType::T_MINUS:
                case TokenType::T_MULTIPLY:
                case TokenType::T_DIVIDE:
                case TokenType::T_MOD:
                case TokenType::T_AND:
                case TokenType::T_OR:
                    SetType(ExprType::IMMFLOAT);
                    break;
                case TokenType::T_EQ:
                case TokenType::T_NEQ:
                case TokenType::T_GT:
                case TokenType::T_GEQ:
                case TokenType::T_LT:
                case TokenType::T_LEQ:
                    SetType(ExprType::IMMINT);
                    break;
                default:
                    is_type_accepted_ = false;
                    break;
                }
            }
            else if (left_->expr_type() == ExprType::VARSTRING || right_->expr_type() == ExprType::VARSTRING)
            {
                switch (op_.type_)
                {
                case TokenType::T_PLUS:
                    SetType(ExprType::VARSTRING);
                    break;
                case TokenType::T_EQ:
                case TokenType::T_NEQ:
                case TokenType::T_GT:
                case TokenType::T_GEQ:
                case TokenType::T_LT:
                case TokenType::T_LEQ:
                    SetType(ExprType::IMMINT);
                    break;
                default:
                    is_type_accepted_ = false;
                    break;
                }
            }
        }
        else
        {
            // 否则，结果类型为左操作数类型
            SetType(left_->expr_type());
        }
    }

    ~BinaryOperation() final
    {
        delete left_;
        delete right_;
    }

    PROPERTY_GETTER(op)

    PROPERTY_GETTER(left)

    PROPERTY_GETTER(right)
    // IMPLEMENT_ACCEPT(BinaryOperation)
};

class Literal : public Expression
{
protected:
    int value_;

public:
    explicit Literal(int value)
        : Expression(ASTNodeType::Literal), value_(value)
    {
        SetType(ExprType::IMMINT);
    }

    ~Literal() final = default;

    PROPERTY_GETTER(value)
    // IMPLEMENT_ACCEPT(Literal)
};

class LiteralFloat : public Expression
{
protected:
    float value_;

public:
    explicit LiteralFloat(float value)
        : Expression(ASTNodeType::LiteralFloat), value_(value)
    {
        SetType(ExprType::IMMFLOAT);
    }

    ~LiteralFloat() final = default;

    PROPERTY_GETTER(value)
    // IMPLEMENT_ACCEPT(LiteralFloat)
};

class LiteralString : public Expression
{
protected:
    string value_;

public:
    explicit LiteralString(string value)
        : Expression(ASTNodeType::LiteralString), value_(std::move(value))
    {
        SetType(ExprType::CSTRING);
    }

    ~LiteralString() final = default;

    PROPERTY_GETTER(value)
    // IMPLEMENT_ACCEPT(LiteralString)
};

class VariableProxy : public Expression
{
private:
    VariableSymbol *target_;
    std::vector<Expression *> indices_;

public:
    explicit VariableProxy(VariableSymbol *target)
        : Expression(ASTNodeType::VariableProxy), target_(target)
    {
        switch (target_->getType())
        {
        case ExprType::VARINT:
            SetType(ExprType::IMMINT);
            break;
        case ExprType::VARFLOAT:
            SetType(ExprType::IMMFLOAT);
            break;
        case ExprType::VARSTRING:
            SetType(ExprType::VARSTRING);
            break;
        default:
            break;
        }
    }

    VariableProxy(VariableSymbol *target, const std::vector<Expression *> &indices)
        : Expression(ASTNodeType::VariableProxy), target_(target), indices_(indices) {
        switch (target_->getType())
        {
        case ExprType::VARINT:
            SetType(ExprType::IMMINT);
            break;
        case ExprType::VARFLOAT:
            SetType(ExprType::IMMFLOAT);
            break;
        case ExprType::VARSTRING:
            SetType(ExprType::VARSTRING);
            break;
        default:
            break;
        }
        }

    ~VariableProxy() final
    {
        for (auto index : indices_)
        {
            delete index;
        }
    }

    void addIndex(Expression *index) { indices_.push_back(index); }

    PROPERTY_GETTER(target)
    PROPERTY_GETTER(indices)
    // IMPLEMENT_ACCEPT(VariableProxy)
};

class VariableDeclaration : public Statement
{
public:
    typedef std::vector<VariableSymbol *> list_type;

private:
    const list_type variables_;

public:
    explicit VariableDeclaration(list_type variables)
        : Statement(ASTNodeType::VariableDeclaration), variables_(std::move(variables)) {}

    ~VariableDeclaration() override = default;

    PROPERTY_CONST_REF_GETTER(variables)
    // IMPLEMENT_ACCEPT(VariableDeclaration)
};

class AssignVariable : public Statement
{
private:
    VariableProxy *target_;
    // vector<Expression*> indexes_;
    Expression *expr_;

public:
    explicit AssignVariable(VariableProxy *target, Expression *expr)
        : Statement(ASTNodeType::AssignVariable), target_(target), expr_(expr) {}

    ~AssignVariable() override = default;

    PROPERTY_GETTER(target)

    PROPERTY_GETTER(expr)
    // IMPLEMENT_ACCEPT(AssignVariable)
};

class IFStatement : public Statement
{
    Expression *condition_;
    vector<Line *> then_lines_;
    vector<Line *> else_lines_;

public:
    IFStatement(Expression *condition, vector<Line *> then_lines, vector<Line *> else_lines)
        : Statement(ASTNodeType::IFStatement),
          condition_(condition),
          then_lines_(std::move(then_lines)),
          else_lines_(std::move(else_lines)) {}

    ~IFStatement() final
    {
        delete condition_;
        for (auto line : then_lines_)
            delete line;
        for (auto line : else_lines_)
            delete line;
    }

    bool HasElseStatement() const
    {
        return !else_lines_.empty();
    }

    PROPERTY_GETTER(condition)

    PROPERTY_GETTER(then_lines)

    PROPERTY_GETTER(else_lines)
    // IMPLEMENT_ACCEPT(IFStatement)
};

class WhileStatement : public Statement
{
    Expression *condition_;
    vector<Line *> lines_;

public:
    WhileStatement(Expression *condition, vector<Line *> lines) : Statement(ASTNodeType::WhileStatement),
                                                                  condition_(std::move(condition)), lines_(std::move(lines)) {}

    ~WhileStatement() final
    {
        delete condition_;
        for (auto line : lines_)
        {
            delete line;
        }
    }

    PROPERTY_GETTER(condition)

    PROPERTY_GETTER(lines)
    // IMPLEMENT_ACCEPT(WhileStatement)
};

class GOTOStatement : public Statement
{
    int callf_;
    string label_;

public:
    GOTOStatement(string label, int callf) : Statement(ASTNodeType::GOTOStatement), label_(label), callf_(callf) {}

    ~GOTOStatement() final
    {
    }

    PROPERTY_GETTER(callf)
    PROPERTY_GETTER(label)
    // IMPLEMENT_ACCEPT(GOTOStatement)
};

class PrintStatement : public Statement
{
public:
    struct PrintItem
    {
        Expression *expr;
        bool use_semicolon;
        PrintItem(Expression *e, bool semi) : expr(e), use_semicolon(semi) {}
    };

private:
    vector<PrintItem> items_;

public:
    explicit PrintStatement(const vector<PrintItem> &items)
        : Statement(ASTNodeType::PrintStatement), items_(items) {}

    ~PrintStatement() override
    {
        for (auto &item : items_)
        {
            delete item.expr;
        }
    }

    const vector<PrintItem> &items() const { return items_; }
    // IMPLEMENT_ACCEPT(PrintStatement)
};

class InputStatement : public Statement
{
    LiteralString *prompt_;
    vector<VariableProxy *> variables_;

public:
    InputStatement(LiteralString *prompt, vector<VariableProxy *> variables) : Statement(ASTNodeType::InputStatement),
                                                                               prompt_(prompt), variables_(std::move(variables)) {}

    ~InputStatement() final
    {
        delete prompt_;
        for (auto variable : variables_)
            delete variable;
    }

    PROPERTY_GETTER(prompt)

    PROPERTY_GETTER(variables)
    // IMPLEMENT_ACCEPT(InputStatement)
};

class EndStatement : public Statement
{
public:
    EndStatement() : Statement(ASTNodeType::EndStatement) {}
    ~EndStatement() {}
    // IMPLEMENT_ACCEPT(EndStatement)
};

class ConstDeclaration : public Statement
{
private:
    const ConstantSymbol *constant_;

public:
    explicit ConstDeclaration(ConstantSymbol *constanst)
        : Statement(ASTNodeType::ConstDeclaration), constant_(constanst) {}

    ~ConstDeclaration() override = default;

    PROPERTY_CONST_REF_GETTER(constant)
    // IMPLEMENT_ACCEPT(ConstDeclaration)
};

class FunctionDeclaration : public Statement
{
    FunctionSymbol *func_;

public:
    explicit FunctionDeclaration(FunctionSymbol *func)
        : Statement(ASTNodeType::FunctionDeclaration), func_(func) {}

    ~FunctionDeclaration() override = default;

    PROPERTY_GETTER(func)
    // IMPLEMENT_ACCEPT(FunctionDeclaration)
};

class Function : public Statement
{
    FunctionSymbol *func_;
    vector<Line *> lines_;

public:
    explicit Function(FunctionSymbol *func, vector<Line *> lines)
        : Statement(ASTNodeType::Function), func_(func), lines_(std::move(lines)) {}

    ~Function() final
    {
        for (auto line : lines_)
        {
            delete line;
        }
    }

    PROPERTY_GETTER(func)
    PROPERTY_GETTER(lines)
};

class FunctionCall : public Statement, public Expression
{
    FunctionSymbol *func_;
    vector<Expression *> args_;
    bool is_statement_;

public:
    FunctionCall(FunctionSymbol *func, vector<Expression *> args, bool is_statement) : Statement(ASTNodeType::FunctionCall), Expression(ASTNodeType::FunctionCall), func_(func), args_(std::move(args)), is_statement_(is_statement)
    {
        switch (func_->getType())
        {
        case ExprType::VARINT:
            SetType(ExprType::IMMINT);
            break;
        case ExprType::VARFLOAT:
            SetType(ExprType::IMMFLOAT);
            break;
        case ExprType::VARSTRING:
            SetType(ExprType::VARSTRING);
            break;
        default:
            break;
        }
    }

    ~FunctionCall() final
    {
        for (auto arg : args_)
        {
            delete arg;
        }
    }

    PROPERTY_GETTER(func)
    PROPERTY_GETTER(args)
    PROPERTY_GETTER(is_statement)
    // IMPLEMENT_ACCEPT(FunctionCall)
};

class FileStatement : public Statement
{
    //OPEN/PUT/GET/CLOSE
    int mode_;
    int file_number_;
    // union Value {
    //     int i;
    //     float f;
    //     const char* s;
    //     VariableSymbol *var;
    //     Value() : i(0) {} // 默认初始化
    // } value_;
    Expression *value_;

public:
    //OPEN/PUT/GET
    FileStatement(int file_number, Expression *value, int mode) 
        : Statement(ASTNodeType::FileStatement), file_number_(file_number), mode_(mode), value_(value) {}

    PROPERTY_GETTER(file_number)
    PROPERTY_GETTER(mode)
    PROPERTY_GETTER(value)
    // IMPLEMENT_ACCEPT(FileStatement)
};

class VASMStatement : public Statement
{
    string code_;

public:
    VASMStatement(string code) : Statement(ASTNodeType::VASMStatement), code_(std::move(code)) {}

    ~VASMStatement() override = default;
    PROPERTY_GETTER(code)
    // IMPLEMENT_ACCEPT(VASMStatement)
};

class LoadPtrStatement : public Statement
{
    VariableProxy *target_;
    VariableProxy *source_;

public:
    LoadPtrStatement(VariableProxy *target, VariableProxy *source) : Statement(ASTNodeType::LoadPtrStatement), target_(target), source_(source) {}

    ~LoadPtrStatement() override = default;

    PROPERTY_GETTER(target)
    PROPERTY_GETTER(source)
    // IMPLEMENT_ACCEPT(LoadPtrStatement)
};

class ClsStatement : public Statement
{
public:
    ClsStatement() : Statement(ASTNodeType::ClsStatement) {}
    ~ClsStatement() override = default;
    // IMPLEMENT_ACCEPT(ClsStatement)
};

class ReturnStatement : public Statement
{
    string func_name_;
public:
    ReturnStatement(string func_name) : Statement(ASTNodeType::ReturnStatement), func_name_(func_name) {}
    ~ReturnStatement() override = default;

    PROPERTY_GETTER(func_name)
};

// 访问者模式
template <class Visitor>
class ASTVisitor
{
protected:
    Visitor *impl()
    {
        return static_cast<Visitor *>(this);
    }

public:
    void visit(ASTNode *node)
    {
        impl()->visit(node);
    }
};

#define DECLARE_VISIT(type) \
    void Visit##type(type *node);

#define DECLARE_VISIT_METHODS \
    AST_NODE_LIST(DECLARE_VISIT)

#define GENERATE_VISIT_CASE(type) \
    case ASTNodeType::type:       \
        return this->impl()->Visit##type(dynamic_cast<type *>(node));

#define GENERATE_AST_VISITOR_SWITCH()      \
    switch (node->type())                  \
    {                                      \
        AST_NODE_LIST(GENERATE_VISIT_CASE) \
    }

#define DEFINE_AST_VISITOR_SUBCLASS_MEMBERS() \
    void visit(ASTNode *node)                 \
    {                                         \
        GENERATE_AST_VISITOR_SWITCH()         \
    }

#endif // BBC_AST_H