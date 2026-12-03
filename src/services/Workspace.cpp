#include "Workspace.h"
#include "core/Error.h"
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

static bool canViewGroup(Id user, Id group, void* context)
{
    return static_cast<const GroupManager*>(context)->canRead(user, group);
}

static bool canModerateGroup(Id user, Id group, void* context)
{
    return static_cast<const GroupManager*>(context)->canModerate(user, group);
}

static std::string joinPath(const std::string& a, const std::string& b)
{
    if(a.empty())
    {
        return b;
    }
    char last=a[a.size()-1];
    if(last=='/' || last=='\\')
    {
        return a+b;
    }
    return a+"/"+b;
}

static std::string formatSettings(const Settings& s)
{
    std::string out="theme=";
    out+=(s.dark ? "dark" : "light");
    out+="\nwidth="+std::to_string(s.width)+"\nheight="+std::to_string(s.height)
        +"\nusage_limit="+std::to_string(s.usageLimit)
        +"\nnext_user="+std::to_string(s.nextUser)+"\nnext_post="+std::to_string(s.nextPost)
        +"\nnext_comment="+std::to_string(s.nextComment)+"\nnext_message="+std::to_string(s.nextMessage)
        +"\nnext_notification="+std::to_string(s.nextNotification)+"\nnext_group="+std::to_string(s.nextGroup)+"\n";
    return out;
}

static void prepareWorkspaceSnapshot(const FileManager& snapshot, void* context)
{
    const Workspace* ws=static_cast<const Workspace*>(context);
    ws->users.save(snapshot);
    ws->posts.save(snapshot);
    ws->chats.save(snapshot);
    ws->notifications.save(snapshot);
    ws->groups.save(snapshot);
    snapshot.text("config.txt", formatSettings(ws->settings));
}

static void loadConfigStep(Workspace* ws)
{
    ws->settings=ws->files.readSettings();
}

static void loadAccountsStep(Workspace* ws)
{
    ws->users.loadAccounts(ws->files);
}

static void loadRelationsStep(Workspace* ws)
{
    ws->users.loadRelations(ws->files);
}

static void loadIndexStep(Workspace* ws)
{
    ws->users.loadIndex(ws->files);
}

static void loadGroupsStep(Workspace* ws)
{
    ws->groups.load(ws->files);
}

static void loadPostsStep(Workspace* ws)
{
    ws->posts.loadPosts(ws->files);
}

static void loadCommentsStep(Workspace* ws)
{
    ws->posts.loadComments(ws->files);
}

static void validateTagsStep(Workspace* ws)
{
    ws->posts.validateTags(ws->files);
}

static void loadChatsStep(Workspace* ws)
{
    ws->chats.load(ws->files);
}

static void loadNotificationsStep(Workspace* ws)
{
    ws->notifications.load(ws->files);
}

Workspace::Workspace(const std::string& data)
    : files(data), users(events, settings.nextUser),
      posts(users, events, settings.nextPost, settings.nextComment),
      chats(users, events, settings.nextMessage),
      notifications(users, posts, events, settings.nextNotification),
      groups(users, posts, events, settings.nextGroup)
{
    posts.groupAccess(canViewGroup, canModerateGroup, &groups);
    events.listen(this);
}

void Workspace::onEvent(const Event& event)
{
    std::string line=event.action+" actor="+std::to_string(event.actor);
    if(event.receiver!=0)
    {
        line+=" target="+std::to_string(event.receiver);
    }
    if(event.post!=0)
    {
        line+=" post="+std::to_string(event.post);
    }
    if(event.subject!=0)
    {
        line+=" subject="+std::to_string(event.subject);
    }
    try
    {
        files.appendActivity(line);
    }
    catch(const DataError& error)
    {
        if(warnings_.empty() || warnings_.back()!=error.what())
        {
            warnings_.push_back(error.what());
        }
    }
}

void Workspace::recover(const std::string& name, LoadStepFn step, bool existing)
{
    if(!files.exists(name))
    {
        if(existing)
        {
            warnings_.push_back(name+" was missing. Its empty state will be rebuilt.");
        }
        return;
    }
    try
    {
        step(this);
    }
    catch(const AppError& error)
    {
        std::string warning=error.what();
        try
        {
            warning+=" Original copied to "+files.preserve(name)+".";
        }
        catch(const AppError& recoveryError)
        {
            writable_=false;
            warning+=" "+std::string(recoveryError.what());
        }
        warnings_.push_back(warning);
    }
}

