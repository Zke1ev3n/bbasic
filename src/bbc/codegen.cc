#include "ast.h"
#include "codegen.h"
#include "exception.h"
#include "token.h"
#include <sstream>
#include <iomanip>

using namespace std;

void CodeGen::VisitProgram(Program *node)
{
    // 生成程序头
    long label = LABEL_ID++;
    long failed = LABEL_ID++;
    long def = LABEL_ID++;
    int i, j;

    output_ << Utils::FormatString("CALL LABEL%d ; For initialization\n", label);
    output_ << "\n;================ MAIN PROG ==================\n";
    for (auto line : node->lines())
    {
        VisitLine(line);
    }

    // // TODO 这里调用waitkey()等待结束
    // output_ << "CALL FINT_WAITKEY\n";
    // output_ << "CAL int ADD rs,0\n";

    output_ << "EXIT\n";

    // TODO export func
    // TODO DATA
    output_ << "\n;================ FUNCTIONS ==================\n";

    for (const auto &func_stream : function_streams_)
    {
        output_ << func_stream.str();
    }

    // // TODO 这里手动添加waitkey()
    // output_ << ";(FINT_WAITKEY) Function\n";
    // output_ << ";parcount=0\n";
    // output_ << "FINT_WAITKEY:\n";
    // output_ << "PUSH rb\n";
    // output_ << "LD int rb,rs\n";
    // output_ << "CAL int ADD rs,-4\n";
    // output_ << "; This is a comment line\n";
    // output_ << "OUT 39,0\n";
    // output_ << "LD int [rb],r3\n";
    // output_ << "FINT_WAITKEY_EXIT:\n";
    // output_ << "LD int r3,[rb]\n";
    // output_ << "LD int rs,rb\n";
    // output_ << "POP rb\n";
    // output_ << "RET\n";
    // output_ << "; END FUN FINT_WAITKEY\n";

    output_ << "\n;================ Init Code ==================\n";
    output_ << Utils::FormatString("LABEL%d:\n", label);
    for (i = 0; i < global_vars_.size(); i++)
    {
        // TODO 这里类型是ES_CSTRING
        if (global_vars_[i]->getType() == ExprType::CSTRING)
        {
            output_ << Utils::FormatString("LD dword [%s],CS_%s\n", global_vars_[i]->getVarName().c_str(), global_vars_[i]->getVarName().c_str());
        }
        else if (global_vars_[i]->getType() == ExprType::VARSTRING)
        {
            if (global_vars_[i]->getMode() == 0)
            {
                output_ << Utils::FormatString("IN [%s],2\n", global_vars_[i]->getVarName().c_str());
            }
            else
            {
                int k;
                // 字符串数组
                for (k = 0; k < global_vars_[i]->getSize(); k++)
                {
                    output_ << Utils::FormatString("LD int r0,%s\n", global_vars_[i]->getVarName().c_str());
                    output_ << Utils::FormatString("LD int r1,%d\n", k);
                    output_ << Utils::FormatString("CAL int MUL r1,4\n");
                    output_ << Utils::FormatString("CAL int ADD r0,r1\n");
                    output_ << "IN [r0],2\n";
                }
            }
        }
    }

    output_ << "RET\n";
    output_ << Utils::FormatString("LABEL%d:\n", failed);
    output_ << "EXIT\n";
    output_ << "\n; Declaration:\n";
    output_ << Utils::FormatString("LABEL%d:\n", def);
    for (i = 0; i < global_vars_.size(); i++)
        switch (global_vars_[i]->getType())
        {
        case ExprType::VARINT:
        case ExprType::VARFLOAT:
        case ExprType::VARSTRING:
            if (global_vars_[i]->getMode() == 0)
                output_ << Utils::FormatString("DATA %s dword 0\n", global_vars_[i]->getVarName().c_str());
            else
            {
                output_ << Utils::FormatString("DATA %s dword 0\n", global_vars_[i]->getVarName().c_str());
                output_ << Utils::FormatString(".BLOCK %d 0\n", global_vars_[i]->getSize() * 4);
            }
            break;
        case ExprType::CSTRING:
            j = strings_.Index(i);
            output_ << Utils::FormatString("DATA %s dword 0\n", global_vars_[i]->getVarName().c_str());
            output_ << Utils::FormatString("DATA CS_%s char \"%s\",0\n", global_vars_[i]->getVarName().c_str(), strings_.String(j));
            break;
        }
}

