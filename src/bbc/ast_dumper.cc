#include "ast_dumper.h"

void ASTDumper::VisitProgram(Program *node) {
    out_ << "program";
    begin_block();
    end_line();
    for(auto line: node->lines()){
        VisitLine(line);
        end_line();
    }
    end_block();
}

void ASTDumper::VisitLine(Line *node) {
    out_ << "line";
    begin_block();
    if(node->line_number() != 0) {
        end_line();
        out_ << "line_number = " << node->line_number();
    }
    if(node->label() != ""){
        end_line();
        out_ << "label = " << node->label();
    }
    end_line();
    for(auto statement: node->statements()){
        visit(statement);
    }
    end_block();
}

void ASTDumper::VisitVariableDeclaration(VariableDeclaration *node) {
    out_ << "variable declaration";
    begin_block();
    for (auto sym : node->variables()) {
        end_line();
        out_ << "name = " << sym->getName();
        end_line();
        out_ << "type = ";
        switch (sym->getType())
        {
        case ExprType::VARINT:
            out_ << "int";
            break;
        case ExprType::VARFLOAT:
            out_ << "float";
            break;
        case ExprType::VARSTRING:
            out_ << "string";
            break;
        default:
            break;
        }
        end_line();
        out_ << "mode = " << sym->getMode();
        if (sym->getMode() > 0) {  // 如果是数组
            end_line();
            out_ << "dimensions = [";
            const auto& dims = sym->getDims();
            for (size_t i = 0; i < dims.size(); ++i) {
                if (i > 0) out_ << ", ";
                out_ << dims[i];
            }
            out_ << "]";
        }
    }
    end_block();
}

void ASTDumper::VisitAssignVariable(AssignVariable *node) {
    out_ << "assign variable";
    begin_block();
    end_line();
    out_ << "target = ";
    out_ << node->target()->target()->getName();
    end_line();
    out_ << "value = ";
    visit(node->expr());
    end_block();
}

void ASTDumper::VisitVariableProxy(VariableProxy *node) {
    out_ << "variable " << node->target()->getName();
    if (node->target()->getMode() > 0) {
        out_ << "[";
        const auto& indices = node->indices();
        for (size_t i = 0; i < indices.size(); ++i) {
            if (i > 0) out_ << ", ";
            visit(indices[i]);
        }
        out_ << "]";
    }
    if(node->target()->getLevel() > 0) {
        out_ << " (spos = " << node->target()->getSpos() << ")";
    }
}

void ASTDumper::VisitGOTOStatement(GOTOStatement *node) {

}

void ASTDumper::VisitPrintStatement(PrintStatement *node) {
    out_ << "print";
    begin_block();
    end_line();
    for(int i = 0; i < node->items().size(); i++) {
        visit(node->items()[i].expr);
        end_line();
    }
    end_block();
}

void ASTDumper::VisitEndStatement(EndStatement *node) {
    out_ << "end";
}

void ASTDumper::VisitConstDeclaration(ConstDeclaration *node) {
    out_ << "const_declaration";
    begin_block();
    end_line();
    out_ << "name = " << node->constant()->getName();
    end_line();
    out_ << "value = ";
    switch (node->constant()->getType())
    {
    case ExprType::IMMINT:
        out_ << node->constant()->getValue().i;
        break;
    case ExprType::IMMFLOAT:
        out_ << node->constant()->getValue().f;
        break;
    case ExprType::CSTRING:
        out_ << node->constant()->getValue().s;
        break;
    }
    end_block();
}

void ASTDumper::VisitBinaryOperation(BinaryOperation *node) {
    // binary operation {
    out_ << "binary operation";
    begin_block();
    end_line();
    // operator =
    out_ << "operator = '" << Token::get_type_string(node->op().type_) << '\'';
    end_line();
    out_ << "left = ";
    visit(node->left());
    end_line();
    out_ << "right = ";
    visit(node->right());
    end_block();
}


void ASTDumper::VisitUnaryOperation(UnaryOperation *node) {
    out_ << "unary operation";
    begin_block();
    end_line();
    out_ << "operator = " << Token::get_type_string(node->op().type_);
    end_line();
    out_ << "expression = ";
    visit(node->expr());
    end_block();
}

void ASTDumper::VisitExpression(Expression *node) {
}

