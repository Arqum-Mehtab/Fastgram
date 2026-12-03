#pragma once
#include <string>

class Reader
{
public:
    explicit Reader(const std::string& bytes) : bytes_(bytes), offset_(0) {}
    unsigned char byte();
    unsigned int number();
    unsigned long long wide();
    bool flag();
    unsigned int count(unsigned int maximum);
    std::string text(unsigned int maximum=1024*1024);
    std::string raw(int length);
    void finish() const;
private:
    const std::string& bytes_;
    int offset_;
};