void CodeGen::VisitVariableDeclaration(VariableDeclaration *node)
{
    for (auto var : node->variables())
    {
        if (var->getLevel() == 0)
        {
            // global_vars_.push_back(var);
            bool found = false;
            for(auto v : global_vars_) {
                if(v == var) {
                    found = true;
                    break;
                }
            }
            if(!found) {
                global_vars_.push_back(var);
            }
        }
    }
}

void CodeGen::visitRightValue(VariableProxy *node)
{
    auto var = node->target();
    if (var->getMode() == 0)
    {
        // TODO 处理函数内情况
        //  if(InStack) return;
        if (current_function_ != nullptr && var->getLevel() > 0)
        {
            output_ << Utils::FormatString("LD int r0,rb\n");
            output_ << Utils::FormatString("CAL int ADD r0,%d\n", var->getSpos());
            output_ << Utils::FormatString("PUSH [r0]\n");
        }
        else
        {
            output_ << Utils::FormatString("PUSH [%s]\n", var->getVarName().c_str());
        }
        if (var->getType() == ExprType::VARSTRING)
        {
            output_ << "POP r2\n";
            output_ << "IN r3,2\n";
            output_ << "IN r2,5\n";
            output_ << "PUSH r3\n";
        }
        return;
    }

    for (auto index : node->indices())
    {
        visit(index);
    }

    output_ << "POP r3\n";
    int j;
    for (j = var->getMode() - 1; j > 0; j--)
    {
        output_ << "POP r0\n";
        output_ << Utils::FormatString("CAL int MUL r0,%d\n", var->getDims()[j]);
        output_ << Utils::FormatString("CAL int ADD r3,r0\n");
    }
    output_ << Utils::FormatString("CMP dword r3,%d\n", var->getSize());
    output_ << Utils::FormatString("JPC B LABEL%d\n", LABEL_ID++);
    output_ << Utils::FormatString("LD int r3,%d\n", var->getSize() - 1);
    output_ << Utils::FormatString("LABEL%d:\n", LABEL_ID - 1);
    if (current_function_ != nullptr && var->getLevel() > 0)
    {
        output_ << Utils::FormatString("LD int r0,rb\n");
        output_ << Utils::FormatString("CAL int ADD r0,%d\n", var->getSpos());
    }
    else
        output_ << Utils::FormatString("LD int r0,%s\n", var->getVarName().c_str());
    output_ << Utils::FormatString("CAL int MUL r3,4\n");
    output_ << Utils::FormatString("CAL int ADD r0,r3\n");
    output_ << Utils::FormatString("PUSH [r0]\n");

    if (var->getType() == ExprType::VARSTRING)
    {
        output_ << "POP r2\n";
        output_ << "IN r3,2\n";
        output_ << "IN r2,5\n";
        output_ << "PUSH r3\n";
    }
}


