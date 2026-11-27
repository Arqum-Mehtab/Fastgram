#pragma once
#include <stdexcept>

namespace ftg {
class RuleError : public std::runtime_error { public: using std::runtime_error::runtime_error; };
class DataError : public std::runtime_error { public: using std::runtime_error::runtime_error; };
}
