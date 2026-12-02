#include "Account.h"
#include "core/Error.h"
#include "core/Reader.h"
#include "core/RollNumber.h"
#include "core/TextParser.h"
#include "core/Writer.h"
#include <cstdlib>
#include <ctime>

static unsigned long long demoHash(const std::string& password, unsigned long long salt)
{
    unsigned long long hash=14695981039346656037ull ^ salt;
    for(unsigned int round=0;round<2048;round++)
    {
        for(int i=0;i<static_cast<int>(password.size());i++)
        {
            unsigned char c=static_cast<unsigned char>(password[i]);
            hash=(hash ^ c)*1099511628211ull;
        }
        hash=(hash ^ (salt>>(round%64)))*1099511628211ull;
    }
    return hash;
}

static bool useful(const std::string& value)
{
    return value.find_first_not_of(" \t\r\n")!=std::string::npos;
}

bool Account::canDeletePost(Id owner) const
{
    return id_==owner;
}

void Account::setUsername(const std::string& username)
{
    std::string normalized=lower(username);
    if(normalized.size()<3 || normalized.size()>24 ||
        normalized.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_.")!=std::string::npos)
    {
        throw RuleError("Username must be 3-24 letters, digits, dots or underscores.");
    }
    username_=normalized;
}

void Account::setRoll(const std::string& roll)
{
    if(type()==AccountType::Student)
    {
        roll_=RollNumber(roll).value();
    }
    else
    {
        roll_="";
    }
}

void Account::initialize(Id id, const std::string& username, const std::string& display, const std::string& password, const std::string& roll)
{
    if(id==0)
    {
        throw RuleError("An account requires an ID.");
    }
    std::size_t length=textLength(password);
    if(length<8 || length>128 || !useful(password))
    {
        throw RuleError("Use a password with 8-128 characters.");
    }
    setUsername(username);
    setRoll(roll);
    edit(display, "", "");
    static unsigned long long nextSeed=static_cast<unsigned long long>(std::time(nullptr));
    nextSeed=nextSeed*6364136223846793005ull+1442695040888963407ull;
    salt_=nextSeed ^ (static_cast<unsigned long long>(std::rand())<<32) ^ static_cast<unsigned long long>(std::rand());
    hash_=demoHash(password, salt_);
    id_=id;
}

void Account::edit(const std::string& display, const std::string& bio, const std::string& avatar)
{
    if(textLength(display)>48 || !useful(display) || display.find_first_of("\r\n\t")!=std::string::npos)
    {
        throw RuleError("Use a display name with 1-48 characters on one line.");
    }
    if(textLength(bio)>240)
    {
        throw RuleError("Bio is limited to 240 characters.");
    }
    if(avatar.size()>160 || avatar.find_first_of("/\\:")!=std::string::npos || avatar=="..")
    {
        throw RuleError("Invalid managed avatar name.");
    }
    display_=display;
    bio_=bio;
    avatar_=avatar;
}

bool Account::authenticates(const std::string& password) const
{
    return allowsPasswordLogin() && password.size()<=512 && demoHash(password, salt_)==hash_;
}

void Account::write(Writer& out) const
{
    out.number(id_);
    out.wide(salt_);
    out.wide(hash_);
    out.flag(private_);
    out.text(username_);
    out.text(display_);
    out.text(roll_);
    out.text(bio_);
    out.text(avatar_);
}

void Account::read(Reader& in)
{
    id_=in.number();
    salt_=in.wide();
    hash_=in.wide();
    private_=in.flag();
    if(id_==0)
    {
        throw DataError("Account ID cannot be zero");
    }
    setUsername(in.text(24));
    std::string display=in.text(48*4);
    setRoll(in.text(8));
    std::string bio=in.text(240*4);
    std::string avatar=in.text(160);
    edit(display, bio, avatar);
}