//将变量的地址装载到R0中
void CodeGen::visitLeftValue(VariableProxy *node)
{
    auto var = node->target();
    if (var->getMode() > 0)
    {
        for (int i = 0; i < node->indices().size(); i++)
        {
            visit(node->indices()[i]);
            output_ << "POP r3\n";  // 表达式后接pop r3
            output_ << "PUSH r3\n"; // 将表达式结果压栈
        }
    }

    if (var->getMode() == 0)
        {
            //TODO 这里需要处理全局变量
            if (current_function_ != nullptr && node->target()->getLevel() > 0)
            {
                output_ << Utils::FormatString("LD int r0,rb\n");
                output_ << Utils::FormatString("CAL int ADD r0,%d\n", node->target()->getSpos());
            }
            else
            {
                output_ << Utils::FormatString("LD int r0, %s\n", node->target()->getVarName().c_str());
            }
        }
        else
        {
            output_ << "POP r1\n";
            for (int j = node->target()->getMode() - 1; j > 0; j--)
            {
                output_ << "POP r0\n";
                output_ << Utils::FormatString("CAL int MUL r0,%d\n", node->target()->getDims()[j]);
                output_ << Utils::FormatString("CAL int ADD r1,r0\n");
            }
            // TODO 这里是处理数组越界的情况，暂时不考虑
            //  stream_ << Utils::FormatString("CMP dword r1,%d\n", node->target()->target()->getSize());
            //  stream_ << Utils::FormatString("JPC B LABEL%d\n", LABEL_ID++);
            //  stream_ << Utils::FormatString("LD int r1,%d\n", node->target()->target()->getSize() - 1);
            //  stream_ << Utils::FormatString("LABEL%d:\n", LABEL_ID - 1);

            if (current_function_ != nullptr && node->target()->getLevel() > 0)
            {
                output_ << Utils::FormatString("LD int r0,rb\n");
                output_ << Utils::FormatString("CAL int ADD r0,%d\n", node->target()->getSpos());
            }
            else
            {
                output_ << Utils::FormatString("LD int r0, %s\n", node->target()->getVarName().c_str());
            }

            output_ << Utils::FormatString("CAL int MUL r1,4\n");
            output_ << Utils::FormatString("CAL int ADD r0,r1\n");
        }
}

// 变量压栈
// TODO 当压栈字符串数组时
void CodeGen::VisitVariableProxy(VariableProxy *node)
{
    visitRightValue(node);
}

void CodeGen::VisitLine(Line *node)
{
    string s = node->label();
    if (s != "")
    {
        // TODO 检测是否定义过
        if (labels_.Id((char *)s.c_str()) >= 0)
        {
            // TODO 错误处理, 或者在parser中处理
            return;
        }
        labels_.Add((char *)s.c_str(), node->line_number());

        // labels.Add(label.c_str(), node->)
        //         if (FunPoint==NULL) label.VarArg("LABEL_%s",s);
        //         else label.VarArg("LABEL_%s_%s",FunPoint->name.GetString(),s);
        //         Output<<label.GetString()<<":\n";
        string label;
        if (current_function_ == nullptr)
        {
            label = Utils::FormatString("LABEL_%s", s.c_str());
        }
        else
        {
            label = Utils::FormatString("LABEL_%s_%s", current_function_->getName().c_str(), s.c_str());
        }
        output_ << label << ":\n";
    }

    for (auto stmt : node->statements())
    {
        visit(stmt);
    }
}

void CodeGen::VisitConstDeclaration(ConstDeclaration *node)
{
    // if (node->constant()->getType() == ExprType::IMMINT)
    // {
    //     output_ << Utils::FormatString(";Consttant Declaration: %s=%d\n", node->constant()->getName().c_str(), node->constant()->getValue().i);
    // }
    // else if (node->constant()->getType() == ExprType::IMMFLOAT)
    // {
    //     output_ << Utils::FormatString(";Consttant Declaration: %s=%f\n", node->constant()->getName().c_str(), node->constant()->getValue().f);
    // }
    // else if (node->constant()->getType() == ExprType::CSTRING)
    // {
    //     output_ << Utils::FormatString(";Consttant Declaration: %s=\"%s\"\n", node->constant()->getName().c_str(), node->constant()->getValue().s);
    // }
}

void CodeGen::VisitPrintStatement(PrintStatement *node)
{
    for (auto item : node->items())
    {
        visit(item.expr);
        output_ << "POP r3\n";
        // TODO 优化这里的类型推导
        if (item.expr->expr_type() == ExprType::IMMINT)
        {
            output_ << "OUT 3, r3\n";
        }
        else if (item.expr->expr_type() == ExprType::IMMFLOAT)
        {
            output_ << "OUT 5, r3\n";
        }
        else if (item.expr->expr_type() == ExprType::VARSTRING || item.expr->expr_type() == ExprType::CSTRING)
        {
            //} else if(item.expr->expr_type() == ExprType::CSTRING) {
            output_ << "OUT 2, r3\n";
            output_ << "IN r3, 8\n";
        }
        if (item.use_semicolon)
        {
            output_ << Utils::FormatString("OUT 4, %d\n", ' '); // 分号打印空格
        }
    }
    output_ << Utils::FormatString("OUT 4, %d\n", '\n');
}

