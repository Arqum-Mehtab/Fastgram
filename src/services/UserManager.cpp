#include "UserManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include "models/AccountFactory.h"

struct AccountLoadState
{
    DynamicArray<Account*> accounts;
    DynamicArray<UsernameIndexEntry> index;
    DynamicArray<std::string> rolls;
    Id next=1;
};

struct RelationLoadState
{
    const UserManager* users=nullptr;
    DynamicArray<Relationship> relations;
};

static void deleteAccounts(DynamicArray<Account*>& list)
{
    for(int i=0;i<list.size();i++)
    {
        delete list[i];
    }
    list.clear();
}

static bool parseIdToken(const std::string& token, Id& out)
{
    if(token.empty())
    {
        return false;
    }
    unsigned long long val=0;
    for(int i=0;i<static_cast<int>(token.size());i++)
    {
        if(token[i]<'0' || token[i]>'9')
        {
            return false;
        }
        unsigned long long d=static_cast<unsigned long long>(token[i]-'0');
        if(val>(0xffffffffull-d)/10ull)
        {
            return false;
        }
        val=val*10ull+d;
    }
    if(val>=0xffffffffull)
    {
        return false;
    }
    out=static_cast<Id>(val);
    return true;
}

static void decodeAccountRecord(unsigned char tag, Reader& in, void* context)
{
    AccountLoadState* state=static_cast<AccountLoadState*>(context);
    Account* account=AccountFactory::make(static_cast<AccountType>(tag));
    try
    {
        account->read(in);
        Id id=account->id();
        if(id==0xffffffffu)
        {
            throw DataError("Duplicate or invalid account identity");
        }
        for(int i=0;i<state->accounts.size();i++)
        {
            if(state->accounts[i]->id()==id)
            {
                throw DataError("Duplicate or invalid account identity");
            }
        }
        for(int i=0;i<state->index.size();i++)
        {
            if(state->index[i].username==account->username())
            {
                throw DataError("Duplicate or invalid account identity");
            }
        }
        if(!account->roll().empty())
        {
            if(state->rolls.contains(account->roll()))
            {
                throw DataError("Duplicate or invalid account identity");
            }
            state->rolls.push_back(account->roll());
        }
        UsernameIndexEntry idxEntry;
        idxEntry.username=account->username();
        idxEntry.id=id;
        state->index.push_back(idxEntry);
        state->accounts.push_back(account);
        if(id+1>state->next)
        {
            state->next=id+1;
        }
    }
    catch(...)
    {
        delete account;
        throw;
    }
}

static void decodeRelationRecord(unsigned char tag, Reader& in, void* context)
{
    RelationLoadState* state=static_cast<RelationLoadState*>(context);
    if(tag<1 || tag>5)
    {
        throw DataError("Unknown relation type");
    }
    Relationship relation;
    relation.setKind(static_cast<Relation>(tag));
    relation.read(in);
    if(state->users->get(relation.from())!=nullptr && state->users->get(relation.to())!=nullptr)
    {
        unsigned char type=tag==2 ? 1 : tag;
        for(int i=0;i<state->relations.size();i++)
        {
            const Relationship& existing=state->relations[i];
            unsigned char existingType=static_cast<unsigned char>(existing.kind())==2 ? 1 : static_cast<unsigned char>(existing.kind());
            if(existing.from()==relation.from() && existing.to()==relation.to() && existingType==type)
            {
                throw DataError("Duplicate relationship");
            }
        }
        state->relations.push_back(relation);
    }
}

UserManager::~UserManager()
{
    deleteAccounts(accounts_);
}

int UserManager::findAccountIndex(Id id) const
{
    for(int i=0;i<accounts_.size();i++)
    {
        if(accounts_[i]->id()==id)
        {
            return i;
        }
    }
    return -1;
}

int UserManager::findIndexEntry(const std::string& username) const
{
    for(int i=0;i<index_.size();i++)
    {
        if(index_[i].username==username)
        {
            return i;
        }
    }
    return -1;
}

Id UserManager::create(AccountType type, const std::string& user, const std::string& display, const std::string& password, const std::string& roll)
{
    Account* account=AccountFactory::make(type);
    try
    {
        account->initialize(next_, user, display, password, roll);
        if(named(account->username())!=nullptr)
        {
            throw RuleError("That username is already in use.");
        }
        for(int i=0;i<accounts_.size();i++)
        {
            if(!account->roll().empty() && accounts_[i]->roll()==account->roll())
            {
                throw RuleError("That roll number already has an account.");
            }
        }
        if(next_==0xffffffffu)
        {
            throw RuleError("No account IDs remain.");
        }
    }
    catch(...)
    {
        delete account;
        throw;
    }
    Id id=next_;
    next_++;
    UsernameIndexEntry entry;
    entry.username=account->username();
    entry.id=id;
    index_.push_back(entry);
    accounts_.push_back(account);
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=id;
    ev.action="account.created";
    events_.publish(ev);
    return id;
}

