# FASTagram progress

## Specification and plan

- Read the 20-page handbook and inspected the wireframes on PDF pages 4 and 5.
- Mapped all 77 handbook feature IDs to classes, dependencies and acceptance checks in REQUIREMENTS.md.
- Detected Visual Studio Community 2022 17.13.2, MSVC 14.43.34808 and CMake 3.30.5. The installed 2019 Build Tools are not the selected toolchain.
- Use the workspace's raylib source snapshot as the offline dependency. Keep the C starter and its old generated project separate from the C++ application targets.

## Milestones

| Phase | Scope | State |
| --- | --- | --- |
| 0 | CMake, Windows window, custom controls, screen ownership, startup | Debug x64 built and launched for four frames. SDK 10.0.22621, OpenGL 3.3. |
| 1 | Account model, validation, FTG1 storage, isolated tests | Debug x64 built. CTest account_storage passed, including invalid tags, truncated records and derived account round trips. |
| 2 | Authentication, session, profile and privacy | In progress |
| 3 | Posts, filters, crop and managed images | Pending |
| 4 | Feed, Explore, search and social graph | Pending |
| 5 | Comments, likes, notifications and undo | Pending |
| 6 | Chat, delivery state and delayed Bot | Pending |
| 7 | Campus board, society, groups, streaks and badges | Pending |
| 8 | Settings, export, cascades and integration | Pending |
| 9 | Debug/Release tests, GUI and clean ZIP validation | Pending |
