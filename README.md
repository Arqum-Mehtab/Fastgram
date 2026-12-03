# FASTagram

A desktop social app for **FAST NUCES Islamabad** campus life, built from scratch in **C++17** and **raylib** for our Object-Oriented Programming semester project.

No servers, no external UI frameworks (`raygui` / `ImGui`), and no database engines — every button, text box, scroll view, feed card, and binary storage layer is written by hand and runs locally on one machine.

---

## Quick Start (Visual Studio)

1. Clone the repo and open `FASTagram.sln` in Visual Studio (with **Desktop development with C++** installed).
2. Pick **Debug | x64** or **Release | x64**.
3. Make sure **FASTagram** is set as the startup project, then press **F5** (or **Ctrl + F5**) to build and run.

> Everything needed to compile — including `raylib 6.5-dev` and GLFW — is already bundled in `vendor/raylib/`. No extra downloads or path setup required.

Output binaries are placed in:
```text
bld/native/x64/<Configuration>/FASTagram.exe
bld/native/x64/<Configuration>/FASTagramTests.exe
```

---

## Seeded Accounts

On first launch, FASTagram seeds a campus community into the `data/` folder next to the executable. All interactive accounts use the password **`campus26`** (sign-up creates new Student accounts with roll-number validation like `i26-4242`).

| Name | Username | Role | Roll No. |
| :--- | :--- | :--- | :--- |
| Fatima | `fatima` | Student | `i26-1001` |
| Hamza Khan | `hamza.k` | Student | `i26-1002` |
| Arqum | `arqum` | Student | `i25-0896` |
| Fahad | `fahad` | Student | `i25-0981` |
| Arif | `arif` | Student | `i25-0967` |
| Prof. Sara Ahmed | `prof.sara` | Faculty | — |
| Robotics Society | `robotics` | Society | — |
| FAST Campus | `fast.campus` | Society | — |
| Campus Admin | `campus.admin` | Admin | — |
| Practice Partner | `practice.bot` | Bot | — *(auto-replies in DMs)* |

---

## What's Inside

- **Feeds & Posts:** Photo, text, multi-image carousel, poll, pinned campus notice, and lost-and-found posts. Feeds sort by newest, most liked, or following.
- **Image Pipeline:** Drag-and-drop or browse images, square-crop on a deep-copied buffer, and stack grayscale, brightness, contrast, and blur filters before publishing.
- **Social Graph & Privacy:** Follow/unfollow, private account follow requests, block/mute/restrict rules, `#hashtags`, `@mentions`, and 5-second undo on post deletion.
- **Campus Extras:** Society pages, private study groups (`OOP Revision`), posting streaks & badges, and a local auto-reply bot (`practice.bot`) for testing DMs.
- **Themes & Shortcuts:** Runtime Dark Academia / Light theme switch, `Ctrl+N` (new post), `Esc` (back / close modal), `F11` (fullscreen), `F1` (layout overlay), and `Ctrl+A` / `Ctrl+V` in text fields.

---

## Architecture

The codebase is split into five strict top-down layers (lower layers never include upper layers):

```text
src/
├── core/       # Time, RollNumber, Theme, Session, EventBus, Reader/Writer, DynamicArray
├── models/     # Polymorphic Account, Post, Comment, Message, Notification, Group, Badge
├── services/   # UserManager, PostManager, ChatManager, NotificationManager, SearchEngine, ImageStore, FileManager
├── ui/         # Custom Widget & Screen hierarchies, ImageEditor, PostCard, UiContext
└── app/        # Application lifecycle, DataDirectoryLock, main.cpp
```

Model classes stay completely independent of `raylib` window code; `PostCard` and screen renderers handle drawing.

---

## Local Storage (`FTG1`)

All state lives inside `data/` beside the executable:
- **Binary `.dat` files** (`users.dat`, `posts.dat`, `comments.dat`, `messages.dat`, `follows.dat`, `notifications.dat`, `groups.dat`) using an `FTG1` header, version check, type tags, and atomic temp-file replacement on save.
- **Plain-text files** (`config.txt`, `users_index.txt`, `tags.txt`, `activity.log`, `export_<username>.txt`) for human-readable config, quick lookups, and event logging.

---

## Running Tests

`FASTagramTests.exe` runs six self-contained suites (each creates and cleans up its own temporary data folder):

```powershell
.\bld\native\x64\Debug\FASTagramTests.exe account
.\bld\native\x64\Debug\FASTagramTests.exe posts
.\bld\native\x64\Debug\FASTagramTests.exe communication
.\bld\native\x64\Debug\FASTagramTests.exe campus
.\bld\native\x64\Debug\FASTagramTests.exe recovery
.\bld\native\x64\Debug\FASTagramTests.exe image
```

---

## Credits

See [`CREDITS.txt`](CREDITS.txt) for `raylib`, GLFW, fonts, and artwork attributions.