const Account* UserManager::get(Id id) const
{
    int idx=findAccountIndex(id);
    return idx==-1 ? nullptr : accounts_[idx];
}

Account* UserManager::get(Id id)
{
    int idx=findAccountIndex(id);
    return idx==-1 ? nullptr : accounts_[idx];
}

const Account& UserManager::require(Id id) const
{
    const Account* account=get(id);
    if(account==nullptr)
    {
        throw RuleError("This account is unavailable.");
    }
    return *account;
}

const Account* UserManager::named(const std::string& username) const
{
    int idx=findIndexEntry(lower(username));
    return idx==-1 ? nullptr : get(index_[idx].id);
}

Id UserManager::login(const std::string& user, const std::string& password) const
{
    const Account* account=named(user);
    if(account==nullptr || !account->authenticates(password))
    {
        throw RuleError("Username or password is incorrect.");
    }
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=account->id();
    ev.action="account.login";
    events_.publish(ev);
    return account->id();
}

void UserManager::edit(Id id, const std::string& display, const std::string& bio, const std::string& avatar, bool privacy)
{
    require(id);
    Account& account=*get(id);
    account.edit(display, bio, avatar);
    account.setPrivate(privacy);
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=id;
    ev.action="account.edited";
    events_.publish(ev);
}

bool UserManager::has(Id from, Id target, Relation kind) const
{
    for(int i=0;i<relations_.size();i++)
    {
        if(relations_[i].from()==from && relations_[i].to()==target && relations_[i].kind()==kind)
        {
            return true;
        }
    }
    return false;
}

bool UserManager::blocked(Id a, Id b) const
{
    return has(a, b, Relation::Block) || has(b, a, Relation::Block);
}

bool UserManager::visible(Id viewer, Id subject, bool content) const
{
    const Account* account=get(subject);
    return account!=nullptr && !blocked(viewer, subject) &&
        (!content || account->canShowContent(viewer==subject, has(viewer, subject, Relation::Follow)));
}

bool UserManager::commentVisible(Id viewer, Id author, Id owner) const
{
    return visible(viewer, author, false) && (viewer==author || viewer==owner || !has(owner, author, Relation::Restrict));
}

void UserManager::follow(Id from, Id target)
{
    require(from);
    const Account& account=require(target);
    if(from==target || blocked(from, target))
    {
        throw RuleError("This account cannot be followed.");
    }
    for(int i=0;i<relations_.size();i++)
    {
        if(relations_[i].from()==from && relations_[i].to()==target &&
            (relations_[i].kind()==Relation::Follow || relations_[i].kind()==Relation::Pending))
        {
            relations_.eraseAt(i);
            Event ev;
            ev.kind=EventKind::Activity;
            ev.actor=from;
            ev.receiver=target;
            ev.action="follow.removed";
            events_.publish(ev);
            return;
        }
    }
    bool pending=account.isPrivate();
    relations_.push_back(Relationship(from, target, pending ? Relation::Pending : Relation::Follow));
    Event ev;
    ev.kind=pending ? EventKind::Request : EventKind::Follow;
    ev.actor=from;
    ev.receiver=target;
    ev.action=pending ? "follow.requested" : "follow.added";
    events_.publish(ev);
}

void UserManager::answer(Id owner, Id requester, bool accept)
{
    require(owner);
    require(requester);
    int found=-1;
    for(int i=0;i<relations_.size();i++)
    {
        if(relations_[i].from()==requester && relations_[i].to()==owner && relations_[i].kind()==Relation::Pending)
        {
            found=i;
            break;
        }
    }
    if(found==-1 || blocked(owner, requester))
    {
        throw RuleError("That request is no longer pending.");
    }
    if(accept)
    {
        relations_[found].setKind(Relation::Follow);
    }
    else
    {
        relations_.eraseAt(found);
    }
    Event ev;
    ev.kind=accept ? EventKind::Accepted : EventKind::Activity;
    ev.actor=owner;
    ev.receiver=requester;
    ev.action=accept ? "follow.accepted" : "follow.declined";
    events_.publish(ev);
}

void UserManager::dropFollows(Id a, Id b)
{
    for(int i=relations_.size()-1;i>=0;i--)
    {
        const Relationship& r=relations_[i];
        if(((r.from()==a && r.to()==b) || (r.from()==b && r.to()==a)) &&
            (r.kind()==Relation::Follow || r.kind()==Relation::Pending))
        {
            relations_.eraseAt(i);
        }
    }
}

void UserManager::toggle(Id from, Id target, Relation kind)
{
    require(from);
    require(target);
    if(from==target || kind==Relation::Follow || kind==Relation::Pending)
    {
        throw RuleError("Invalid relationship action.");
    }
    int found=-1;
    for(int i=0;i<relations_.size();i++)
    {
        if(relations_[i].from()==from && relations_[i].to()==target && relations_[i].kind()==kind)
        {
            found=i;
            break;
        }
    }
    if(found!=-1)
    {
        relations_.eraseAt(found);
    }
    else
    {
        relations_.push_back(Relationship(from, target, kind));
        if(kind==Relation::Block)
        {
            dropFollows(from, target);
        }
    }
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=from;
    ev.receiver=target;
    ev.action="relationship.changed";
    events_.publish(ev);
}

