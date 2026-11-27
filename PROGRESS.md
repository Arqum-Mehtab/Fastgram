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
| 2 | Authentication, session, profile and privacy | Connected sign-up, sign-in, profile and account actions. Account and privacy service checks pass. |
| 3 | Posts, filters, crop and managed images | All Core post types and the image editor are wired. Automated crop, stacking, JPEG and managed PNG round trips pass. |
| 4 | Feed, Explore, search and social graph | Sorting, private visibility, hashtag indexing and relationships pass domain checks. Opened Explore and a post tile in the Windows GUI. |
| 5 | Comments, likes, notifications and undo | Domain interaction, undo and notification checks pass. Entered and added a comment in the Windows GUI. |
| 6 | Chat, delivery state and delayed Bot | Chat, status transitions and delayed bot replies pass automated restart checks. |
| 7 | Campus board, society, groups, streaks and badges | Notice permissions, claims, society membership, study group roles and badges pass campus checks. |
| 8 | Settings, export, cascades and integration | Atomic save replay, export, blocking and deletion cascades pass tests. |
| 9 | Debug/Release tests, GUI and clean ZIP validation | Six suites passed in Debug and Release x64. Clean ZIP and interactive validation details below. |

## Verification

- The six suites are account_storage, posts_visibility, communications, campus_cleanup, startup_recovery and image_pipeline. The native executable takes the arguments account, posts, communication, campus, recovery and image.
### Build and automated tests

- MSBuild 17.13.15 built the portable solution from an independent, clean extraction under the workspace. Debug x64 and Release x64 each produced zero warnings and zero errors. All six standalone suites passed in both configurations.
- CMake and CTest separately passed 6/6 in Debug x64 (1.22 seconds) and 6/6 in Release x64 (0.77 seconds). The tests cover poll option and caption limits, profile edits, reply likes and unlikes across reloads, feed sorting, permission checks, broken-file recovery, and each image filter alone and in combination.
- On separate application launches, Debug rendered Login at 480 × 820 and Release reopened the same data at 360 × 640 and rendered Home. All seven binary tables matched byte-for-byte. A second process restart after GUI interactions preserved all seven tables and the dark theme. The captured screens showed the bundled fonts, photos and avatars.
- Checked the application sources, project files, and build instructions for machine-specific Windows paths.

### Windows GUI

- Navigated all five tabs. Opened a tile from Explore, typed and added a comment, and observed its count and success message. Browsed a sample photo, applied grayscale, published, opened the profile photo grid and inspected the square result. Double-clicking the photo set its like count to one and the Like control returned it to zero.
- Canceled a post deletion and observed the photo remain. Confirmed deletion and observed the count fall and the Undo control appear. The automated test restored a post at 4.999 seconds and rejected an attempt at five seconds. The interactive attempt did not restore the photo.
- Sent a greeting to the local practice bot, read its reply from the inbox and opened the conversation from a notification. Sent a photo and observed the rendered attachment. The chat displayed Sent, Delivered and Seen during the text and image workflows. Marked all notifications read and cleared them with confirmation.
- Switched to dark theme and inspected Settings, Activity, Chat, Explore and Campus. Tested Escape, Ctrl+N, F1 and F11. The wide fullscreen capture showed the centered app column. Followed a hashtag from Campus and filtered accounts in Explore. The Robotics Society page showed its posts and reflected leaving (two members to one) and rejoining (one back to two).
- Publishing from a scrolled Home initially kept the previous scroll position. Updated the successful public publish path to open a fresh newest-first Home feed. Both final builds include this correction. The Windows control session could no longer identify the foreground window after the restart, so a second interactive publish on that executable remains open.
- Remaining end-to-end checks include the complete two-account sign-in and switching walkthrough, external file drag-and-drop, carousel controls and nested reply collapse. DEMO-GUIDE.md contains the manual scenarios. REQUIREMENTS.md records the acceptance status for each feature.

## Design decisions

- Student sign-up validates a campus-letter roll format. Elevated roles are seeded as local demo identities. The password hashing mechanism is demonstration-only.
- A private study group is an explicit audience. Group members can see its feed, subject to blocks and muting, even if a member's public profile is private.
- Undo uses a five-second in-memory window. Saving immediately excludes deleted content. Shutdown finalizes deletions and unreferenced managed images.
- Post cards and chat views render shared virtual model data. Models keep raylib outside their headers, while image editing uses raylib-owned buffers behind an RAII type.
- All 23 Advanced features and ten Bonus features are outside the delivered scope. The Core workflows have a shared integrated checkpoint after the separate foundation and account/storage checkpoints.
