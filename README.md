# FASTagram

A C++ desktop social media application built with **raylib**, designed with a clean layered architecture and local file-backed persistence.

---

## Table of Contents
1. [How Everything Runs](#how-everything-runs)
2. [Architecture & Dependency Rules](#architecture--dependency-rules)
3. [Project Structure](#project-structure)
4. [Prerequisites](#prerequisites)
5. [Building & Running the Project](#building--running-the-project)
6. [Team Git Workflow](#team-git-workflow)
7. [Additional Documentation](#additional-documentation)

---

## How Everything Runs

FASTagram runs as a single native desktop executable powered by **raylib** for window management, 2D rendering, font/texture loading, and input handling.

### Runtime Lifecycle
1. **Initialization (`app`)**:
   - Opens the raylib window, sets the target FPS, and initializes UI themes, fonts, and textures from `resources/`.
   - Initializes application services and loads existing user, post, and social graph records from `data/`.
2. **Main Frame Loop (`app` → `ui` → `services`)**:
   - **Input & Events**: Captures keyboard typing, mouse clicks, hover states, and scroll wheel input for feeds and modals.
   - **State Updates**: UI screens delegate business actions (login/signup, creating posts, liking, commenting, following, searching) to `services`, which validate rules and mutate `models`.
   - **Rendering**: Draws the active screen (Auth, Home Feed, Profile, Explore/Search, Notifications, Post Composer) using immediate-mode raylib primitives and UI components.
3. **Persistence (`services` → `data/`)**:
   - State changes are serialized to local files inside `data/`.
   - Note: `data/` is git-ignored so each team member can test with their own local accounts and posts without causing merge conflicts.

---

## Architecture & Dependency Rules

To keep the codebase modular and prevent circular dependencies, all modules follow a strict **top-down dependency flow**:

```text
app  ──▶  ui  ──▶  services  ──▶  models  ──▶  core
```

| Layer | Responsibility | Allowed Dependencies |
| :--- | :--- | :--- |
| **`app`** | Entry point (`main`), application lifecycle, global state wiring, main loop. | `ui`, `services`, `models`, `core` |
| **`ui`** | Screens, reusable widgets (buttons, text inputs, post cards), layout, rendering. | `services`, `models`, `core`, `raylib` |
| **`services`** | Business logic, authentication, feed ranking/filtering, file I/O persistence. | `models`, `core` |
| **`models`** | Pure data structures (`User`, `Post`, `Comment`, `Notification`, etc.). | `core` |
| **`core`** | Low-level utilities, string/date helpers, ID generators, constants, error types. | Standard Library only |

> **Important:** Lower layers must never include headers from upper layers (for example, `models` and `services` must not include `ui` headers). See `AGENTS.md` for full coding conventions.

---

## Project Structure

```text
FASTagram/
├── src/
│   ├── app/                  # Application bootstrap and main loop
│   ├── ui/                   # Screens, reusable UI components, styling/theme
│   ├── services/             # Business logic and local data persistence
│   ├── models/               # Domain entities (User, Post, Comment, etc.)
│   └── core/                 # Shared helpers, constants, and utilities
├── tests/                    # Unit and service-level tests
├── vendor/
│   └── raylib/               # Bundled raylib library (no external install needed)
├── resources/                # Static fonts, icons, logos, and default textures
├── data/                     # Runtime local storage (auto-generated, git-ignored)
├── build-VisualStudio2022.bat
├── build-VisualStudio2026.bat
├── build-MinGW-W64.bat
├── CMakeLists.txt
├── FASTagram.sln
├── REQUIREMENTS.md           # Functional & technical feature specifications
├── AGENTS.md                 # Architecture rules & contributor guidelines
├── PROGRESS.md               # Milestone and task completion tracker
├── DEMO-GUIDE.md             # Walkthrough script for project demos
└── CREDITS.txt               # Third-party asset and library attributions
```

---

## Prerequisites

- **OS:** Windows 10 / 11
- **Git:** Installed and configured with your GitHub account
- **C++ Toolchain (choose one):**
  - **Visual Studio 2022 or 2026** with the *"Desktop development with C++"* workload
  - **MinGW-w64** (GCC with C++17 support) + **CMake**

You do **not** need to download or install `raylib` separately—it is already bundled inside `vendor/raylib/`.

---

## Building & Running the Project

### 1. Clone the Repository
```bash
git clone https://github.com/<your-username>/FASTagram.git
cd FASTagram
```

### 2. Build & Run

#### Option A: Visual Studio (Recommended)
1. Run the batch script matching your Visual Studio version:
   ```bash
   .\build-VisualStudio2022.bat
   ```
   *(or `.\build-VisualStudio2026.bat` if using VS 2026)*
2. Open **`FASTagram.sln`** in Visual Studio.
3. Set the startup project to **FASTagram**, select **`Debug`** or **`Release`** (`x64`), and press **`F5`** (or **`Ctrl + F5`**) to build and run.

#### Option B: MinGW-w64
Run the MinGW build script from your terminal:
```bash
.\build-MinGW-W64.bat
```

#### Option C: CMake CLI
```bash
cmake -B build
cmake --build build --config Release
```

> **Working Directory Tip:** Make sure you run the compiled executable from the repository root (or ensure `resources/` is copied next to the `.exe`) so fonts and icons load properly.

---

## Team Git Workflow

To avoid overwriting each other's work, **never push directly to `main`**. Follow this workflow for every task:

1. **Sync `main` before starting new work:**
   ```bash
   git checkout main
   git pull origin main
   ```

2. **Create a dedicated feature branch:**
   ```bash
   git checkout -b feature/<your-feature-name>
   ```
   *(Examples: `feature/feed-ui`, `feature/auth-service`, `fix/scroll-bug`)*

3. **Code, build, and test locally:**
   - Respect the `app → ui → services → models → core` layer order.
   - Update `PROGRESS.md` when completing a feature or milestone.

4. **Commit and push your branch:**
   ```bash
   git status
   git add .
   git commit -m "feat(<module>): short description of changes"
   git push -u origin feature/<your-feature-name>
   ```

5. **Open a Pull Request (PR):**
   - Go to the repository on GitHub, open a PR from your branch into `main`, and ask a teammate to review before merging.

---

## Additional Documentation

- **`REQUIREMENTS.md`** — Full list of features, user stories, and acceptance criteria.
- **`AGENTS.md`** — Detailed coding standards, layer boundaries, and AI/contributor rules.
- **`PROGRESS.md`** — Current development status and completed tasks.
- **`DEMO-GUIDE.md`** — Step-by-step guide for demonstrating the app during evaluations.