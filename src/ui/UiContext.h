#pragma once
#include "core/DynamicArray.h"
#include "core/Error.h"
#include "services/Workspace.h"
#include "services/ImageStore.h"
#include "ui/widgets/Modal.h"
#include "ui/widgets/Toast.h"
#include <string>

class UiContext
{
public:
    UiContext(Workspace& workspace, const std::string& resourceRoot)
        : data(workspace), images(workspace.files.directory(), resourceRoot), resources(resourceRoot) {}

    template <typename Fn>
    bool perform(Fn operation, const std::string& success="", bool persist=true)
    {
        try
        {
            operation();
            if(persist)
            {
                data.save();
            }
            if(!success.empty())
            {
                toast.show(success);
            }
            return true;
        }
        catch(const RuleError& error)
        {
            toast.show(error.what(), 5);
        }
        catch(const AppError& error)
        {
            modal.open("FASTagram error", error.what());
        }
        return false;
    }

    Id me() const
    {
        return data.session.active();
    }
    bool pressed(int key) const;
    Workspace& data;
    ImageStore images;
    const std::string resources;
    DynamicArray<std::string> dropped;
    Toast toast;
    Modal modal;
    const std::string* focus=nullptr;
    const std::string* selection=nullptr;
    bool blockInput=false;
    bool showLayout=false;
    bool demoAvailable=false;
    std::string tooltip;
    DynamicArray<const std::string*> fields;
    DynamicArray<int> keys;
};
