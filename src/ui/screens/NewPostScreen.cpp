#include "NewPostScreen.h"
#include "HomeScreen.h"
#include "ScreenManager.h"
#include "ImagePickerScreen.h"
#include "core/Error.h"
#include "core/TextParser.h"
#include <algorithm>

namespace ftg {
NewPostScreen::NewPostScreen(UiContext& context, Id group, PostType type)
    : ScrollScreen(context, "New post"), type_(type), group_(group) {}
bool NewPostScreen::choose(const std::filesystem::path& file) {
    return ui_.perform([&] {
        const auto max = type_ == PostType::Carousel ? 5u : 1u;
        if (type_ != PostType::Carousel && type_ != PostType::Photo) throw RuleError("Select Photo or Carousel first.");
        if (pictures_.size() >= max) throw RuleError("Remove an image before adding another.");
        ImageEditor image;
        image.open(file);
        pictures_.push_back(std::move(image));
        selected_ = pictures_.size() - 1;
    }, {}, false);
}
void NewPostScreen::publish(ScreenManager& screens) {
    if (!ui_.perform([&] {
        PostDraft draft;
        draft.type = type_; draft.caption = caption_; draft.title = title_; draft.place = place_;
        draft.group = group_; draft.found = found_;
        if (type_ == PostType::Poll)
            for (const auto& option : options_) if (!option.empty()) draft.options.push_back(option);
        if (type_ == PostType::Photo || type_ == PostType::Carousel) {
            if (pictures_.empty() || (type_ == PostType::Carousel && pictures_.size() < 2))
                throw RuleError(type_ == PostType::Photo ? "Add an image." : "Add at least two images.");
            const auto amount = type_ == PostType::Photo ? 1 : pictures_.size();
            for (std::size_t index = 0; index < amount; ++index)
                draft.images.push_back(ui_.images.save(ImageFolder::Posts, pictures_[index].render(1080)));
        }
        ui_.data.posts.create(ui_.me(), draft);
    }, "Post published.")) return;
    caption_.clear(); title_.clear(); place_.clear(); options_ = {}; pictures_.clear(); selected_ = 0;
    scroll_.reset();
    if (group_) {
        screens.back();
    } else {
        // Publishing opens the newest feed at the top, even after browsing an older post.
        screens.setTab(Tab::Home, std::make_unique<HomeScreen>(ui_));
        screens.select(Tab::Home);
    }
}
void NewPostScreen::render(Page& page, ScreenManager& screens) {
    page.heading(group_ ? "New study group post" : "Create a post");
    page.text(group_ ? "Only members of this group can read your post." : "Share something with your campus community.");
    const std::array<PostType, 6> types{PostType::Text, PostType::Photo, PostType::Carousel, PostType::Poll, PostType::LostFound, PostType::Notice};
    const std::array<const char*, 6> names{"Text", "Photo", "Carousel", "Poll", "Lost / found", "Notice"};
    const bool allowNotice = !group_ && ui_.data.users.require(ui_.me()).canNotice();
    const auto line = page.row(36);
    for (int i = 0; i < 3; ++i)
        if (page.button(Page::part(line, i, 3), names[i], type_ == types[i])) type_ = types[i];
    const auto lower = page.row(36, 19);
    const int count = group_ ? 1 : (allowNotice ? 3 : 2);
    for (int i = 0; i < count; ++i)
        if (page.button(Page::part(lower, i, count), names[i + 3], type_ == types[i + 3])) type_ = types[i + 3];
    page.field(caption_, type_ == PostType::Poll ? "Question" : "Caption", 200);
    page.text(std::to_string(textLength(caption_)) + " / 200", 13);
    if (type_ == PostType::Poll) {
        for (unsigned i = 0; i < options_.size(); ++i)
            page.field(options_[i], "Option " + std::to_string(i + 1) + (i >= 2 ? " (optional)" : ""), 64);
    }
    if (type_ == PostType::LostFound) {
        page.field(title_, "Item", 64);
        page.field(place_, "Place", 64);
        if (page.toggle("This is a found item", found_)) found_ = !found_;
    }
    if (type_ == PostType::Photo || type_ == PostType::Carousel) {
        if (!ui_.blockInput) for (const auto& dropped : ui_.dropped) choose(dropped);
        if (page.button("Browse images")) {
            screens.push(std::make_unique<ImagePickerScreen>(ui_, [this](const auto& path) { return choose(path); }));
        }
        page.text("You can also drop an image onto this window.", 14);
        if (!pictures_.empty()) {
            const auto countPictures = type_ == PostType::Photo ? 1u : pictures_.size();
            selected_ = std::min(selected_, countPictures - 1);
            if (countPictures > 1) {
                const auto strip = page.row(34);
                for (std::size_t i = 0; i < countPictures; ++i)
                    if (page.button(Page::part(strip, static_cast<int>(i), static_cast<int>(countPictures)),
                                    std::to_string(i + 1), i == selected_)) selected_ = i;
            }
            pictures_[selected_].draw(page);
            if (page.button("Remove selected image")) {
                pictures_.erase(pictures_.begin() + static_cast<std::ptrdiff_t>(selected_));
                selected_ = 0;
            }
        }
    }
    if (page.button("Publish", true)) publish(screens);
}
}
