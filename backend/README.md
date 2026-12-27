# DARKZ HRZ STORE — Cloudflare Worker

Worker: darkz-hrz-store-auth

The browser and R36S native frontend share this Worker and the same D1 binding DB (database darkz-hrz-store-auth). The Worker hosts DARK LOGIN, persistent profiles, DARK POINTS, friends, private chat, ROM metadata catalogue and moderation.

## Friends

- GET /api/friends — accepted friends plus incoming and outgoing requests.
- POST /api/friends/request — send a pending friend request (the old /api/friends/add route is retained as an alias).
- POST /api/friends/respond — accept or decline an incoming request.
- POST /api/friends/cancel — cancel an outgoing request.
- POST /api/friends/remove — remove a friendship.
- GET /api/users/blocked, POST /api/users/block, POST /api/users/unblock — block management.

A friendship becomes active only after the recipient accepts. Private chats require reciprocal accepted records and no block in either direction.

## Private chat safeguards

- GET /api/chat/messages?with=username&after=id — paginated history/new messages; at most 50 messages.
- POST /api/chat/messages — private message to an accepted friend.
- Plain text only; client displays text through textContent.
- 300-character default cap.
- Two-second per-user send interval, enforced atomically through the D1 users.last_msg_at update.
- Five-minute account-age gate before a new account may send.
- External links blocked by default.
- Basic abusive-language filter.
- Account mute/ban and global chat pause are checked on the server.
- POST /api/chat/report — report a received message for moderator review.
- Blocking prevents new messages in either direction.

The browser polls every five seconds; the R36S native client polls every five seconds while a private conversation is open. The chat is private 1:1, not a public room.

## Moderation

- Roles: user, mod, admin (stored in D1 users.role).
- GET /api/moderation/queue and GET /api/moderation/logs — moderator/admin views.
- POST /api/moderation/message/delete — soft-delete a reported message and preserve the audit trail.
- POST /api/moderation/user/mute / unmute — 10 minutes, 1 hour or 1 day.
- Admin-only POST /api/moderation/user/ban / unban.
- Admin-only GET/POST /api/moderation/settings — pause, slow mode (2/5/10/30/60 seconds), links and message-size policy.
- All moderation actions are recorded in mod_logs.

The existing first account DARKADM was assigned the admin role. Newly registered accounts default to user; never promote accounts based on client-supplied data.

## D1 migration 0002

migrations/0002_chat_safety_friend_requests.sql was applied to the existing production database. It adds role and moderation fields, soft-delete metadata, friend_blocks, reports, mod_logs, chat_settings and indexes. It does not drop or replace existing users or chat messages.

## ROM catalogue and R36S

- GET /api/roms/catalog — public GBA/PS1 metadata catalogue.
- GET /api/roms/r36s-download/{gba|ps1}/{file_id} — redirects to the selected public metadata source.
- Native R36S app continues to use https://darkz-hrz-store-auth.enzolas140.workers.dev.