void CodeGen::VisitInputStatement(InputStatement *node)
{
    if (node->prompt() != nullptr)
    {
        visit(node->prompt());
        output_ << "POP r3\n";
        output_ << "OUT 2, r3\n";
        output_ << "IN r3, 8\n";
    }
    for (auto var : node->variables())
    {

        visitLeftValue(var);

        output_ << Utils::FormatString("OUT 4, %d\n", ':');
        switch (var->target()->getType())
        {
        case ExprType::VARINT:
            output_ << "OUT 10, 0\n";
            output_ << "LD int [r0], r3\n";
            break;
        case ExprType::VARFLOAT:
            output_ << "OUT 12, 0\n";
            output_ << "LD float [r0], r3\n";
            break;
        case ExprType::VARSTRING:
            output_ << "LD int r3, [r0]\n";
            output_ << "OUT 11, 0\n";
            break;
        }
    }
}

void CodeGen::VisitIFStatement(IFStatement *node)
{
    long LabelElse = LABEL_ID++;
    long LabelEndif = LABEL_ID++;
    output_ << ";IF Statement\n";
    visit(node->condition());
    output_ << "POP r3\n";
    ExprType type = node->condition()->expr_type();
    output_ << Utils::FormatString("CMP int r3,0\n");
    output_ << Utils::FormatString("JPC Z LABEL%ld\n", LabelElse);
    for (auto line : node->then_lines())
    {
        visit(line);
    }
    output_ << Utils::FormatString("JMP LABEL%ld\n", LabelEndif);
    output_ << Utils::FormatString("LABEL%ld:\t; Else\n", LabelElse);
    for (auto line : node->else_lines())
    {
        visit(line);
    }
    output_ << Utils::FormatString("LABEL%ld:\t; End of If\n", LabelEndif);
}

void CodeGen::VisitWhileStatement(WhileStatement *node)
{
    int wstart = LABEL_ID++;
    int wend = LABEL_ID++;
    output_ << Utils::FormatString("LABEL%d:\t; While code\n", wstart);
    visit(node->condition());
    output_ << "POP r3\n";
    output_ << "CMP int r3,0\n";
    output_ << Utils::FormatString("JPC Z LABEL%ld\n", wend);

    for (auto line : node->lines())
    {
        visit(line);
    }

    output_ << Utils::FormatString("JMP LABEL%d\n", wstart);
    output_ << Utils::FormatString("LABEL%d:\t; End of While\n", wend);
}

void CodeGen::VisitGOTOStatement(GOTOStatement *node)
{
    string label = Utils::FormatString("LABEL_%s", node->label().c_str());
    // if (FunPoint==NULL) label.VarArg("LABEL_%s",&Token.Text[0]);
    // else label.VarArg("LABEL_%s_%s",FunPoint->name.GetString(),&Token.Text[0]);
    output_ << "JMP " << label << "\n";
}

void CodeGen::VisitEndStatement(EndStatement *node)
{
    output_ << "EXIT\n";
}

