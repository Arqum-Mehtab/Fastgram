#pragma once
#include "PostManager.h"
namespace ftg {
class SearchEngine {
public:
    SearchEngine(const UserManager& users, const PostManager& posts) : users_(users), posts_(posts) {}
    std::vector<const Account*> people(Id viewer, std::string_view term, const std::vector<Id>* scope = nullptr) const;
    std::vector<const Post*> captions(Id viewer, std::string_view term) const;
    std::vector<std::string> tags(Id viewer, std::string_view term) const;
private:
    const UserManager& users_;
    const PostManager& posts_;
};
}
