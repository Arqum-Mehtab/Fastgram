# FASTagram requirements and acceptance matrix

The 20-page FASTagram project handbook defines 54 Core and 23 Advanced items. This initial matrix records planned classes and matching source files in `src/core`, `src/models`, `src/services`, `src/ui`, or `src/app`. A feature starts as **Missing**. Other statuses are **Partial**, **Implemented, awaiting full verification**, and **Verified**. A successful build alone does not verify a feature.

| ID | Tier | Prerequisites | Planned classes and source pairs | Acceptance check | Status |
| --- | --- | --- | --- | --- | --- |
| A1 | Core | — | `Account.h/.cpp`, `UserManager.h/.cpp`, `LoginScreen.h/.cpp` | Reject empty fields, short passwords and case-insensitive duplicate usernames. | Missing |
| A2 | Core | A1 | `UserManager.h/.cpp`, `Session.h/.cpp`, `LoginScreen.h/.cpp` | Reject invalid credentials, authenticate after restart and return to Login on logout. | Missing |
| A3 | Core | A1 | `Account.h/.cpp`, `Student.h/.cpp`, `Faculty.h/.cpp`, `Society.h/.cpp`, `Admin.h/.cpp`, `Bot.h/.cpp` | Check badges and notice/post moderation permissions via Account pointers. | Missing |
| A4 | Core | A2 | `Account.h/.cpp`, `UserManager.h/.cpp`, `EditProfileScreen.h/.cpp`, `ImageStore.h/.cpp` | Update display name, bio and avatar, then visit feed and profile and restart. | Missing |
| A5 | Core | A2 R2 | `Account.h/.cpp`, `UserManager.h/.cpp`, `SearchEngine.h/.cpp` | Compare profile, feed, grid, search and direct post access before and after approval. | Missing |
| A6 | Core | A2 | `UserManager.h/.cpp`, `Application.h/.cpp`, `SettingsScreen.h/.cpp` | Cancel deletion, then confirm and verify removal of all dependent records after restart. | Missing |
| A7 | Core | A2 | `Session.h/.cpp`, `SettingsScreen.h/.cpp` | Authenticate two accounts and switch back without credentials. | Missing |
| P1 | Core | — | `PhotoPost.h/.cpp`, `PostCard.h/.cpp`, `PostManager.h/.cpp` | Publish a square photo and check caption, timestamp and likes in Home and details. | Missing |
| P2 | Core | A2 | `TextPost.h/.cpp`, `PostFactory.h/.cpp` | Publish 200 characters and reject an empty or longer text. | Missing |
| P3 | Core | P1 | `CarouselPost.h/.cpp`, `PostCard.h/.cpp` | Publish five pictures, reject a sixth and navigate using arrows and dots. | Missing |
| P4 | Core | A2 | `PollPost.h/.cpp`, `PostCard.h/.cpp` | Check two to four options, live totals and one vote per account. | Missing |
| P5 | Core | A3 | `Account.h/.cpp`, `PostManager.h/.cpp`, `PostDetailScreen.h/.cpp` | Owner edits, outsider cannot edit/delete and Admin can delete. | Missing |
| P6 | Core | P1 | `TextParser.h/.cpp`, `SearchEngine.h/.cpp`, `PostCard.h/.cpp` | Click a tag and a mention and verify normalized indexing after edits/deletion. | Missing |
| P7 | Core | — | `Time.h/.cpp`, `PostCard.h/.cpp` | Test comparisons and relative/absolute labels at time boundaries. | Missing |
| P8 | Advanced | P1 | `Collection.h/.cpp`, `PostManager.h/.cpp`, `ProfileScreen.h/.cpp` | Save to a named collection, restart and delete the original post. | Missing |
| P9 | Advanced | P1 | `PostManager.h/.cpp`, `ProfileScreen.h/.cpp` | Archive and restore a post and enforce the three-pin limit. | Missing |
| P10 | Advanced | P1 D1 | `PostManager.h/.cpp`, `Clock.h/.cpp` | Verify a scheduled post appears only when due during the same run. | Missing |
| F1 | Core | P1 R2 | `PostManager.h/.cpp`, `HomeScreen.h/.cpp`, `PostCard.h/.cpp` | Compare Home across accounts using follows, privacy and mixed post types. | Missing |
| F2 | Core | P1 | `ExploreScreen.h/.cpp`, `PostCard.h/.cpp` | Verify three columns, tile navigation and exclusion of private accounts. | Missing |
| F3 | Core | — | `ScreenManager.h/.cpp`, `Screen.h/.cpp`, `Application.h/.cpp` | Navigate all tabs, preserve tab state and pop a detail using Back and Esc. | Missing |
| F4 | Core | F1 | `FeedOrder.h/.cpp`, `HomeScreen.h/.cpp` | Order a known set by newest, likes and following. | Missing |
| F5 | Advanced | F1 | `HomeScreen.h/.cpp` | Scroll across successive ten-post batches. | Missing |
| F6 | Advanced | N1 | `NotificationManager.h/.cpp`, `Application.h/.cpp` | Verify badge increments, decrements and clears after notification events. | Missing |
| C1 | Core | P1 P2 | `PostFactory.h/.cpp`, `NewPostScreen.h/.cpp` | Publish each available type and return to refreshed Home. | Missing |
| C2 | Core | — | `ImageStore.h/.cpp`, `NewPostScreen.h/.cpp` | Pick an app image and drag an outside file, then verify managed copies. | Missing |
| C3 | Core | C2 | `OwnedImage.h/.cpp`, `NewPostScreen.h/.cpp` | Preview a moved crop and cancel without altering the source. | Missing |
| C4 | Core | C3 | `ImageFilter.h/.cpp`, `ImageStore.h/.cpp`, `NewPostScreen.h/.cpp` | Compare adjustable grayscale, brightness, contrast and blur alone and stacked. | Missing |
| C5 | Advanced | C1 D1 | `PostManager.h/.cpp`, `NewPostScreen.h/.cpp` | Save a draft, restart, edit it and verify feeds exclude it until publishing. | Missing |
| I1 | Core | P1 | `Likeable.h/.cpp`, `PostManager.h/.cpp`, `PostCard.h/.cpp` | Toggle the heart, double-click a photo and verify idempotence and persistence. | Missing |
| I2 | Core | P1 | `Comment.h/.cpp`, `PostManager.h/.cpp`, `PostDetailScreen.h/.cpp` | Nest, collapse and expand replies and enforce own-comment deletion. | Missing |
| I3 | Core | I1 I2 | `Likeable.h/.cpp`, `Comment.h/.cpp`, `PostManager.h/.cpp` | Like and unlike a reply and confirm count across restart. | Missing |
| I4 | Advanced | M2 | `SharedPostMessage.h/.cpp`, `ChatManager.h/.cpp` | Share a post in a chat and open it respecting visibility. | Missing |
| I5 | Advanced | A3 | `ReportManager.h/.cpp`, `FileManager.h/.cpp` | Submit a reason and verify the readable Admin queue and permission checks. | Missing |
| I6 | Advanced | I5 P5 | `ContextMenu.h/.cpp`, `Account.h/.cpp` | Right-click as owner, outsider and Admin and compare allowed actions. | Missing |
| I7 | Core | P5 | `DeletePostAction.h/.cpp`, `PostManager.h/.cpp`, `Toast.h/.cpp` | Restore within five seconds and verify expiration, relationships and files. | Missing |
| R1 | Core | A2 P1 | `ProfileScreen.h/.cpp`, `Account.h/.cpp`, `PostManager.h/.cpp` | Inspect avatar, bio, follower/following counts and clickable post/photo grid. | Missing |
| R2 | Core | A2 | `UserManager.h/.cpp`, `ProfileScreen.h/.cpp` | Follow and unfollow and check both profile counts and Home. | Missing |
| R3 | Core | R2 | `PeopleScreen.h/.cpp`, `SearchEngine.h/.cpp` | Filter both follower and following lists and open a matching profile. | Missing |
| R4 | Core | R2 | `UserManager.h/.cpp`, `PostManager.h/.cpp`, `ChatManager.h/.cpp`, `NotificationManager.h/.cpp`, `SearchEngine.h/.cpp` | Block hides both sides everywhere and ends follows, mute hides posts, restrict limits comment visibility. | Missing |
| R5 | Advanced | S1 | `Highlight.h/.cpp`, `ProfileScreen.h/.cpp` | Group expired stories and open them after restart. | Missing |
| R6 | Core | A5 | `UserManager.h/.cpp`, `NotificationsScreen.h/.cpp` | Accept one request and decline another, then verify state, counts and notification. | Missing |
| S1 | Advanced | R2 | `Story.h/.cpp`, `HomeScreen.h/.cpp` | Show followed active stories and update the seen ring. | Missing |
| S2 | Advanced | S1 | `StoryScreen.h/.cpp` | Play timed media, auto-dismiss and dismiss early via Esc. | Missing |
| S3 | Advanced | S1 P7 | `Story.h/.cpp`, `Time.h/.cpp` | Advance the clock across 24 hours without restart. | Missing |
| S4 | Advanced | S2 M2 | `StoryReplyMessage.h/.cpp`, `StoryScreen.h/.cpp` | Send a story reply and verify the owner sees the viewer. | Missing |
| Q1 | Core | A1 | `SearchEngine.h/.cpp`, `ExploreScreen.h/.cpp` | Type substrings of usernames and display names and test visibility. | Missing |
| Q2 | Core | P6 | `SearchEngine.h/.cpp`, `TextParser.h/.cpp`, `ExploreScreen.h/.cpp` | Search captions and tags and open a dedicated tag result. | Missing |
| Q3 | Advanced | Q1 | `SearchEngine.h/.cpp`, `ExploreScreen.h/.cpp` | Check bounded history, individual clearing and persistence. | Missing |
| Q4 | Advanced | R2 | `SearchEngine.h/.cpp`, `ExploreScreen.h/.cpp` | Verify second-degree suggestions respect blocks and avoid repeats. | Missing |
| M1 | Core | A2 | `ChatManager.h/.cpp`, `Conversation.h/.cpp`, `ChatsScreen.h/.cpp` | Verify latest-message summaries and per-chat unread counts. | Missing |
| M2 | Core | M1 | `ChatManager.h/.cpp`, `Message.h/.cpp`, `TextMessage.h/.cpp`, `ImageMessage.h/.cpp`, `ChatScreen.h/.cpp` | Exchange text and images across two accounts and restart. | Missing |
| M3 | Core | M2 | `Message.h/.cpp`, `ChatManager.h/.cpp` | Observe Sent, Delivered and Seen transitions and persistence. | Missing |
| M4 | Advanced | M2 | `ChatManager.h/.cpp`, `Message.h/.cpp`, `UndoAction.h/.cpp` | React and unsend as permitted and verify take-back. | Missing |
| M5 | Advanced | M1 R2 | `ChatManager.h/.cpp`, `ChatsScreen.h/.cpp` | Verify unfollowed senders enter requests and approval moves the chat. | Missing |
| M6 | Core | A3 | `Bot.h/.cpp`, `ChatManager.h/.cpp` | Send a prompt to the built-in Bot and verify a delayed reply while navigating. | Missing |
| N1 | Core | I1 I2 R2 | `Notification.h/.cpp`, `NotificationManager.h/.cpp`, `NotificationsScreen.h/.cpp` | Trigger like, comment, reply and follow and open each destination. | Missing |
| N2 | Core | N1 | `NotificationManager.h/.cpp`, `NotificationsScreen.h/.cpp` | Read one, read all and clear, then restart. | Missing |
| N3 | Core | D2 | `EventBus.h/.cpp`, `FileManager.h/.cpp` | Compare appended lines with performed actions. | Missing |
| T1 | Core | — | `Theme.h/.cpp`, `SettingsScreen.h/.cpp` | Toggle theme and look for immediate updates across cached tabs and after restart. | Missing |
| T2 | Core | — | `Application.h/.cpp`, `Widget.h/.cpp`, `ScrollView.h/.cpp` | Resize to 360 × 640 and beyond 480 px, test centering, cursors, hover and tooltips. | Missing |
| T3 | Core | F3 | `Application.h/.cpp`, `ScreenManager.h/.cpp` | Exercise Esc, Ctrl+N, F11 and F1 and compare with their menu actions. | Missing |
| T4 | Core | — | `Toast.h/.cpp`, `Modal.h/.cpp` | Observe timed feedback and cancel and confirm a destructive action. | Missing |
| T5 | Advanced | T1 | `Clock.h/.cpp`, `SettingsScreen.h/.cpp` | Set an interval and verify a reminder while navigating. | Missing |
| D1 | Core | — | `Serializable.h/.cpp`, `FileManager.h/.cpp`, `AccountFactory.h/.cpp`, `PostFactory.h/.cpp` | Round-trip every concrete record type and relationship, including after process restart. | Missing |
| D2 | Core | — | `FileManager.h/.cpp`, `EventBus.h/.cpp` | Read settings, indexes, log and exports in a text editor, then reload a valid setting. | Missing |
| D3 | Core | D1 | `FileManager.h/.cpp`, `Application.h/.cpp`, `Modal.h/.cpp` | Start with missing, truncated, wrong-magic, wrong-version and unknown-tag files. | Missing |
| D4 | Advanced | D1 D2 | `FileManager.h/.cpp`, `SettingsScreen.h/.cpp` | Back up, modify the state, restore and compare both files and assets. | Missing |
| D5 | Core | R1 D2 | `FileManager.h/.cpp`, `UserManager.h/.cpp`, `SettingsScreen.h/.cpp` | Export and inspect the profile summary and counts. | Missing |
| X1 | Core | A1 | `RollNumber.h/.cpp`, `UserManager.h/.cpp` | Accept i26-1234, normalize case and reject invalid or duplicate roll numbers. | Missing |
| X2 | Core | P1 A3 | `NoticePost.h/.cpp`, `PostManager.h/.cpp`, `HomeScreen.h/.cpp`, `CampusScreen.h/.cpp` | Reject Student publishing, then pin a staff notice and check notification. | Missing |
| X3 | Advanced | P1 | `EventPost.h/.cpp`, `CampusScreen.h/.cpp` | Change an RSVP and verify exactly one answer per user. | Missing |
| X4 | Core | P1 | `LostFoundPost.h/.cpp`, `CampusScreen.h/.cpp` | Publish an item and place, then verify only the author can mark Claimed. | Missing |
| X5 | Core | A3 R2 | `Society.h/.cpp`, `Group.h/.cpp`, `SocietyScreen.h/.cpp` | Join and leave a society and verify members, posts and persistence. | Missing |
| X6 | Core | A2 P1 | `Group.h/.cpp`, `GroupScreen.h/.cpp`, `PostManager.h/.cpp` | Create a private feed, exercise owner/moderator/member and deny outsider access. | Missing |
| X7 | Advanced | P1 P7 | `PostManager.h/.cpp`, `Time.h/.cpp` | Verify a capsule appears only at the due instant. | Missing |
| X8 | Core | P1 | `Streak.h/.cpp`, `Badge.h/.cpp`, `ProfileScreen.h/.cpp` | Publish on consecutive days and confirm first-post and streak achievements. | Missing |
| X9 | Advanced | N1 T1 | `NotificationManager.h/.cpp`, `UsageClock.h/.cpp`, `SettingsScreen.h/.cpp` | Verify quiet hours, digests, hidden likes and scroll reminders. | Missing |

Bonus items B1–B10 are outside the requested Core delivery.
