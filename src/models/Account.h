#pragma once
#include "core/Serializable.h"

namespace ftg {
enum class AccountType : std::uint8_t { Student = 1, Faculty, Society, Admin, Bot };
class Account : public Serializable {
public:
    virtual AccountType type() const = 0;
    virtual const char* role() const = 0;
    virtual bool canNotice() const { return false; }
    virtual bool canDeletePost(Id owner) const;
    virtual bool allowsPasswordLogin() const { return true; }
    virtual std::string response(std::string_view) const { return {}; }
    std::uint8_t tag() const override { return static_cast<std::uint8_t>(type()); }
    Id id() const override { return id_; }
    const std::string& username() const { return username_; }
    const std::string& display() const { return display_; }
    const std::string& roll() const { return roll_; }
    const std::string& bio() const { return bio_; }
    const std::string& avatar() const { return avatar_; }
    bool isPrivate() const { return private_; }
    bool canShowContent(bool owner, bool approved) const { return owner || !private_ || approved; }
    void setPrivate(bool value) { private_ = value; }
    void initialize(Id id, std::string_view username, std::string_view display, std::string_view password, std::string_view roll);
    void edit(std::string_view display, std::string_view bio, std::string_view avatar);
    bool authenticates(std::string_view password) const;
    void write(Writer& out) const override;
    void read(Reader& in) override;
private:
    void setUsername(std::string_view username);
    void setRoll(std::string_view roll);
    Id id_ = 0;
    std::string username_, display_, roll_, bio_, avatar_;
    std::uint64_t salt_ = 0, hash_ = 0;
    bool private_ = false;
};
}
