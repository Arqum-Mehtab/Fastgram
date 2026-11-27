#include "Bot.h"

namespace ftg {
AccountType Bot::type() const { return AccountType::Bot; }
const char* Bot::role() const { return "Practice bot"; }
bool Bot::allowsPasswordLogin() const { return false; }
std::string Bot::response(std::string_view prompt) const {
    if (prompt.find("study") != std::string_view::npos) return "Try creating a private study group from the Campus board.";
    if (prompt == "[Photo]") return "Photo received. Your image message is working!";
    return "Thanks for your message! Ask me about a study group, or try sending a photo.";
}
}