DynamicArray<Id> UserManager::connected(Id owner, bool followers) const
{
    DynamicArray<Id> results;
    for(int i=0;i<relations_.size();i++)
    {
        const Relationship& r=relations_[i];
        if(r.kind()!=Relation::Follow)
        {
            continue;
        }
        if(followers && r.to()==owner)
        {
            results.push_back(r.from());
        }
        if(!followers && r.from()==owner)
        {
            results.push_back(r.to());
        }
    }
    return results;
}

DynamicArray<Id> UserManager::requests(Id owner) const
{
    DynamicArray<Id> results;
    for(int i=0;i<relations_.size();i++)
    {
        if(relations_[i].kind()==Relation::Pending && relations_[i].to()==owner)
        {
            results.push_back(relations_[i].from());
        }
    }
    return results;
}

void UserManager::erase(Id id)
{
    std::string uname=require(id).username();
    int idxPos=findIndexEntry(uname);
    if(idxPos!=-1)
    {
        index_.eraseAt(idxPos);
    }
    int accPos=findAccountIndex(id);
    if(accPos!=-1)
    {
        delete accounts_[accPos];
        accounts_.eraseAt(accPos);
    }
    for(int i=relations_.size()-1;i>=0;i--)
    {
        if(relations_[i].from()==id || relations_[i].to()==id)
        {
            relations_.eraseAt(i);
        }
    }
    Event ev;
    ev.kind=EventKind::Activity;
    ev.actor=id;
    ev.action="account.deleted";
    events_.publish(ev);
}

void UserManager::loadAccounts(const FileManager& files)
{
    AccountLoadState state;
    state.next=next_;
    try
    {
        files.readRecords("users.dat", decodeAccountRecord, &state);
    }
    catch(...)
    {
        deleteAccounts(state.accounts);
        throw;
    }
    deleteAccounts(accounts_);
    accounts_=state.accounts;
    index_=state.index;
    next_=state.next;
}

void UserManager::loadRelations(const FileManager& files)
{
    RelationLoadState state;
    state.users=this;
    files.readRecords("follows.dat", decodeRelationRecord, &state);
    relations_=state.relations;
}

void UserManager::loadIndex(const FileManager& files)
{
    if(!files.exists("users_index.txt"))
    {
        return;
    }
    std::string content=files.readText("users_index.txt");
    DynamicArray<UsernameIndexEntry> index;
    std::size_t pos=0;
    while(pos<content.size())
    {
        std::size_t end=content.find('\n', pos);
        if(end==std::string::npos)
        {
            end=content.size();
        }
        std::string line=content.substr(pos, end-pos);
        pos=end+1;
        if(!line.empty() && line.back()=='\r')
        {
            line.pop_back();
        }
        DynamicArray<std::string> tokens;
        std::size_t i=0;
        while(i<line.size())
        {
            while(i<line.size() && (line[i]==' ' || line[i]=='\t'))
            {
                i++;
            }
            if(i>=line.size())
            {
                break;
            }
            std::size_t start=i;
            while(i<line.size() && line[i]!=' ' && line[i]!='\t')
            {
                i++;
            }
            tokens.push_back(line.substr(start, i-start));
        }
        Id id=0;
        if(tokens.size()!=3 || !parseIdToken(tokens[2], id) || get(id)==nullptr)
        {
            throw DataError("Invalid users_index.txt");
        }
        const Account& acc=require(id);
        std::string expectedRoll=acc.roll().empty() ? "-" : acc.roll();
        if(acc.username()!=tokens[0] || expectedRoll!=tokens[1])
        {
            throw DataError("Invalid users_index.txt");
        }
        for(int k=0;k<index.size();k++)
        {
            if(index[k].username==tokens[0])
            {
                throw DataError("Invalid users_index.txt");
            }
        }
        UsernameIndexEntry entry;
        entry.username=tokens[0];
        entry.id=id;
        index.push_back(entry);
    }
    if(index.size()!=accounts_.size())
    {
        throw DataError("Incomplete users_index.txt");
    }
    index_=index;
}

void UserManager::save(const FileManager& files) const
{
    DynamicArray<const Serializable*> records;
    std::string index="";
    for(int i=0;i<accounts_.size();i++)
    {
        const Account& a=*accounts_[i];
        records.push_back(&a);
        index+=a.username()+"\t"+(a.roll().empty() ? "-" : a.roll())+"\t"+std::to_string(a.id())+"\n";
    }
    files.writeRecords("users.dat", records);
    files.text("users_index.txt", index);
    records.clear();
    for(int i=0;i<relations_.size();i++)
    {
        records.push_back(&relations_[i]);
    }
    files.writeRecords("follows.dat", records);
}
