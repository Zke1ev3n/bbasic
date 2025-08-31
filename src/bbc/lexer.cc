#include "lexer.h"

#include <iostream>

#include "token.h"

//TODO 优化错误line/column
KeywordMap keywordMap{
    {"CONST",TokenType::T_CONST},
    {"DIM", TokenType::T_DIM},
    {"IF", TokenType::T_IF},
    {"THEN", TokenType::T_THEN},
    {"ELSE", TokenType::T_ELSE},
    {"GOTO", TokenType::T_GOTO},
    {"END", TokenType::T_END},
    {"RETURN", TokenType::T_RETURN},
    {"WHILE", TokenType::T_WHILE},
    {"WEND", TokenType::T_WEND},
    {"PRINT", TokenType::T_PRINT},
    {"INPUT", TokenType::T_INPUT},
    {"DATA", TokenType::T_DATA},
    {"READ", TokenType::T_READ},
    {"RESTORE", TokenType::T_RESTORE},
    {"DECLARE", TokenType::T_DECLARE},
    {"FUNCTION", TokenType::T_FUNCTION},
    {"SUB", TokenType::T_SUB},
    {"OPEN", TokenType::T_OPEN},
    {"FOR", TokenType::T_FOR},
    {"BINARY", TokenType::T_BINARY},
    {"AS", TokenType::T_AS},
    {"GET", TokenType::T_GET},
    {"PUT", TokenType::T_PUT},
    {"CLOSE", TokenType::T_CLOSE},
    {"AND", TokenType::T_AND},
    {"OR", TokenType::T_OR},
    {"NOT", TokenType::T_NOT},
    {"MOD", TokenType::T_MOD},
    {"VASM", TokenType::T_VASM},
    {"SHARED", TokenType::T_SHARED},
    {"LOADPTR", TokenType::T_LOADPTR},
    {"CLS", TokenType::T_CLS},
    {"CFLINE", TokenType::T_CFLINE}
};

inline bool is_identifier_part(int ch) { return isalnum(ch) || ch == '_'; }

inline string to_upper(string s) {
    for(char& c : s) {
        if(c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';
        }
    }
    return s;
}

//用 int 可以区分所有有效字符和 EOF，保证 lexer 在文件结尾时不会产生非法字符。
int Lexer::getc() {
    column_++;
    return fin_->get();
}

int Lexer::peek() {
    int c = fin_->peek();
    return c;
}

