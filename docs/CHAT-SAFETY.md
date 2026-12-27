# DARKZ HRZ STORE — Chat safety and social system

## Product rules

- Friend requests start as pending; the receiver explicitly accepts or declines.
- A private conversation is available only after acceptance in both directions.
- Either side can block the other; blocks stop both sending and loading messages.
- The native app and browser use the same account token, friend graph and D1 message history.
- There is no public/global room in this release. This keeps conversations private and limits unnecessary database reads.

## Protection defaults

| Control | Default |
|---|---:|
| Message size | 300 characters |
| Send interval | 2 seconds per account |
| New account chat gate | 5 minutes |
| External links | Blocked |
| Browser message polling | 5 seconds |
| R36S message polling | 5 seconds |
| Chat history query | Up to 50 messages |

The server normalizes text, removes control characters, applies a basic abuse filter, checks links and uses prepared D1 statements. The browser inserts message content as text nodes; it never treats messages as HTML.

## Member tools

- Send, accept, decline or cancel friend requests.
- Block and unblock accounts.
- Report a received message using a reason category.
- View private chat history only with accepted, unblocked friends.
- A persistent privacy reminder warns against sharing contact details or personal data.

## Moderator and administrator tools

- Roles are read from D1 users.role; the client cannot choose a role.
- mod and admin can review reports, soft-delete messages, mute/unmute users and inspect audit logs.
- Only admin can pause chat, adjust global slow mode/link/message-size settings, or ban/unban accounts.
- Supported mute periods are 10 minutes, 1 hour and 1 day.
- Bans revoke active sessions.
- Soft-deleted messages are hidden from normal chat history but remain in the database for audit review.

## Database tables

- Existing users, sessions, friends, messages, and events remain in use.
- friend_blocks stores block relationships.
- reports stores the message ID, reporter, sender, reason, status and timestamp.
- mod_logs stores the moderator, action, target and details.
- chat_settings stores global pause, slow mode and policy values.
- users gains role, muted_until, is_banned and last_msg_at.
- messages gains soft-delete metadata.

Migration 0002_chat_safety_friend_requests.sql was applied once to production D1; its ALTER TABLE statements must not be rerun on the already migrated database.

## Known boundary

This is a private 1:1 chat, not an end-to-end encrypted messaging service. HTTPS protects data in transit; the server and authorized moderators can access reported/history content. The privacy notice discourages sharing sensitive personal data.
