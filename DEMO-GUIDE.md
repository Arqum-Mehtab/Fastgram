# FASTagram demo

Open `FASTagram.sln` and launch the **FASTagram** project in x64. For a fresh demonstration, start the built program with `--data demo-data` and use a new directory. Each scenario uses local sample accounts, fictitious comments and original sample images.

## Main walkthrough

1. From Login choose **Create a student account**. Enter a unique username, a display name, a password of at least eight characters and `i26-4242`. Submit and sign in with the new account.
2. Press **Ctrl+N** or choose **New post**. Publish **Text** with `Does anyone have OOP lab notes? #study @hamza.k`. Home should refresh with the new post.
3. In **New post**, switch to **Photo**. Browse for **Study notes and coffee**, move the crop and adjust Grayscale and Contrast, then publish. Inspect the photo and caption in Home. Repeat using a dropped PNG or JPEG to exercise Windows drag-and-drop.
4. Open **Explore**. Browse the three-column grid. Use **People** and search for `hamza`; open his profile and follow him. Use **Tags** and open `#study`. Verify his text post appears in Home. Use **Most liked** and **Following** to check ordering and membership.
5. Open Hamza's post, click **Like** and add a comment. In **Profile > Settings**, sign in to `hamza.k` with `campus26`. Open **Activity**, inspect the resulting notifications and click a comment notification to return to the post. Use Settings to switch back to your account without typing the password.
6. Open **Messages** with the paper-plane icon and choose **Practice Partner**. Send a message containing `study`. Wait about two seconds while the window remains interactive. The bot should reply. Try **Attach photo** with a sample image.
7. Search for `robotics` and open the society profile. Join, view Members and Committee, and leave. Open the top pin icon, choose **Study groups**, create a private group and add a member by username.
8. Open **Profile > Settings**. Switch the dark theme. Export the profile summary. Log out, close the window, reopen it with the same data folder and sign in again. Verify that your posts, follow relationship, group, chat and theme were saved.

## Additional Core checks

| Features | Check |
| --- | --- |
| A1, A2, X1 | Try a short password, an invalid roll and a duplicate roll or username. Try a wrong password. |
| A3, P5, X2 | Sign in as `prof.sara`, `robotics` or `campus.admin` using `campus26`. Publish a notice from Campus. Sign in as a Student and inspect Home's pinned panel. Confirm Students lack the Notice option. Open a public post with the Admin account and check Delete. |
| A4, R1, D5 | Edit your display name, bio and avatar. Inspect the profile, photo grid and the exported text. |
| A5, R2, R3, R4, R6 | Make your profile private. From a second account request to follow it. Accept one request and decline another in Activity. Compare Home, Explore, profiles and follower/following lists before and after approval. Use **Profile options** to mute, restrict and block. Use Settings to unblock. |
| A6 | In isolated demo data, create a disposable account with a post, comment, follow, chat and group membership. Confirm Delete account under Settings and restart to check dependent entries. |
| A7 | Use **Sign in to another account**, then use **Switch to @username** under Settings. |
| P1, P2, P3, P4 | Try a 200-character caption, create a carousel with up to five images and move through the arrows and dots. Publish a poll with two to four choices, vote and confirm you cannot vote twice. |
| P6, P7, Q1, Q2 | Click a tag and a mention chip, check the destination, and search a caption or username substring. Inspect time labels for new posts. |
| F1, F2, F3, F4 | Switch tabs with a partially written draft and return to it. Open details and press Esc and Back. Change feed order. |
| C1, C2, C3, C4 | Browse the bundled art and drop an outside image. Adjust crop offsets, scale and all four filters. Reset. Verify the original still opens unchanged. |
| I1, I2, I3 | Double-click a photo, then unlike it. Nest replies, collapse and expand them, like a reply and delete one of your own comments. |
| I7 | Delete a post and click **Undo** within five seconds. Repeat and let the window expire. Check the feed, tag, comments and related notifications. |
| M1, M2, M3, M6 | Send text and an image. Observe Sent and Delivered, open as the receiver, then return as sender to view Seen. Compare conversation unread counts and try the Bot. |
| N1, N2, N3 | Generate likes, nested replies and follows from another account. Open a notification, mark all read and clear. Open `activity.log` in a text editor. |
| T1, T2, T3, T4 | Resize to the minimum, maximize, use F11 and F1, test the tab tooltips and scroll areas. Switch theme and cancel a confirmation. |
| D1, D2, D3 | Restart with the same folder and inspect text data and FTG1 files. In a separate throwaway copy, truncate `messages.dat` and restart to see the warning and recovery copy. |
| X4 | On Campus > Lost / found, post an item and place. Compare the Claim control as the author and another user. |
| X5, X6 | Join and leave a society. As a study-group owner, promote a member to moderator. Compare owner, moderator, ordinary member and outsider actions. |
| X8 | Publish once to earn **First post**. The `campus` test uses controlled dates to cover the three-day streak and its badge without changing the Windows clock. |

## Viva discussion

- Trace sign-up from SignupScreen through UserManager, AccountFactory and RollNumber. Explain why an open Session never serializes credentials.
- Trace approval through UserManager and the EventBus to NotificationManager. Compare feed privacy with a private study group's explicit member audience.
- Follow a photo from OwnedImage's deep copy through ImageFilter and ImageStore to PostFactory and the shared PostCard view.
- Open FileManager and contrast the binary record boundary with the storage snapshot boundary. Demonstrate one corrupted test record and explain replay.
- Trace a sent message via ChatManager, Conversation and the bot scheduler. Explain what rebuilds the pending queue on restart.
- Compare what a delete removes immediately with what DeletePostAction keeps in memory for Undo. Show the final image cleanup.
