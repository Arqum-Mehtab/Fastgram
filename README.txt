FASTagram
=========
A C++17 and raylib desktop social app for FAST campus life. All accounts and posts
live on the local computer. The project was developed with OpenAI Codex assistance
from the provided FASTagram handbook. The authorship and assistance are disclosed
for demonstration and viva preparation. See CREDITS.txt for dependency and artwork
attribution.

Build in Visual Studio
----------------------
1. Extract FASTagram-submission.zip to a writable folder.
2. Open FASTagram.sln. Install the Desktop development with C++ workload,
   MSVC v143, and a Windows 10 or 11 SDK if needed.
3. Select Debug | x64 or Release | x64. Set FASTagram as the startup project
   if Visual Studio has selected a different target. Build Solution and run.
4. Find FASTagram.exe and FASTagramTests.exe in bld\native\x64\<configuration>.

No download or absolute dependency path is needed to build. The raylib 6.5-dev
workspace snapshot and its bundled GLFW sources are in vendor/raylib. The native
solution targets the installed v143 toolset. CMake can also generate a solution
for a compatible installed Visual Studio version.

CMake alternative from a Visual Studio 2022 Developer PowerShell
---------------------------------------------------------------
  cmake -S . -B bld/fastagram -G "Visual Studio 17 2022" -A x64
  cmake --build bld/fastagram --config Debug --parallel
  cmake --build bld/fastagram --config Release --parallel
  ctest --test-dir bld/fastagram -C Debug --output-on-failure
  ctest --test-dir bld/fastagram -C Release --output-on-failure

CMake executables are in bld\fastagram\Debug and bld\fastagram\Release.
For the native solution, run FASTagramTests.exe with each argument below.
  account, posts, communication, campus, recovery, image
Each suite creates its own temporary data directory and removes it afterward.

Run and demo data
-----------------
Double-click FASTagram.exe to open Login. On first use, demo accounts are seeded.
The demo password for ayesha, hamza.k, prof.sara, robotics and campus.admin is
campus26. Search for practice.bot to chat with the bot. The bot does not sign in.
Sign-up creates Student accounts. Faculty, Society and Admin identities are
provisioned as seeded demo accounts so sign-up cannot grant elevated permissions.
Student rolls use a campus letter, two year digits, a hyphen and four digits.
The app normalizes username and roll case. Example available roll i26-4242.

Launch with --data <directory> to choose a data folder. The default is data beside
the executable. --empty starts a new folder without demo seeding. A setting is
stored per data folder and a file lease prevents multiple app instances from
writing to the same folder. --smoke-test renders four frames and exits.
--demo-view authenticates the seeded ayesha account with its public test password
and opens Home for rendering checks. --capture renders a smoke test and saves
smoke.png in the selected data folder. Use isolated data for smoke checks.

Use the top pin and paper-plane buttons for Campus and Messages. The bottom bar
opens Home, Explore, New post, Notifications and Profile. Ctrl+N opens New post,
Esc closes a dialog or returns to the last screen, F11 toggles full screen, and F1
toggles the layout overlay. Mouse wheel scrolls. Tab moves among entry fields.
Enter submits the active form where available. Ctrl+A and Ctrl+V work in fields.

For images, use Browse images, put PNG/JPEG/BMP files in the data folder's import
subfolder, or drop a file on the editor, profile editor or chat. Originals stay
where they are. Square crop and cumulative filters apply to a deep copy. The
managed folders under data/images hold imported posts, avatars and chat photos.
The build copies bundled resources beside each executable.

Architecture and storage
------------------------
src/core contains the clock, roll, session, theme, events and bounded binary
reader and writer. src/models contains polymorphic, raylib-free data objects.
src/services implements visibility, event listeners and file storage. src/ui
contains custom widgets, screens and renderers. src/app runs the main loop and
owns the workspace, graphics and screen manager. Model classes expose virtual
content and permission operations. PostCard and the chat UI render these
through shared views. ScreenManager owns persistent tabs and a stack of detail
screens. Conversation owns its Message objects. IDs connect posts to comments,
notifications, accounts and memberships across storage files.

Data files use the FTG1 magic, little-endian uint32 version and count, then
one-byte tags, uint32 payload lengths and records whose first field is an ID.
Records use length-prefixed strings and lists. On save all files are staged
before replacement. The next run can replay a committed save that was interrupted
while copying individual files. Damaged independent files produce a startup
warning with a .damaged-N copy where possible. The username and hashtag text
indexes are validated against the binary source records and rebuilt if needed.
An unreadable accounts table disables saving to protect dependent records.
The log is appended by an event listener. Actions persist as they finish and the
app saves again at shutdown. Deletion is immediately persisted, and undo is
available for five seconds while the application is still open. Unused imported
images are removed after the post, account or conversation is permanently removed.

Passwords are stored as per-account salted, iterated FNV-style demo hashes.
This hash is noncryptographic and unsuitable for real credentials. File storage
is local and unencrypted. Use the demo app with made-up passwords and data.
The posting streak counts consecutive UTC calendar dates. Search folds ASCII case.
Entries are stored as UTF-8. The font atlas covers basic Latin and Latin extensions.

See DEMO-GUIDE.md for guided scenarios, REQUIREMENTS.md for feature coverage,
and PROGRESS.md for build and verification results. Advanced and Bonus features
are outside the delivered Core scope.
