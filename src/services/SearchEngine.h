#pragma once
#include "PostManager.h"
#include "core/DynamicArray.h"
#include <string>

class SearchEngine
{
public:
    SearchEngine(const UserManager& users, const PostManager& posts) : users_(users), posts_(posts) {}
    DynamicArray<const Account*> people(Id viewer, const std::string& term, const DynamicArray<Id>* scope=nullptr) const;
    DynamicArray<const Post*> captions(Id viewer, const std::string& term) const;
    DynamicArray<std::string> tags(Id viewer, const std::string& term) const;
private:
    const UserManager& users_;
    const PostManager& posts_;
};
