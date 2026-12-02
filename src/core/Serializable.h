#pragma once

typedef unsigned int Id;
class Writer;
class Reader;

class Serializable
{
public:
    virtual ~Serializable();
    virtual unsigned char tag() const=0;
    virtual Id id() const=0;
    virtual void write(Writer& out) const=0;
    virtual void read(Reader& in)=0;
};
