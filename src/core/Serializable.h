#pragma once
#include <cstdint>
#include <string>
#include <string_view>

namespace ftg {
using Id = std::uint32_t;
class Writer;
class Reader;

class Serializable {
public:
    virtual ~Serializable();
    virtual std::uint8_t tag() const = 0;
    virtual Id id() const = 0;
    virtual void write(Writer& out) const = 0;
    virtual void read(Reader& in) = 0;
};
}
