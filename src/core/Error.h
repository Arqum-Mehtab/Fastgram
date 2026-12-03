#pragma once
#include <string>

class AppError
{
public:
    explicit AppError(const std::string& message) : message_(message) {}
    virtual ~AppError() {}
    virtual const char* what() const
    {
        return message_.c_str();
    }
private:
    std::string message_;
};

class RuleError : public AppError
{
public:
    explicit RuleError(const std::string& message) : AppError(message) {}
};

class DataError : public AppError
{
public:
    explicit DataError(const std::string& message) : AppError(message) {}
};