void CodeGen::VisitAssignVariable(AssignVariable *node)
{
    
    visit(node->expr());
    // output_ << "POP r3\n"; // 表达式后接pop r3

    ExprType type = node->expr()->expr_type(); // 表达式类型

    // 加载变量地址
    visitLeftValue(node->target());


    bool found = false;
    for(auto var : global_vars_) {
        if(var == node->target()->target()) {
            found = true;
            break;
        }
    }

    //如果未声明变量且是全局变量，则添加到全局变量列表中
    if(!found && node->target()->target()->getLevel() == 0) {
        global_vars_.push_back(node->target()->target());
    }

    // 加载表达式的值
    output_ << "POP r3\n";

    if (node->target()->target()->getType() == ExprType::VARINT)
    {
        if (type == ExprType::IMMINT)
        {
            output_ << "LD int [r0], r3\n";
        }
        else if (type == ExprType::IMMFLOAT)
        {
            output_ << "IN [r0], 0\n";
        }
        else
        { // string -> int
            output_ << "IN [r0], 3\n";
            output_ << "IN r3, 8\n";
        }
    }
    else if (node->target()->target()->getType() == ExprType::VARFLOAT)
    {
        if (type == ExprType::IMMINT)
        {
            output_ << "IN [r0], 1\n";
        }
        else if (type == ExprType::IMMFLOAT)
        {
            output_ << "LD int [r0], r3\n";
        }
        else
        { // string -> float
            output_ << "IN [r0], 11\n";
            output_ << "IN r3, 8\n";
        }
    }
    else
    {
        if (type == ExprType::IMMINT)
        { // int -> string
            output_ << "LD int r2,[r0]\n";
            output_ << "IN r3,4\n";
        }
        else if (type == ExprType::IMMFLOAT)
        { // float -> string
            output_ << "LD int r2,[r0]\n";
            output_ << "IN r3,10\n";
        }
        else
        {
            output_ << "LD int r2,r3\n";
            output_ << "LD int r3,[r0]\n";
            output_ << "IN r3,5\n";
            output_ << "LD int r3,r2\n";
            output_ << "IN r3,8\n";
        }
    }
}

void CodeGen::VisitExpression(Expression *node)
{
    // 基类方法，不需要实现
    output_ << ";Expression\n";
}

void CodeGen::VisitUnaryOperation(UnaryOperation *node)
{

    visit(node->expr());
    output_ << "POP r1\n";
    output_ << "LD int r0,0\n";
    output_ << Utils::FormatString("CAL %s SUB r0,r1\n", (node->expr_type() == ExprType::IMMINT) ? "int" : "float");
    output_ << "PUSH r0\n";
}

