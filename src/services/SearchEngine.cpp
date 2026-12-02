#include "SearchEngine.h"
#include "core/RollNumber.h"

DynamicArray<const Account*> SearchEngine::people(Id viewer, const std::string& term, const DynamicArray<Id>* scope) const
{
    std::string rawTerm=term;
    if(!rawTerm.empty() && rawTerm[0]=='@')
    {
        rawTerm=rawTerm.substr(1);
    }
    std::string query=lower(rawTerm);
    DynamicArray<const Account*> matches;
    const DynamicArray<Account*>& allUsers=users_.all();
    for(int i=0;i<allUsers.size();i++)
    {
        const Account& account=*allUsers[i];
        if((scope==nullptr || scope->contains(account.id())) &&
            users_.visible(viewer, account.id(), false) &&
            (lower(account.display()).find(query)!=std::string::npos || account.username().find(query)!=std::string::npos))
        {
            matches.push_back(&account);
        }
    }
    for(int i=0;i<matches.size();i++)
    {
        for(int j=i+1;j<matches.size();j++)
        {
            if(matches[j]->username()<matches[i]->username())
            {
                const Account* tmp=matches[i];
                matches[i]=matches[j];
                matches[j]=tmp;
            }
        }
    }
    return matches;
}

DynamicArray<const Post*> SearchEngine::captions(Id viewer, const std::string& term) const
{
    if(!term.empty() && term[0]=='#')
    {
        return posts_.tagged(viewer, term.substr(1));
    }
    std::string query=lower(term);
    DynamicArray<const Post*> matches;
    const DynamicArray<Post*>& allPosts=posts_.all();
    for(int i=0;i<allPosts.size();i++)
    {
        const Post& post=*allPosts[i];
        if(post.group()==0 && posts_.visible(viewer, post) &&
            (lower(post.caption()).find(query)!=std::string::npos || lower(post.title()).find(query)!=std::string::npos))
        {
            matches.push_back(&post);
        }
    }
    FeedOrder cmp(FeedSort::Newest);
    for(int i=0;i<matches.size();i++)
    {
        for(int j=i+1;j<matches.size();j++)
        {
            if(cmp(matches[j], matches[i]))
            {
                const Post* tmp=matches[i];
                matches[i]=matches[j];
                matches[j]=tmp;
            }
        }
    }
    return matches;
}

DynamicArray<std::string> SearchEngine::tags(Id viewer, const std::string& term) const
{
    std::string rawTerm=term;
    if(!rawTerm.empty() && rawTerm[0]=='#')
    {
        rawTerm=rawTerm.substr(1);
    }
    std::string query=lower(rawTerm);
    DynamicArray<std::string> matches;
    const DynamicArray<TagEntry>& allTags=posts_.tags();
    for(int i=0;i<allTags.size();i++)
    {
        if(allTags[i].tag.find(query)!=std::string::npos && !posts_.tagged(viewer, allTags[i].tag).empty())
        {
            matches.push_back(allTags[i].tag);
        }
    }
    return matches;
}
