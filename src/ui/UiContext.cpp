#include "UiContext.h"
#include "core/Error.h"
#include <algorithm>

namespace ftg {
bool UiContext::pressed(int key) const { return std::find(keys.begin(), keys.end(), key) != keys.end(); }
bool UiContext::perform(const std::function<void()>& operation, std::string success, bool persist) {
    try {
        operation();
        if (persist) data.save();
        if (!success.empty()) toast.show(std::move(success));
        return true;
    } catch (const RuleError& error) {
        toast.show(error.what(), 5);
    } catch (const std::exception& error) {
        modal.open("FASTagram error", error.what());
    }
    return false;
}
}