void CodeGen::VisitBinaryOperation(BinaryOperation *node)
{
    string opr = "";
    string mode = "ERROR";

    visit(node->left());
    visit(node->right());
    output_ << "POP r1\n";
    output_ << "POP r0\n";

    if (node->left()->expr_type() != node->right()->expr_type())
    { // 当类型不一致时，生成类型转换代码
        if (node->left()->expr_type() == ExprType::IMMINT && node->right()->expr_type() == ExprType::IMMFLOAT)
        {
            output_ << "LD dword r3, r0\nIN r0, 1\n";
        }
        else if (node->left()->expr_type() == ExprType::IMMFLOAT && node->right()->expr_type() == ExprType::IMMINT)
        {
            output_ << "LD dword r3, r1\nIN r1, 1\n";
        }
        else if (node->left()->expr_type() == ExprType::VARSTRING && node->right()->expr_type() == ExprType::IMMINT)
        {
            output_ << "LD dword r3,r1\nIN r2,2\n"; // INT -> STRING
            output_ << "IN r3,4\nLD dword r1,r2\n";
        }
        else if (node->left()->expr_type() == ExprType::IMMINT && node->right()->expr_type() == ExprType::VARSTRING)
        {
            output_ << "LD dword r3,r0\nIN r2,2\n"; // INT -> STRING
            output_ << "IN r3,4\nLD dword r0,r2\n";
        }
        else if (node->left()->expr_type() == ExprType::VARSTRING && node->right()->expr_type() == ExprType::IMMFLOAT)
        {
            output_ << "LD dword r3,r1\nIN r2,2\n";
            output_ << "IN r3,10\nLD dword r1,r2\n";
        }
        else if (node->left()->expr_type() == ExprType::IMMFLOAT && node->right()->expr_type() == ExprType::VARSTRING)
        {
            output_ << "LD dword r3,r0\nIN r2,2\n";
            output_ << "IN r3,10\nLD dword r0,r2\n";
        }
        else
        {
            // TODO 报错
            return;
        }
    }

    // 计算表达式
    switch (node->op().type_)
    {
    case TokenType::T_PLUS:
        opr = "ADD";
        break;
    case TokenType::T_MINUS:
        opr = "SUB";
        break;
    case TokenType::T_MULTIPLY:
        opr = "MUL";
        break;
    case TokenType::T_DIVIDE:
        opr = "DIV";
        break;
    case TokenType::T_MOD:
        opr = "MOD";
        break;
    case TokenType::T_OR:
        opr = "ADD";
        break;
    case TokenType::T_AND:
        opr = "MUL";
        break;
    }

    if (opr != "" && node->expr_type() != ExprType::VARSTRING)
    {
        switch (node->expr_type())
        {
        case ExprType::IMMINT:
            mode = "int";
            break;
        case ExprType::IMMFLOAT:
            mode = "float";
            break;
        default:
            break;
        }
        output_ << Utils::FormatString("CAL %s %s r0,r1\n", mode.c_str(), opr.c_str());
        output_ << "PUSH r0\n";
        return;
    }

    if (node->expr_type() == ExprType::VARSTRING)
    { // 字符串运算
        output_ << "LD dword r3,r0\n";
        output_ << "LD dword r2,r1\n";
        switch (node->op().type_)
        {
        case TokenType::T_PLUS:
            output_ << "IN r1,6\n"; // 字符串连接
            output_ << "LD dword r3,r2\n";
            output_ << "IN r3,8\n"; // 删除第二个字符串
            output_ << "PUSH r0\n"; // 字符串如栈
            break;
        case TokenType::T_EQ:
        case TokenType::T_GT:
        case TokenType::T_GEQ:
        case TokenType::T_LT:
        case TokenType::T_LEQ:
            switch (node->op().type_)
            {
            case TokenType::T_EQ:
                mode = "NZ";
                break;
            case TokenType::T_LT:
                mode = "AE";
                break;
            case TokenType::T_LEQ:
                mode = "A";
                break;
            case TokenType::T_GT:
                mode = "BE";
                break;
            case TokenType::T_GEQ:
                mode = "B";
                break;
            }
            output_ << "IN r0,9\n"; // 字符串比较
            output_ << "CMP int r0,0\n";
            output_ << Utils::FormatString("JPC %s LABEL%ld\n", mode.c_str(), LABEL_ID);
            output_ << "PUSH 1\n";
            output_ << Utils::FormatString("JMP LABEL%ld\n", LABEL_ID + 1);
            output_ << Utils::FormatString("LABEL%ld:\n", LABEL_ID);
            output_ << "PUSH 0\n";
            output_ << Utils::FormatString("LABEL%ld:\n", LABEL_ID + 1);
            LABEL_ID += 2;
            output_ << "IN r3,9\n"; // 删除两个字符串
            output_ << "LD dword r3,r2\n";
            output_ << "IN r3,9\n";
            break;
        default:
            // TODO 报错
            break;
        }
        // TODO
        return;
    }

    switch (node->op().type_)
    {
    case TokenType::T_EQ:
        mode = "NZ";
        break;
    case TokenType::T_NEQ:
        mode = "Z";
        break;
    case TokenType::T_LT:
        mode = "AE";
        break;
    case TokenType::T_LEQ:
        mode = "A";
        break;
    case TokenType::T_GT:
        mode = "BE";
        break;
    case TokenType::T_GEQ:
        mode = "B";
        break;
    }
    output_ << Utils::FormatString("CMP %s r0,r1\n", (node->expr_type() == ExprType::IMMINT) ? "int" : "float");
    output_ << Utils::FormatString("JPC %s LABEL%ld\n", mode.c_str(), LABEL_ID);
    output_ << Utils::FormatString("PUSH 1\n");
    output_ << Utils::FormatString("JMP LABEL%ld\n", LABEL_ID + 1);
    output_ << Utils::FormatString("LABEL%ld:\n", LABEL_ID);
    output_ << Utils::FormatString("PUSH 0\n");
    output_ << Utils::FormatString("LABEL%ld:\n", LABEL_ID + 1);
    LABEL_ID += 2;
}

void CodeGen::VisitLiteral(Literal *node)
{
    output_ << Utils::FormatString("PUSH %ld\n", node->value());
}

