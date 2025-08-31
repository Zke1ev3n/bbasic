#include <string>
#include <unordered_map>
#include "symbol.h"

class Scope
{
    std::unordered_map<std::string, Symbol *> symbols_; // 符号表
    Scope *enclosing_scope_;
    int level_, variable_count_;
    FunctionSymbol *current_function_;
    int in_stack_;
    int stackp_;

public:
    Scope(Scope *enclosing_scope)
        : enclosing_scope_(enclosing_scope), current_function_(nullptr), level_(enclosing_scope ? enclosing_scope->level_ + 1 : 0), variable_count_(0), in_stack_(0), stackp_(0) {}

    ~Scope()
    {
        for (auto &pair : symbols_)
        {
            delete pair.second;
        }
    }

    // void define(symbol *sym) {
    //     auto result = members_.emplace(sym->get_name(), sym);
    //     if (!result.second) {
    //         throw general_error("duplicated symbol \"", sym->get_name(), '"');
    //     }
    //     if (sym->is_variable()) {
    //         variable_count_++;
    //     }
    // }

    ConstantSymbol *defineConstant(const string &name, ExprType type, ConstantSymbol::Value value)
    {
        ConstantSymbol *constant;
        auto iter = symbols_.find(name);
        if (iter != symbols_.end())
        {
            constant = dynamic_cast<ConstantSymbol *>(iter->second);
            if (constant->getType() != type)
            {
                return nullptr;
            }
            return constant;
        }
        constant = new ConstantSymbol(name, type, value);
        symbols_.emplace(name, constant);
        return constant;
    }

    // TODO 更优雅的错误处理
    VariableSymbol *defineVariable(const string &name, ExprType type, const vector<int> &dims, int offset=0)
    {
        VariableSymbol *var;
        auto iter = symbols_.find(name);
        if (iter != symbols_.end())
        {
            var = dynamic_cast<VariableSymbol *>(iter->second);
            if (var->getType() != type)
            {
                // throw CompileException("variable type mismatch", name);
                return nullptr;
            }
            if (dims.size() > 0 && var->getMode() <= 0)
            {
                // throw CompileException("variable is not an array", name);
                return nullptr;
            }
            return var;
        }

        var = new VariableSymbol(name, type);
        variable_count_++;

        var->setLevel(level_);
        var->setMode(0); // 0: 变量
        var->setSize(1);
        if (offset != 0)
        {
            var->setSpos(offset); // 在实现函数参数时有用
        }else{
            var->setSpos(stackp_);
        }

        if (dims.size() > 0)
        {
            int j, size = 1;
            var->setDims(dims);
            for (j = 0; j < dims.size(); j++)
            {
                size *= dims[j];
            }
            var->setMode(j);
            var->setSize(size);
            var->setSpos(var->getSpos() - size * 4 + 4);
        }
        symbols_.emplace(name, var);
        stackp_ -= var->getSize() * 4;

        if(current_function_) {
            current_function_->getLocals().push_back(var);
            current_function_->setStackp(stackp_);
        }

        return var;
    }

    // TODO 改进错误处理
    FunctionSymbol *defineFunction(const std::string &name, ExprType type, int param_count, vector<ExprType> params)
    {
        FunctionSymbol *func;
        auto iter = symbols_.find(name);
        if (iter != symbols_.end())
        {
            func = dynamic_cast<FunctionSymbol *>(iter->second);
            if (func->getType() != type)
            {
                // throw CompileException("function type mismatch", name);
                return nullptr;
            }
            if (func->getParamCount() != param_count)
            {
                // throw CompileException("function parameter count mismatch", name);
                return nullptr;
            }
            for (int i = 0; i < param_count; i++)
            {
                if (func->getParamType(i) != params[i])
                {
                    // throw CompileException("function parameter type mismatch", name);
                    return nullptr;
                }
            }
            return func;
        }
        func = new FunctionSymbol(name, type, param_count, params);
        symbols_.emplace(name, func);
        return func;
    }

    Symbol *resolve(const std::string &name)
    {
        auto iter = symbols_.find(name);
        if (iter == symbols_.end())
        {
            return enclosing_scope_ ? enclosing_scope_->resolve(name) : nullptr;
        }
        return iter->second;
    }

    FunctionSymbol *resolveFunction(const std::string &name)
    {
        auto sym = resolve(name);
        if (!sym || !sym->isFunction())
        {
            return nullptr;
        }
        return dynamic_cast<FunctionSymbol *>(sym);
    }

    VariableSymbol *resolveVariable(const std::string &name)
    {
        auto sym = resolve(name);
        if (!sym || !sym->isVariable())
        {
            return nullptr;
        }
        return dynamic_cast<VariableSymbol *>(sym);
    }

    ConstantSymbol *resolveConstant(const std::string &name)
    {
        auto sym = resolve(name);
        if (!sym || !sym->isConstant())
        {
            return nullptr;
        }
        return dynamic_cast<ConstantSymbol *>(sym);
    }

    inline Scope *getEnclosingScope()
    {
        return enclosing_scope_;
    }

    inline int getLevel() const
    {
        return level_;
    }

    inline int getVariableCount() const
    {
        return variable_count_;
    }

    inline void setCurrentFunction(FunctionSymbol *func)
    {
        current_function_ = func;
    }

    inline FunctionSymbol *getCurrentFunction() const
    {
        return current_function_;
    }

    inline int getStackp() const
    {
        return stackp_;
    }

    inline void setStackp(int stackp)
    {
        stackp_ = stackp;
    }

    // void setMode(int istack) {
    //     in_stack = istack;
    // }
};