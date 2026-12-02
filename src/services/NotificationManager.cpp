#include "NotificationManager.h"
#include "FileManager.h"
#include "core/Error.h"
#include "models/NotificationFactory.h"

struct NotificationLoadState
{
    const UserManager* users=nullptr;
    const PostManager* posts=nullptr;
    DynamicArray<Notification*> values;
    Id next=1;
};

static void deleteNotifications(DynamicArray<Notification*>& list)
{
    for(int i=0;i<list.size();i++)
    {
        delete list[i];
    }
    list.clear();
}

static void decodeNotificationRecord(unsigned char tag, Reader& in, void* context)
{
    NotificationLoadState* state=static_cast<NotificationLoadState*>(context);
    Notification* item=NotificationFactory::make(static_cast<EventKind>(tag));
    try
    {
        item->read(in);
        Id id=item->id();
        if(id==0xffffffffu)
        {
            throw DataError("Invalid notification ID");
        }
        if(id+1>state->next)
        {
            state->next=id+1;
        }
        if(state->users->get(item->actor())==nullptr || state->users->get(item->recipient())==nullptr ||
            (item->post()!=0 && state->posts->get(item->post())==nullptr) ||
            (item->post()!=0 && item->subject()!=0 && state->posts->comment(item->subject())==nullptr))
        {
            delete item;
            return;
        }
        for(int i=0;i<state->values.size();i++)
        {
            if(state->values[i]->id()==id)
            {
                throw DataError("Duplicate notification ID");
            }
        }
        state->values.push_back(item);
    }
    catch(...)
    {
        delete item;
        throw;
    }
}

NotificationManager::NotificationManager(const UserManager& users, const PostManager& posts, EventBus& events, Id& next)
    : users_(users), posts_(posts), next_(next)
{
    events.listen(this);
}

NotificationManager::~NotificationManager()
{
    deleteNotifications(values_);
}

void NotificationManager::onEvent(const Event& event)
{
    hear(event);
}

int NotificationManager::findIndex(Id id) const
{
    for(int i=0;i<values_.size();i++)
    {
        if(values_[i]->id()==id)
        {
            return i;
        }
    }
    return -1;
}

bool NotificationManager::visible(Id viewer, const Notification& value) const
{
    if(value.recipient()!=viewer || !users_.visible(viewer, value.actor(), false))
    {
        return false;
    }
    if(value.kind()==EventKind::Request && !users_.has(value.actor(), viewer, Relation::Pending))
    {
        return false;
    }
    if(value.post()!=0)
    {
        const Post* post=posts_.get(value.post());
        if(post==nullptr || !posts_.visible(viewer, *post))
        {
            return false;
        }
        if(value.kind()==EventKind::Comment || value.kind()==EventKind::Reply || value.kind()==EventKind::Like)
        {
            if(value.subject()!=0)
            {
                const Comment* comment=posts_.comment(value.subject());
                if(comment==nullptr || !users_.commentVisible(viewer, comment->author(), post->author()))
                {
                    return false;
                }
            }
        }
    }
    return true;
}

void NotificationManager::hear(const Event& event)
{
    if(event.action=="comment.deleted")
    {
        for(int i=values_.size()-1;i>=0;i--)
        {
            if(values_[i]->post()==event.post && values_[i]->subject()==event.subject)
            {
                delete values_[i];
                values_.eraseAt(i);
            }
        }
    }
    if(event.kind==EventKind::Activity)
    {
        return;
    }
    if(event.kind==EventKind::Notice)
    {
        const DynamicArray<Account*>& allUsers=users_.all();
        for(int i=0;i<allUsers.size();i++)
        {
            if(allUsers[i]->allowsPasswordLogin())
            {
                add(event, allUsers[i]->id());
            }
        }
    }
    else
    {
        add(event, event.receiver);
    }
}

void NotificationManager::add(const Event& event, Id recipient)
{
    if(recipient==0 || event.actor==recipient || next_==0xffffffffu)
    {
        return;
    }
    Notification* item=NotificationFactory::make(event.kind);
    try
    {
        item->initialize(next_, event, recipient);
    }
    catch(...)
    {
        delete item;
        throw;
    }
    if(visible(recipient, *item))
    {
        values_.push_back(item);
        next_++;
    }
    else
    {
        delete item;
    }
}

DynamicArray<const Notification*> NotificationManager::list(Id viewer) const
{
    DynamicArray<const Notification*> result;
    for(int i=values_.size()-1;i>=0;i--)
    {
        if(visible(viewer, *values_[i]))
        {
            result.push_back(values_[i]);
        }
    }
    return result;
}

int NotificationManager::unread(Id viewer) const
{
    DynamicArray<const Notification*> notifications=list(viewer);
    int count=0;
    for(int i=0;i<notifications.size();i++)
    {
        if(!notifications[i]->readAlready())
        {
            count++;
        }
    }
    return count;
}

void NotificationManager::read(Id viewer, Id id)
{
    int idx=findIndex(id);
    if(idx==-1 || !visible(viewer, *values_[idx]))
    {
        throw RuleError("This notification is unavailable.");
    }
    values_[idx]->markRead();
}

void NotificationManager::readAll(Id viewer)
{
    for(int i=0;i<values_.size();i++)
    {
        if(values_[i]->recipient()==viewer)
        {
            values_[i]->markRead();
        }
    }
}

void NotificationManager::clear(Id viewer)
{
    for(int i=values_.size()-1;i>=0;i--)
    {
        if(values_[i]->recipient()==viewer)
        {
            delete values_[i];
            values_.eraseAt(i);
        }
    }
}

void NotificationManager::removeAccount(Id id)
{
    for(int i=values_.size()-1;i>=0;i--)
    {
        if(values_[i]->recipient()==id || values_[i]->actor()==id)
        {
            delete values_[i];
            values_.eraseAt(i);
        }
    }
}

void NotificationManager::removePost(Id id)
{
    for(int i=values_.size()-1;i>=0;i--)
    {
        if(values_[i]->post()==id)
        {
            delete values_[i];
            values_.eraseAt(i);
        }
    }
}

void NotificationManager::load(const FileManager& files)
{
    NotificationLoadState state;
    state.users=&users_;
    state.posts=&posts_;
    state.next=next_;
    try
    {
        files.readRecords("notifications.dat", decodeNotificationRecord, &state);
    }
    catch(...)
    {
        deleteNotifications(state.values);
        throw;
    }
    deleteNotifications(values_);
    values_=state.values;
    next_=state.next;
}

void NotificationManager::save(const FileManager& files) const
{
    DynamicArray<const Serializable*> records;
    for(int i=0;i<values_.size();i++)
    {
        const Notification* n=values_[i];
        if((n->post()==0 || posts_.get(n->post())!=nullptr) &&
            (n->post()==0 || n->subject()==0 || posts_.comment(n->subject())!=nullptr))
        {
            records.push_back(n);
        }
    }
    files.writeRecords("notifications.dat", records);
}