void CodeGen::VisitLiteralFloat(LiteralFloat *node)
{
    // TODO 位模式转换
    float fvalue = node->value();
    long value = *((long *)&fvalue);
    output_ << Utils::FormatString("PUSH %ld \t; float value: %f\n", value, *(float *)&value);
}

void CodeGen::VisitLiteralString(LiteralString *node)
{
    int sid;
    string statics;
    statics = Utils::FormatString("CSTRING_%d", LABEL_ID++);

    // TODO 这里String在计算栈中的类型是INT
    // TODO 考虑在parser中处理
    global_vars_.push_back(new VariableSymbol(statics, ExprType::CSTRING));
    sid = global_vars_.size() - 1;
    // strings_[sid] = node->value();
    strings_.Add((char *)node->value().c_str(), sid);

    output_ << Utils::FormatString("PUSH [%s]\n", statics.c_str());

    output_ << "POP r2\n";
    output_ << "IN r3,2\n";
    output_ << "IN r2,5\n";
    output_ << "PUSH r3\n";
}

void CodeGen::VisitFunctionDeclaration(FunctionDeclaration *node)
{
    // TODO
    output_ << Utils::FormatString(";(Function %s)\n", node->func()->getFuncName().c_str());
}

void CodeGen::VisitFunction(Function *node)
{
    // TODO
    stringstream func_stream;

    std::stringstream *stream = output_.getBind();
    output_.bind(&func_stream);
    current_function_ = node->func();

    output_ << Utils::FormatString(";(Function %s)\n", node->func()->getFuncName().c_str());
    output_ << Utils::FormatString(";parcount=%d\n", node->func()->getParamCount());
    output_ << Utils::FormatString("%s:\n", node->func()->getFuncName().c_str());
    output_ << "PUSH rb\n";
    output_ << "LD int rb,rs\n";
    output_ << Utils::FormatString("CAL int ADD rs,%d\n", node->func()->getStackp());

    for (const auto &local : node->func()->getLocals())
    {
        if (local->getType() == ExprType::VARSTRING && local->getSpos() <= 0)
        {
            if (local->getMode() == 0)
            {
                output_ << Utils::FormatString("LD int r0,rb\n");
                output_ << Utils::FormatString("CAL int ADD r0,%d\n", local->getSpos());
                output_ << "IN [r0],2\n";
            }
            else
            {
                for (int k = 0; k < local->getSize(); k++)
                {
                    output_ << Utils::FormatString("LD int r0,rb\n");
                    output_ << Utils::FormatString("LD int r1,%d\n", k);
                    output_ << Utils::FormatString("CAL int MUL r1,4\n");
                    output_ << Utils::FormatString("CAL int ADD r0,%d\n", local->getSpos());
                    output_ << Utils::FormatString("CAL int ADD r0,r1\n");
                    output_ << "IN [r0],2\n";
                }
            }
        }
    }

    for (const auto &line : node->lines())
    {
        visit(line);
    }

    func_stream << Utils::FormatString("%s_EXIT:\n", node->func()->getFuncName().c_str());
    for (int j = 0; j < node->func()->getLocals().size(); j++)
    { // 释放字符串变量
        if (node->func()->getLocals()[j]->getType() == ExprType::VARSTRING && node->func()->getLocals()[j]->getSpos() != 0)
        {
            if (node->func()->getLocals()[j]->getMode() == 0)
            {
                output_ << Utils::FormatString("LD int r0,rb\n");
                output_ << Utils::FormatString("CAL int ADD r0,%d\n", node->func()->getLocals()[j]->getSpos());
                output_ << "LD int r3,[r0]\n";
                output_ << "IN r3,8\n";
            }
            else
            {
                for (int k = 0; k < node->func()->getLocals()[j]->getSize(); k++)
                {
                    output_ << Utils::FormatString("LD int r0,rb\n");
                    output_ << Utils::FormatString("LD int r1,%d\n", k);
                    output_ << Utils::FormatString("CAL int MUL r1,4\n");
                    output_ << Utils::FormatString("CAL int ADD r0,%d\n", node->func()->getLocals()[j]->getSpos());
                    output_ << Utils::FormatString("CAL int ADD r0,r1\n");
                    output_ << "LD int r3,[r0]\n";
                    output_ << "IN r3,8\n";
                }
            }
        }
    }
    output_ << Utils::FormatString("LD int r3,[rb]\n");
    output_ << Utils::FormatString("LD int rs,rb\n");
    output_ << "POP rb\n";
    output_ << "RET\n";
    output_ << Utils::FormatString("; END FUN %s\n\n", node->func()->getFuncName().c_str());

    function_streams_.push_back(std::move(func_stream));

    output_.bind(stream);
    current_function_ = nullptr;
}