Token Lexer::Lex() {
    int c, c1;
    while ((c = getc()) != EOF && fin_->good()) {
        // 跳过空白
        if (c == ' ' || c == '\t') {
            while(((c = getc()) != EOF) && (c == ' ' || c == '\t'));
            if (c == EOF) break;
        }
        // check and skip comment
        if (c == '\'') {
            c = getc();
            while (c && !fin_->eof()) {
                c = getc();
                if (c == '\n') {
                    break;
                }
            }
            if (c == ' ' || c == '\t') {
                while((c = getc()) && (c == ' ' || c == '\t'));
            }
        }
        switch (c) {
            case '\n': {
                 // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_EOL, t_lexme, line_, column_);
                line_++;
                column_ = 0;
                return t;
            }
            case '+': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_PLUS, t_lexme, line_, column_);
                return t;
            }
            case '-': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_MINUS, t_lexme, line_, column_);
                return t;
            }
            case '*': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_MULTIPLY, t_lexme, line_, column_);
                return t;
            }
            case '/': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_DIVIDE, t_lexme, line_, column_);
                return t;
            }
            case ',': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_COMMA, t_lexme, line_, column_);
                return t;
            }
            case '(': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_LPAREN, t_lexme, line_, column_);
                return t;
            }
            case ')': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_RPAREN, t_lexme, line_, column_);
                return t;
            }
            case '[': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_LBRACKET, t_lexme, line_, column_);
                return t;
            }
            case ']': {
                std::string t_lexme;
                t_lexme.push_back(c);
                // token
                Token t(TokenType::T_RBRACKET, t_lexme, line_, column_);
                return t;
            }
            case '<': {
                std::string t_lexme;
                t_lexme.push_back((char)c);
                c1 = getc();
                if (c1 == EOF) {
                    Token t(TokenType::T_LT, t_lexme, line_, column_);
                    return t;
                }
                if (c1 == '=') {
                    t_lexme.push_back((char)c1);
                    Token t(TokenType::T_LEQ, t_lexme, line_, column_);
                    return t;
                } else if (c1 == '>') {
                    t_lexme.push_back((char)c1);
                    Token t(TokenType::T_NEQ, t_lexme, line_, column_);
                    return t;
                } else {
                    fin_->putback((char)c1);
                    column_--;
                    Token t(TokenType::T_LT, t_lexme, line_, column_);
                    return t;
                }
            }
            case '>':{
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                c1 = getc();
                if (c1 == '=') {
                    t_lexme.push_back(c1);
                    // token
                    Token t(TokenType::T_GEQ, t_lexme, line_, column_);
                    return t;
                }
                else {
                    fin_->putback(c1);
                    column_--;
                    // token
                    Token t(TokenType::T_GT, t_lexme, line_, column_);
                    return t;
                }

            }
            case '=': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_EQ, t_lexme, line_, column_);
                return t;
            }
            case '%': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_INTTYPE, t_lexme, line_, column_);
                return t;
            }
            case '!': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_FLOATTYPE, t_lexme, line_, column_);
                return t;
            }
            case '$': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_STRINGTYPE, t_lexme, line_, column_);
                return t;
            }
            case ':': {
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_COLON, t_lexme, line_, column_);
                return t;
            }
            case ';': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_SEMICOLON, t_lexme, line_, column_);
                return t;
            }
            case '\"': {
                // lexeme
                std::string t_lexme;
                //t_lexme.push_back(c);
                while ((c1 =getc()) && c1 != '\"') {
                        t_lexme.push_back(c1);
                }
                //t_lexme.push_back(c1);
                Token t(TokenType::T_STRING, t_lexme, line_, column_);
                return t;
            }
            case '#': {
                // lexeme
                std::string t_lexme;
                t_lexme.push_back(c);
                Token t(TokenType::T_SHARP, t_lexme, line_, column_);
                return t;
            }
            default: {
                if (c == EOF) break;
                if (c == '&' && (peek() == 'h' || peek() == 'H')) {
                    // 处理16进制数字
                    std::string t_lexme;
                    t_lexme.push_back(c);  // 保存 &
                    c1 = getc();  // 跳过 h/H
                    t_lexme.push_back(c1);
                    
                    // 读取16进制数字
                    bool has_hex = false;
                    while ((c1 = getc()) && isxdigit(c1)) {
                        t_lexme.push_back(c1);
                        has_hex = true;
                    }
                    
                    if (!has_hex) {
                        string err_lexme;
                        err_lexme.push_back(c);
                        err_lexme.push_back(peek());
                        Token t(TokenType::T_ILLEGAL, err_lexme, line_, column_);
                        return t;
                    }
                    
                    fin_->putback(c1);
                    column_--;
                    
                    // 将16进制字符串转换为整数
                    int iVal = 0;
                    sscanf(t_lexme.c_str() + 2, "%x", &iVal);  // 跳过 &h 或 &H
                    Token t(TokenType::T_INTEGER, t_lexme, iVal, line_, column_);
                    return t;
                }
                else if (isdigit(c)) { // a n constant or a x.y constant
                    // lexeme
                    std::string t_lexme;
                    t_lexme.push_back(c);
                    // numerical values are stored in these variables
                    int iVal = 0;
                    float xVal = 0.0;

                    int dot=0;
                    while ((c1 = getc()) && (isdigit(c1) || ( dot==0 && c1=='.'))) {
                        if (c1 =='.') dot=1;
                        t_lexme.push_back(c1);
                    }

                    fin_->putback(c1);
                    column_--;
                    if (!dot) {
                        sscanf(t_lexme.c_str(),"%d",&iVal);
                        Token t(TokenType::T_INTEGER, t_lexme, iVal, line_, column_);
                        return t;
                    }else{
                        sscanf(t_lexme.c_str(),"%f",&xVal);
                        Token t(TokenType::T_FLOAT, t_lexme, xVal, line_, column_);
                        return t;
                    }

                } else if (isalpha(c)) {
                    string t_lexme;
                    t_lexme.push_back(c);
                    while ((c1 = getc()) && is_identifier_part(c1)) {
                        t_lexme.push_back(c1);
                    }
                    fin_->putback(c1);
                    column_--;

                    if (keywordMap.find(to_upper(t_lexme)) != keywordMap.end()) {
                        // keyword detected
                        Token t(keywordMap[to_upper(t_lexme)], t_lexme, line_, column_);
                        return t;
                    } else {
                        Token t(TokenType::T_IDENTIFIER, t_lexme, line_, column_);
                        return t;
                    }
                }else {
                    string t_lexme;
                    t_lexme.push_back(c);
                    Token t(TokenType::T_ILLEGAL, t_lexme, line_, column_);
                    return t;
                }
            }
        }
    }
    // 文件结束时，始终返回 T_EOF
    return Token(TokenType::T_EOF, "", line_, column_);
}

Token Lexer::NextToken() {
    if(lookahead_.type_ != TokenType::T_EOF) {
        next_ = lookahead_;
        lookahead_.type_ = TokenType::T_EOF;
    }else{
        next_ = Lex();
    }
    return next_;
}

Token Lexer::LookAhead() {
    if(lookahead_.type_ == TokenType::T_EOF){
        lookahead_ = Lex();
    }
    return lookahead_;
}