#pragma once
#include "Likeable.h"
#include "core/DynamicArray.h"
#include "core/Time.h"
#include <string>

enum class PostType : unsigned char
{
    Photo=1,
    Text,
    Carousel,
    Poll,
    Notice,
    LostFound
};

struct PostDraft
{
    PostType type=PostType::Text;
    std::string caption="";
    std::string title="";
    std::string place="";
    DynamicArray<std::string> images;
    DynamicArray<std::string> options;
    Id group=0;
    bool found=false;
};

class Post : public Serializable, public Likeable
{
public:
    Id id() const override
    {
        return id_;
    }
    Id author() const
    {
        return author_;
    }
    Id group() const
    {
        return group_;
    }
    Time time() const
    {
        return time_;
    }
    const std::string& caption() const
    {
        return caption_;
    }
    virtual PostType type() const=0;
    virtual const char* kind() const=0;
    virtual bool pinned() const
    {
        return false;
    }
    virtual void vote(Id, int);
    virtual void claim(Id);
    virtual void removeVoter(Id) {}
    virtual const DynamicArray<std::string>& images() const;
    virtual const DynamicArray<std::string>& options() const;
    virtual int votes(int) const
    {
        return 0;
    }
    virtual bool voted(Id) const
    {
        return false;
    }
    virtual std::string title() const
    {
        return "";
    }
    virtual std::string state() const
    {
        return "";
    }
    virtual bool canClaim(Id) const
    {
        return false;
    }
    void initialize(Id id, Id author, const PostDraft& data, Time time);
    void edit(const std::string& caption);
    unsigned char tag() const override
    {
        return static_cast<unsigned char>(type());
    }
    void write(Writer& out) const override;
    void read(Reader& in) override;
    friend bool operator<(const Post& a, const Post& b)
    {
        return a.time_==b.time_ ? a.id_<b.id_ : a.time_<b.time_;
    }
protected:
    virtual bool needsCaption() const
    {
        return true;
    }
    virtual void setContent(const PostDraft&) {}
    virtual void writeContent(Writer&) const {}
    virtual void readContent(Reader&) {}
    static void validateImage(const std::string& key);
private:
    Id id_=0;
    Id author_=0;
    Id group_=0;
    Time time_;
    std::string caption_;
};