void CodeGen::VisitFunctionCall(FunctionCall *node)
{
    for (auto arg : node->args())
    {
        visit(arg);
    }
    output_ << Utils::FormatString("CALL %s\n", node->func()->getFuncName().c_str());
    output_ << Utils::FormatString("CAL int ADD rs,%d\n", node->func()->getParamCount() * 4);
    //如果函数调用是表达式，则将结果压入栈中
    if(!node->is_statement()) {
        output_ << "PUSH r3\n";
    }
}

void CodeGen::VisitFileStatement(FileStatement *node) {
    if(node->mode() == 0) {
        // open
        output_ <<";open\n";
        visit(node->value());
        output_ << "POP r3\n";
        output_ << "LD int r0,1\n"; //打开方式参数，目前固定为1
        output_ << Utils::FormatString("LD int r1,%d\n", node->file_number());
        output_ << "Out 48,0\n";
    }else if(node->mode() == 1) {
        // put
        output_ <<";put\n";
        int put_mode = 16;
        visit(node->value());
        output_ << "POP r3\n";
        output_ << Utils::FormatString("LD int r1,%d\n", node->file_number());
        output_ << "LD int r2, 0x7FFFFFFF\n";
        if(node->value()->expr_type() == ExprType::IMMINT) {
            put_mode = 16;
        }else if(node->value()->expr_type() == ExprType::IMMFLOAT) {
            put_mode = 17;
        }else if(node->value()->expr_type() == ExprType::VARSTRING || node->value()->expr_type() == ExprType::CSTRING) {
            put_mode = 18;
        }
        output_ << Utils::FormatString("OUT 51, %d\n", put_mode);
    }else if(node->mode() == 2){
        //get
        output_ <<";get\n";
        int get_mode = 16;
        visitLeftValue((VariableProxy *)node->value());
        output_ << "LD int r3,[r0]\n";
        output_ << Utils::FormatString("LD int r1,%d\n", node->file_number());
        output_ << "LD int r2, 0x7FFFFFFF\n";
        if(node->value()->expr_type() == ExprType::IMMINT) {
            get_mode = 16;
        }else if(node->value()->expr_type() == ExprType::IMMFLOAT) {
            get_mode = 17;
        }else if(node->value()->expr_type() == ExprType::VARSTRING || node->value()->expr_type() == ExprType::CSTRING) {
            get_mode = 18;
        }
        output_ << Utils::FormatString("OUT 50, %d\n", get_mode);
    }else if(node->mode() == 3){
        output_ <<";close\n";
        output_ << Utils::FormatString("OUT 49, %d\n", node->file_number());
    }
}

void CodeGen::VisitVASMStatement(VASMStatement *node) {
    output_ << Utils::FormatString("%s\t;Inline VAsm\n", node->code().c_str());
}

void CodeGen::VisitLoadPtrStatement(LoadPtrStatement *node) {
    visitLeftValue(node->target());
    output_ << "PUSH r0\n";
    visitLeftValue(node->source());
    output_ << "POP r1\n";
    output_ << "LD int [r1], r0\n";
}

void CodeGen::VisitClsStatement(ClsStatement *node) {
    output_ << "OUT 35, 0\n";
}

void CodeGen::VisitReturnStatement(ReturnStatement *node) {
    // output_ << "LD int r3,[rb]\n";
    // output_ << "LD int rs,rb\n";
    // output_ << "POP rb\n";

    //这里原来的
    // output_ << "RET\n";

    output_ << Utils::FormatString("JMP %s_EXIT\n", node->func_name().c_str());
}
