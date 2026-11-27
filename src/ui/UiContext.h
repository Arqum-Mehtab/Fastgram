#pragma once
#include "services/Workspace.h"
#include "services/ImageStore.h"
#include "ui/widgets/Modal.h"
#include "ui/widgets/Toast.h"

namespace ftg {
class UiContext {
public:
    UiContext(Workspace& workspace, std::filesystem::path resourceRoot)
        : data(workspace), images(workspace.files.directory(), resourceRoot), resources(std::move(resourceRoot)) {}
    bool perform(const std::function<void()>& operation, std::string success = {}, bool persist = true);
    Id me() const { return data.session.active(); }
    bool pressed(int key) const;
    Workspace& data;
    ImageStore images;
    const std::filesystem::path resources;
    std::vector<std::filesystem::path> dropped;
    Toast toast;
    Modal modal;
    const std::string* focus = nullptr;
    const std::string* selection = nullptr;
    bool blockInput = false;
    bool showLayout = false;
    bool demoAvailable = false;
    std::string tooltip;
    std::vector<const std::string*> fields;
    std::vector<int> keys;
};
}
