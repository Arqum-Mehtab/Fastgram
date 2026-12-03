#include "PollPost.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/TextParser.h"
#include "core/Writer.h"

void PollPost::setContent(const PostDraft& data)
{
    if(data.options.size()<2 || data.options.size()>4)
    {
        throw RuleError("Enter two to four poll options.");
    }
    DynamicArray<std::string> seen;
    for(int i=0;i<data.options.size();i++)
    {
        const std::string& option=data.options[i];
        if(textLength(option)>64 || option.find_first_not_of(" \t\r\n")==std::string::npos || seen.contains(option))
        {
            throw RuleError("Poll options must be distinct and 1-64 characters.");
        }
        seen.push_back(option);
    }
    options_=data.options;
}

int PollPost::votes(int option) const
{
    int total=0;
    for(int i=0;i<votes_.size();i++)
    {
        if(votes_[i].option==option)
        {
            total++;
        }
    }
    return total;
}

bool PollPost::voted(Id user) const
{
    for(int i=0;i<votes_.size();i++)
    {
        if(votes_[i].user==user)
        {
            return true;
        }
    }
    return false;
}

void PollPost::vote(Id user, int option)
{
    if(user==0 || option<0 || option>=options_.size())
    {
        throw RuleError("Select a valid poll option.");
    }
    if(voted(user))
    {
        throw RuleError("You already voted.");
    }
    PollVote entry;
    entry.user=user;
    entry.option=static_cast<unsigned char>(option);
    votes_.push_back(entry);
}

void PollPost::removeVoter(Id user)
{
    for(int i=0;i<votes_.size();i++)
    {
        if(votes_[i].user==user)
        {
            votes_.eraseAt(i);
            return;
        }
    }
}

void PollPost::writeContent(Writer& out) const
{
    out.number(static_cast<unsigned int>(options_.size()));
    for(int i=0;i<options_.size();i++)
    {
        out.text(options_[i]);
    }
    out.number(static_cast<unsigned int>(votes_.size()));
    for(int i=0;i<votes_.size();i++)
    {
        out.number(votes_[i].user);
        out.byte(votes_[i].option);
    }
}

void PollPost::readContent(Reader& in)
{
    PostDraft data;
    unsigned int numOptions=in.count(4);
    for(unsigned int i=0;i<numOptions;i++)
    {
        data.options.push_back(in.text(64*4));
    }
    setContent(data);
    votes_.clear();
    unsigned int numVotes=in.count(200000);
    for(unsigned int i=0;i<numVotes;i++)
    {
        Id user=in.number();
        vote(user, static_cast<int>(in.byte()));
    }
}
