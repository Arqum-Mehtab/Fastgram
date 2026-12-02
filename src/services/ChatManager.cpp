#include "ChatManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "core/RollNumber.h"
#include "models/ImageMessage.h"
#include "models/TextMessage.h"

struct MessageLoadState
{
    const UserManager* users=nullptr;
    DynamicArray<Message*> messages;
    Id next=1;
};

static Message* makeMessage(MessageKind kind)
{
    switch(kind)
    {
    case MessageKind::Text:
        return new TextMessage();
    case MessageKind::Image:
        return new ImageMessage();
    }
    throw DataError("Unknown message type tag");
}

static void deleteMessagesList(DynamicArray<Message*>& list)
{
    for(int i=0;i<list.size();i++)
    {
        delete list[i];
    }
    list.clear();
}

static void decodeMessageRecord(unsigned char tag, Reader& in, void* context)
{
    MessageLoadState* state=static_cast<MessageLoadState*>(context);
    Message* item=makeMessage(static_cast<MessageKind>(tag));
    try
    {
        item->read(in);
        Id id=item->id();
        if(id==0xffffffffu)
        {
            throw DataError("Invalid message ID");
        }
        if(id+1>state->next)
        {
            state->next=id+1;
        }
        if(state->users->get(item->sender())!=nullptr && state->users->get(item->recipient())!=nullptr)
        {
            for(int i=0;i<state->messages.size();i++)
            {
                if(state->messages[i]->id()==id)
                {
                    throw DataError("Duplicate message ID");
                }
            }
            state->messages.push_back(item);
        }
        else
        {
            delete item;
        }
    }
    catch(...)
    {
        delete item;
        throw;
    }
}

ChatManager::ChatManager(const UserManager& users, EventBus& events, Id& next)
    : users_(users), events_(events), next_(next)
{
}

ChatManager::~ChatManager()
{
    clearChats();
}

void ChatManager::clearChats()
{
    for(int i=0;i<chats_.size();i++)
    {
        delete chats_[i].conversation;
    }
    chats_.clear();
    messages_.clear();
    delivery_.clear();
    bot_.clear();
}

void ChatManager::makeKey(Id a, Id b, Id& low, Id& high)
{
    low=a<b ? a : b;
    high=a>b ? a : b;
}

int ChatManager::findChatIndex(Id a, Id b) const
{
    Id low=0;
    Id high=0;
    makeKey(a, b, low, high);
    for(int i=0;i<chats_.size();i++)
    {
        if(chats_[i].first==low && chats_[i].second==high)
        {
            return i;
        }
    }
    return -1;
}

Message* ChatManager::findMessage(Id id) const
{
    for(int i=0;i<messages_.size();i++)
    {
        if(messages_[i].id==id)
        {
            return messages_[i].message;
        }
    }
    return nullptr;
}

Id ChatManager::send(Id from, Id to, MessageKind kind, const std::string& value, double now)
{
    if(!users_.require(from).allowsPasswordLogin())
    {
        throw RuleError("Only the practice service sends bot messages.");
    }
    return insert(from, to, kind, value, now);
}

Id ChatManager::insert(Id from, Id to, MessageKind kind, const std::string& value, double now, Id reply)
{
    if(!users_.visible(from, to, false) || !users_.visible(to, from, false))
    {
        throw RuleError("This conversation is unavailable.");
    }
    if(next_==0xffffffffu)
    {
        throw RuleError("No message IDs remain.");
    }
    Message* item=makeMessage(kind);
    try
    {
        item->initialize(next_, from, to, reply, value);
    }
    catch(...)
    {
        delete item;
        throw;
    }
    Id id=next_;
    next_++;
    int chatIdx=findChatIndex(from, to);
    if(chatIdx==-1)
    {
        ChatEntry entry;
        makeKey(from, to, entry.first, entry.second);
        entry.conversation=new Conversation();
        chats_.push_back(entry);
        chatIdx=chats_.size()-1;
    }
    chats_[chatIdx].conversation->add(item);
    MessageRef ref;
    ref.id=id;
    ref.message=item;
    messages_.push_back(ref);
    MessageTimer deliv;
    deliv.id=id;
    deliv.time=now+.45;
    delivery_.push_back(deliv);
    bool toBot=!users_.require(to).allowsPasswordLogin();
    if(toBot)
    {
        MessageTimer botTimer;
        botTimer.id=id;
        botTimer.time=now+1.6;
        bot_.push_back(botTimer);
    }
    Event ev;
    ev.kind=toBot ? EventKind::Activity : EventKind::Message;
    ev.actor=from;
    ev.receiver=to;
    ev.subject=id;
    ev.action="message.sent";
    events_.publish(ev);
    return id;
}