void ASTDumper::VisitWhileStatement(WhileStatement *node) {
    out_ << "while";
    begin_block();
    end_line();
    out_ << "condition = ";
    visit(node->condition());
    end_line();
    out_ << "body = ";
    begin_block();
    end_line();
    for(auto line: node->lines()){
        visit(line);
        end_line();
    }
    end_block();
}

void ASTDumper::VisitIFStatement(IFStatement *node) {
    out_ << "if";
    begin_block();
    end_line();
    out_ << "condition = ";
    visit(node->condition());
    end_line();
    out_ << "then = ";
    begin_block();
    end_line();
    for(auto line: node->then_lines()){
        visit(line);
        end_line();
    }
    end_block();
    if (node->HasElseStatement()) {
        end_line();
        out_ << "else = ";
        begin_block();
        end_line();
        for(auto line: node->else_lines()){
            visit(line);
            end_line();
        }
        end_block();
    }
    end_block();

}

void ASTDumper::VisitInputStatement(InputStatement *node) {
    out_ << "input";
    begin_block();
    end_line();
    out_ << "prompt = " << node->prompt();
    end_line();
    out_ << "variables = ";
    for(auto variable: node->variables()){
        out_ << variable->target()->getName();
        end_line();
    }
    end_block();
}

void ASTDumper::VisitLiteral(Literal *node) {
     out_ << "literal " << node->value();
}

void ASTDumper::VisitLiteralString(LiteralString *node) {
     out_ << "literal_string " << node->value();
}

void ASTDumper::VisitLiteralFloat(LiteralFloat *node) {
    out_ << "literal_float " << node->value();
}


void ASTDumper::VisitFunctionDeclaration(FunctionDeclaration *node) {
    out_ << "function_declaration";
    begin_block();
    end_line();
    out_ << "name = " << node->func()->getName();
    end_line();
    out_ << "type = ";
    switch (node->func()->getType())
    {
    case ExprType::VARINT:
        out_ << "int";
        break;
    case ExprType::VARFLOAT:
        out_ << "float";
        break;
    case ExprType::VARSTRING:
        out_ << "string";
        break;
    default:
        break;
    }
    end_block();
}


void ASTDumper::VisitFunction(Function* node) {
    out_ << "function";
    begin_block();
    end_line();
    out_ << "name = " << node->func()->getName();
    end_line();
    for(auto line: node->lines()){
        visit(line);
        end_line();
    }
    end_block();
}

void ASTDumper::VisitFunctionCall(FunctionCall *node) {
    out_ << "function_call";
    begin_block();
    end_line();
    out_ << "name = " << node->func()->getName();
    end_line();
    out_ << "args = ";
    for(auto arg: node->args()){
        visit(arg);
        end_line();
    }
    end_block();
}

void ASTDumper::VisitFileStatement(FileStatement *node) {
    out_ << "file_statement";
    begin_block();
    end_line();
    out_ << "mode = ";
    if(node->mode() == 0) {
        out_ << "open";
        end_line();
        out_ << "filename = ";
        visit(node->value());
        end_line();
        out_ << "file_number = " << node->file_number();
    }else if(node->mode() == 1 || node->mode() == 2) {
        if(node->mode() == 1) {
            out_ << "put";
        }else if(node->mode() == 2) {
            out_ << "get";
        }
        end_line();
        out_ << "file_number = " << node->file_number();
        end_line();
        out_ << "input_expr = ";
        visit(node->value());
    }else if(node->mode() == 3) {
        out_ << "close";
        end_line();
        out_ << "file_number = " << node->file_number();
    }
    end_block();
}

void ASTDumper::VisitVASMStatement(VASMStatement *node) {
    out_ << "vasm";
    begin_block();
    end_line();
    out_ << "code = " << node->code();
    end_block();
}

void ASTDumper::VisitLoadPtrStatement(LoadPtrStatement *node) {
    out_ << "loadptr";
    begin_block();
    end_line();
    out_ << "target = " << node->target()->target()->getName();
    end_line();
    out_ << "source = " << node->source()->target()->getName();
    end_block();
}

void ASTDumper::VisitClsStatement(ClsStatement *node) {
    out_ << "cls";
    begin_block();
    end_line();
    end_block();
}

void ASTDumper::VisitReturnStatement(ReturnStatement *node) {
    out_ << "return";
    begin_block();
    end_line();
    out_ << "func_name = " << node->func_name();
    end_block();
}