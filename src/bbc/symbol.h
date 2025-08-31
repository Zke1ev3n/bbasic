//
// Created by liangyulin on 2021/9/6.
//

#ifndef BBASIC_SYMBOL_H
#define BBASIC_SYMBOL_H
#include <string>
#include <variant>
#include <vector>
using namespace std;

// 表达式类型
enum class ExprType {
    IMMINT,     // 整型字面量
    IMMFLOAT,   // 浮点型字面量
    CSTRING,    // 字符串字面量
    VARINT,     // 整型变量
    VARFLOAT,   // 浮点型变量
    VARSTRING   // 字符串变量
};

// 变量类型
//TODO 后续需要改进变量类型
// enum {
//     VarType_INT,
//     VarType_FLOAT,
//     VarType_STRING,
//     VarType_CSTRING //静态字符串
// };

enum class SymbolType {
    VARIABLE,
    CONSTANT,
    FUNCTION
};

// 保存编译时的符号信息
// enum {
//     ES_OPERATOR=0,ES_IMMINT=1,ES_IMMFLOAT=2,ES_CSTRING=3,	// 栈的类型
//     ES_VARINT=0x10,ES_VARFLOAT=0x11,ES_VARSTRING=0x12,		// 全局变量
//     ES_PTRINT=0x20,ES_PTRFLOAT=0x21,ES_PTRSTRING=0x22 };	// 指针变量

// class VariableSymbol {
// public:
//     string name;
//     int mode;           // 0:单个变量  >0:变量数组，维数
//     int type;           // 类型：INT/REAL/STRING
//     int size;            // 数组的大小
//     int spos;           // 变量在栈中的位置
//     vector<int> dims;  // 使用 size_t 替代 int

// };

// 常量符号
// struct ConstantSymbol {
//     string name;
//     int type;           
//     union {
//         int i;
//         float f;
//         const char* s;
//     } value;
// };

class Symbol {
    std::string name_;
public:
    Symbol(const std::string &name) : name_(name) {}

    const std::string &getName() const {
        return name_;
    }

    virtual bool isVariable() const {
        return false;
    }

    virtual bool isConstant() const {
        return false;
    }

    virtual bool isFunction() const {
        return false;
    }
};

class ConstantSymbol : public Symbol {
    ExprType type_;
public:
    union Value {
        int i;
        float f;
        const char* s;
    } value_;

    ConstantSymbol(const std::string &name, ExprType type, Value value) : Symbol(name), type_(type), value_(value) {}

    ExprType getType() const {
        return type_;
    }

    Value getValue() const {
        return value_;
    }

    bool isConstant() const {
        return true;
    }
    
};

class VariableSymbol : public Symbol {
    int level_;
    int index_;
    ExprType type_; // 变量类型
    int mode_; // 变量模式 0:单个变量  >0:变量数组，维数
    int size_; // 数组的大小
    int spos_; // 变量在栈中的位置
    vector<int> dims_; // 数组的维度

public:
    VariableSymbol(const std::string &name, ExprType type) : Symbol(name), type_(type) {}

    void setLevel(int level) {
        level_ = level;
    }

    void setIndex(int index) {
        index_ = index;
    }

    void setType(ExprType type) {
        type_ = type;
    }

    void setMode(int mode) {
        mode_ = mode;
    }

    void setSize(int size) {
        size_ = size;
    }

    void setSpos(int spos) {
        spos_ = spos;
    }

    void setDims(const vector<int> &dims) {
        dims_ = dims;
    }

    string getVarName() const{
        //防止内存泄漏
        static string n;
        n.clear();
        switch (type_)
        {
            case ExprType::VARINT:	n="VINT_"; break;
            case ExprType::VARFLOAT:	n="VFLO_"; break;
            case ExprType::VARSTRING:    n="VSTR_"; break;
            default: break;
        }
        n.append(getName());
        return n;
    }

    int getLevel() const {
        return level_;
    }

    int getIndex() const {
        return index_;
    }

    ExprType getType() const {
        return type_;
    }

    int getMode() const {
        return mode_;
    }

    int getSize() const {
        return size_;
    }

    int getSpos() const {
        return spos_;
    }

    const vector<int> &getDims() const {
        return dims_;
    }

    bool isVariable() const {
        return true;
    }

};


class FunctionSymbol : public Symbol {
    ExprType type_; //函数返回类型
    int param_count_; //参数个数
    vector<VariableSymbol*> locals_; // 局部变量
    vector<ExprType> params_; // 参数类型

    int stackp_; // 栈指针

public:
    FunctionSymbol(const std::string &name, ExprType type, int param_count, vector<ExprType> params)
        : Symbol(name), type_(type), param_count_(param_count), params_(params) {
            // scope_ 
        }
    
    string getFuncName() const {
        static string n;
        n.clear();
        switch (type_)
        {
            case ExprType::VARINT:	n="FINT_"; break;
            case ExprType::VARFLOAT:	n="FFLO_"; break;
            case ExprType::VARSTRING:    n="FSTR_"; break;
            default: break;
        }
        n.append(getName());
        return n;
    }

    ExprType getType() const {
        return type_;
    }

    int getParamCount() const {
        return param_count_;
    }

    ExprType getParamType(int index) const {
        return params_[index];
    }

    int getStackp() const {
        return stackp_;
    }

    void setStackp(int stackp) {
        stackp_ = stackp;
    }

    vector<VariableSymbol*> &getLocals() {
        return locals_;
    }

    bool isFunction() const {
        return true;
    }

};

#endif //BBASIC_SYMBOL_H