void Workspace::load(bool demo)
{
    try
    {
        files.resumeSnapshot();
    }
    catch(const AppError& error)
    {
        writable_=false;
        warnings_.push_back("The last save could not be recovered. "+std::string(error.what()));
    }
    bool existing=files.exists("config.txt") || files.exists("users.dat") || files.exists("posts.dat") ||
        files.exists("follows.dat") || files.exists("messages.dat") || files.exists("groups.dat") ||
        files.exists("comments.dat") || files.exists("notifications.dat");
    recover("config.txt", loadConfigStep, existing);
    int warningsBeforeAccounts=warnings_.size();
    recover("users.dat", loadAccountsStep, existing);
    if(warningsBeforeAccounts!=warnings_.size())
    {
        writable_=false;
        warnings_.back()+=" Saving is disabled to protect related data.";
    }
    recover("follows.dat", loadRelationsStep, existing);
    recover("users_index.txt", loadIndexStep, existing);
    recover("groups.dat", loadGroupsStep, existing);
    recover("posts.dat", loadPostsStep, existing);
    recover("comments.dat", loadCommentsStep, existing);
    recover("tags.txt", validateTagsStep, existing);
    recover("messages.dat", loadChatsStep, existing);
    recover("notifications.dat", loadNotificationsStep, existing);
    if(!existing && demo && writable_)
    {
        seed();
        save();
        seeded_=true;
    }
}

void Workspace::save() const
{
    if(!writable_)
    {
        throw DataError("Saving is disabled because a recovery copy could not be made.");
    }
    files.writeSnapshot(prepareWorkspaceSnapshot, const_cast<Workspace*>(this));
    if(warnings_.empty())
    {
        cleanImages();
    }
}

void Workspace::eraseAccount(Id id)
{
    DynamicArray<Id> erasedGroups=groups.eraseAccount(id);
    for(int i=0;i<erasedGroups.size();i++)
    {
        DynamicArray<Id> groupPosts=posts.eraseGroup(erasedGroups[i]);
        for(int j=0;j<groupPosts.size();j++)
        {
            notifications.removePost(groupPosts[j]);
        }
    }
    DynamicArray<Id> accountPosts=posts.eraseAccount(id);
    for(int i=0;i<accountPosts.size();i++)
    {
        notifications.removePost(accountPosts[i]);
    }
    chats.removeAccount(id);
    notifications.removeAccount(id);
    users.erase(id);
    session.close(id);
}

void Workspace::eraseGroup(Id actor, Id group)
{
    groups.deleteStudy(actor, group);
    DynamicArray<Id> groupPosts=posts.eraseGroup(group);
    for(int i=0;i<groupPosts.size();i++)
    {
        notifications.removePost(groupPosts[i]);
    }
}

bool Workspace::tick(double now)
{
    DynamicArray<Id> expired=posts.expire(now);
    for(int i=0;i<expired.size();i++)
    {
        notifications.removePost(expired[i]);
    }
    return chats.advance(now) || !expired.empty();
}

void Workspace::finish(double now)
{
    DynamicArray<Id> expired=posts.expire(now+5);
    for(int i=0;i<expired.size();i++)
    {
        notifications.removePost(expired[i]);
    }
    if(writable_)
    {
        save();
    }
}

std::string Workspace::exportProfile(Id user) const
{
    const Account& account=users.require(user);
    std::string name="export_"+account.username()+".txt";
    int postCount=posts.profile(user, user).size();
    int followerCount=users.connected(user, true).size();
    int followingCount=users.connected(user, false).size();
    int streakCount=groups.streak(user).current();
    std::string output="FASTagram profile\n"+account.display()+" (@"+account.username()+
        ")\nRole: "+std::string(account.role())+"\nBio: "+account.bio()+
        "\nPosts: "+std::to_string(postCount)+"\nFollowers: "+std::to_string(followerCount)+
        "\nFollowing: "+std::to_string(followingCount)+
        "\nCurrent posting streak: "+std::to_string(streakCount)+" days\n";
    files.text(name, output);
    return joinPath(files.directory(), name);
}

static void sweepImageFolder(const std::string& baseDir, const char* folder, const DynamicArray<std::string>& live)
{
    std::string directory=joinPath(joinPath(baseDir, "images"), folder);
#ifdef _WIN32
    WIN32_FIND_DATAA data{};
    HANDLE handle=FindFirstFileA(joinPath(directory, "*").c_str(), &data);
    if(handle==INVALID_HANDLE_VALUE)
    {
        return;
    }
    do
    {
        if((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)==0)
        {
            std::string name=data.cFileName;
            if(name.size()>8 && name.substr(0, 4)=="img-" && name.substr(name.size()-4)==".png" && !live.contains(name))
            {
                std::remove(joinPath(directory, name).c_str());
            }
        }
    }
    while(FindNextFileA(handle, &data)!=0);
    FindClose(handle);
#else
    DIR* d=opendir(directory.c_str());
    if(d==nullptr)
    {
        return;
    }
    struct dirent* entry=nullptr;
    while((entry=readdir(d))!=nullptr)
    {
        std::string name=entry->d_name;
        if(name.size()>8 && name.substr(0, 4)=="img-" && name.substr(name.size()-4)==".png" && !live.contains(name))
        {
            std::string full=joinPath(directory, name);
            struct stat st{};
            if(stat(full.c_str(), &st)==0 && S_ISREG(st.st_mode))
            {
                std::remove(full.c_str());
            }
        }
    }
    closedir(d);
#endif
}