bool ChatManager::advance(double now)
{
    bool changed=false;
    for(int i=delivery_.size()-1;i>=0;i--)
    {
        if(now<delivery_[i].time)
        {
            continue;
        }
        Message* msg=findMessage(delivery_[i].id);
        if(msg!=nullptr && msg->deliver())
        {
            changed=true;
        }
        delivery_.eraseAt(i);
    }
    for(int i=bot_.size()-1;i>=0;i--)
    {
        if(now<bot_[i].time)
        {
            continue;
        }
        Id reqId=bot_[i].id;
        bot_.eraseAt(i);
        Message* request=findMessage(reqId);
        if(request==nullptr || !users_.visible(request->sender(), request->recipient(), false))
        {
            continue;
        }
        std::string answer=users_.require(request->recipient()).response(lower(request->summary()));
        if(answer.empty())
        {
            continue;
        }
        request->see();
        insert(request->recipient(), request->sender(), MessageKind::Text, answer, now, request->id());
        changed=true;
    }
    return changed;
}

bool ChatManager::seen(Id viewer, Id peer)
{
    if(!users_.visible(viewer, peer, false))
    {
        return false;
    }
    int idx=findChatIndex(viewer, peer);
    return idx!=-1 && chats_[idx].conversation->markSeen(viewer);
}

const Conversation* ChatManager::conversation(Id viewer, Id peer) const
{
    if(!users_.visible(viewer, peer, false))
    {
        return nullptr;
    }
    int idx=findChatIndex(viewer, peer);
    return idx==-1 ? nullptr : chats_[idx].conversation;
}

DynamicArray<InboxEntry> ChatManager::inbox(Id viewer) const
{
    DynamicArray<InboxEntry> list;
    for(int i=0;i<chats_.size();i++)
    {
        Id a=chats_[i].first;
        Id b=chats_[i].second;
        if(a!=viewer && b!=viewer)
        {
            continue;
        }
        Id peer=a==viewer ? b : a;
        if(users_.visible(viewer, peer, false))
        {
            InboxEntry entry;
            entry.peer=peer;
            entry.conversation=chats_[i].conversation;
            list.push_back(entry);
        }
    }
    for(int i=0;i<list.size();i++)
    {
        for(int j=i+1;j<list.size();j++)
        {
            if(list[j].conversation->latest().id()>list[i].conversation->latest().id())
            {
                InboxEntry tmp=list[i];
                list[i]=list[j];
                list[j]=tmp;
            }
        }
    }
    return list;
}

void ChatManager::removeAccount(Id person)
{
    for(int i=chats_.size()-1;i>=0;i--)
    {
        if(chats_[i].first!=person && chats_[i].second!=person)
        {
            continue;
        }
        const DynamicArray<Message*>& msgs=chats_[i].conversation->messages();
        for(int m=0;m<msgs.size();m++)
        {
            Id mid=msgs[m]->id();
            for(int j=messages_.size()-1;j>=0;j--)
            {
                if(messages_[j].id==mid)
                {
                    messages_.eraseAt(j);
                }
            }
            for(int j=delivery_.size()-1;j>=0;j--)
            {
                if(delivery_[j].id==mid)
                {
                    delivery_.eraseAt(j);
                }
            }
            for(int j=bot_.size()-1;j>=0;j--)
            {
                if(bot_[j].id==mid)
                {
                    bot_.eraseAt(j);
                }
            }
        }
        delete chats_[i].conversation;
        chats_.eraseAt(i);
    }
}

void ChatManager::load(const FileManager& files)
{
    MessageLoadState state;
    state.users=&users_;
    state.next=next_;
    try
    {
        files.readRecords("messages.dat", decodeMessageRecord, &state);
    }
    catch(...)
    {
        deleteMessagesList(state.messages);
        throw;
    }
    DynamicArray<Id> answered;
    for(int i=0;i<state.messages.size();i++)
    {
        if(state.messages[i]->replyTo()!=0)
        {
            answered.push_back(state.messages[i]->replyTo());
        }
    }
    clearChats();
    for(int i=0;i<state.messages.size();i++)
    {
        Message* item=state.messages[i];
        Id id=item->id();
        if(item->delivery()==Delivery::Sent)
        {
            MessageTimer deliv;
            deliv.id=id;
            deliv.time=.45;
            delivery_.push_back(deliv);
        }
        if(!users_.require(item->recipient()).allowsPasswordLogin() && !answered.contains(id))
        {
            MessageTimer botTimer;
            botTimer.id=id;
            botTimer.time=1.6;
            bot_.push_back(botTimer);
        }
        MessageRef ref;
        ref.id=id;
        ref.message=item;
        messages_.push_back(ref);
        int chatIdx=findChatIndex(item->sender(), item->recipient());
        if(chatIdx==-1)
        {
            ChatEntry entry;
            makeKey(item->sender(), item->recipient(), entry.first, entry.second);
            entry.conversation=new Conversation();
            chats_.push_back(entry);
            chatIdx=chats_.size()-1;
        }
        chats_[chatIdx].conversation->add(item);
    }
    next_=state.next;
}

void ChatManager::save(const FileManager& files) const
{
    DynamicArray<const Serializable*> records;
    for(int i=0;i<messages_.size();i++)
    {
        records.push_back(messages_[i].message);
    }
    files.writeRecords("messages.dat", records);
}
