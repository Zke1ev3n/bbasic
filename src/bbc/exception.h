//
// Created by 梁玉林 on 2021/6/8.
//

#ifndef BBC_EXCEPTION_H
#define BBC_EXCEPTION_H

#include <sstream>
#include <string>

#if defined(__clang__)
#if __clang_major__ > 3 and __clang_minor__ >= 9
#define NEED_CONCAT_POLYFILL 0
#else
#define NEED_CONCAT_POLYFILL 1
#endif
#elif defined(__GNUC__)
#if __GNUC__ >= 6
#define NEED_CONCAT_POLYFILL 0
#else
#define NEED_CONCAT_POLYFILL 1
#endif
#elif defined(_MSC_VER)
#define NEED_CONCAT_POLYFILL 1
#else
#error Unsupported compiler.
#endif

#if NEED_CONCAT_POLYFILL == 1

namespace polyfill {

template <typename T>
inline void write_stream(std::ostringstream &oss, T value) {
    oss << value;
}

template <typename T, typename... Args>
inline void write_stream(std::ostringstream &oss, T value, Args... args) {
    oss << value;
    write_stream(oss, args...);
}

}

template <typename ... Args>
inline std::string concat(Args ... args) {
    std::ostringstream oss;
    polyfill::write_stream(oss, args...);
    return oss.str();
}

#else

template <typename ... Args>
inline std::string concat(Args ... args) {
    std::ostringstream oss;
    (oss << ... << args);
    return oss.str();
}

#endif

class Exception {
    string message_;
public:
    explicit Exception(const string& message) : message_(std::move(message)) {}
    virtual const string& message() const { return message_; }
};

class SyntaxException : public Exception {
    int line_;
    int column_;
public:
    template<typename... Args>
    explicit SyntaxException(int line, int column, Args ... args): line_(line), column_(column), Exception(concat(args...)) {}
    int line() const { return line_; }
    int column() const { return column_; }


    // CompileException(const char* msg, const Token& token) {
    //     stream() << "(line:" << token.line_ << ", column:" << token.column_
    //              << "):" << msg << ", get " << token.lexeme_;
    // }

 };

#endif //BBC_EXCEPTION_H