void Workspace::cleanImages() const
{
    DynamicArray<std::string> postImages;
    DynamicArray<std::string> avatars;
    DynamicArray<std::string> messageImages;
    const DynamicArray<Post*>& allPosts=posts.all();
    for(int i=0;i<allPosts.size();i++)
    {
        const DynamicArray<std::string>& imgs=allPosts[i]->images();
        for(int j=0;j<imgs.size();j++)
        {
            if(!postImages.contains(imgs[j]))
            {
                postImages.push_back(imgs[j]);
            }
        }
    }
    const DynamicArray<Account*>& allUsers=users.all();
    for(int i=0;i<allUsers.size();i++)
    {
        if(!allUsers[i]->avatar().empty() && !avatars.contains(allUsers[i]->avatar()))
        {
            avatars.push_back(allUsers[i]->avatar());
        }
    }
    const DynamicArray<ChatEntry>& allChats=chats.all();
    for(int i=0;i<allChats.size();i++)
    {
        const DynamicArray<Message*>& msgs=allChats[i].conversation->messages();
        for(int j=0;j<msgs.size();j++)
        {
            std::string img=msgs[j]->image();
            if(!img.empty() && !messageImages.contains(img))
            {
                messageImages.push_back(img);
            }
        }
    }
    sweepImageFolder(files.directory(), "posts", postImages);
    sweepImageFolder(files.directory(), "avatars", avatars);
    sweepImageFolder(files.directory(), "messages", messageImages);
}

void Workspace::seed()
{
    Id ayesha=users.create(AccountType::Student, "ayesha", "Ayesha Rehman", "campus26", "i26-1001");
    Id hamza=users.create(AccountType::Student, "hamza.k", "Hamza Khan", "campus26", "i26-1002");
    Id arqum=users.create(AccountType::Student, "arqum", "Arqum", "campus26", "i26-1003");
    Id fahad=users.create(AccountType::Student, "fahad", "Fahad", "campus26", "i26-1004");
    Id arif=users.create(AccountType::Student, "arif", "Arif", "campus26", "i26-1005");
    Id faculty=users.create(AccountType::Faculty, "prof.sara", "Prof. Sara Ahmed", "campus26");
    Id society=users.create(AccountType::Society, "robotics", "Robotics Society", "campus26");
    Id fastCampus=users.create(AccountType::Society, "fast.campus", "FAST Campus", "campus26");
    users.create(AccountType::Admin, "campus.admin", "Campus Admin", "campus26");
    users.create(AccountType::Bot, "practice.bot", "Practice Partner", "internal-bot");
    users.edit(ayesha, "Ayesha Rehman", "CS student. Mostly here for the robotics lab and campus coffee.", "", false);
    users.edit(hamza, "Hamza Khan", "OOP, badminton and study groups.", "", false);
    users.edit(arqum, "Arqum", "FAST Islamabad.", "", false);
    users.edit(fahad, "Fahad", "Just chillin.", "", false);
    users.edit(arif, "Arif", "Just chillin.", "", false);
    users.edit(society, "Robotics Society", "Build, program and test robots with us in the engineering lab.", "", false);
    users.edit(fastCampus, "FAST Campus", "Official FAST NUCES Islamabad campus feed.", "", false);
    users.follow(ayesha, hamza);
    users.follow(ayesha, society);
    users.follow(ayesha, arqum);
    users.follow(ayesha, fahad);
    users.follow(ayesha, arif);
    users.follow(ayesha, fastCampus);
    groups.joinSociety(ayesha, society);
    groups.joinSociety(hamza, society);
    groups.role(society, groups.society(society)->id(), ayesha, GroupRole::Moderator);
    long long baseNow=Time::now().seconds()-600;
    PostDraft item;
    item.type=PostType::Notice;
    item.caption="The library will stay open until 8 PM during project week. Bring your student ID. #campus";
    posts.create(faculty, item, Time(baseNow));
    item.type=PostType::Text;
    item.caption="Anyone up for an OOP revision session on Thursday? I'll bring notes on polymorphism. #study @ayesha";
    Id notes=posts.create(hamza, item, Time(baseNow+10));
    posts.addComment(ayesha, notes, 0, "Count me in. Let's meet by the library.");
    item.type=PostType::Poll;
    item.caption="What should we cover in the next Robotics Society workshop? #robotics";
    item.options.push_back("Line following");
    item.options.push_back("Arduino basics");
    item.options.push_back("Computer vision");
    Id poll=posts.create(society, item, Time(baseNow+20));
    posts.vote(ayesha, poll, 0);
    PostDraft lost;
    lost.type=PostType::LostFound;
    lost.title="Blue USB drive";
    lost.place="Lab 2";
    lost.caption="Found near the front desk. Message me if it belongs to you. #campus";
    lost.found=true;
    posts.create(hamza, lost, Time(baseNow+30));
    Id group=groups.createStudy(hamza, "OOP Revision");
    groups.invite(hamza, group, ayesha);
    item=PostDraft{};
    item.group=group;
    item.caption="Let's use this space to compare our class diagrams before Thursday.";
    posts.create(hamza, item, Time(baseNow+40));
}
