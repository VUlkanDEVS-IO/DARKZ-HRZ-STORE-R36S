# Web portal and Cloudflare backend

The static GitHub Pages portal calls the same Worker used by the R36S native app:

https://darkz-hrz-store-auth.enzolas140.workers.dev

The Worker is darkz-hrz-store-auth and its deployed D1 resource binding is DB, attached to the existing darkz-hrz-store-auth database.

## Browser modules

- DARK LOGIN account creation, login, session validation and logout.
- Cloud profile, DARK POINTS, XP and achievements.
- ROM catalogue, search, metadata and download redirects.
- Friend requests (send, accept, decline, cancel), accepted friends and block/unblock.
- Private 1:1 chat with text-only rendering, message reports and moderation.
- Moderator/admin console for report queue, message deletion, mute, ban and chat settings.

## Shared identity and data

DARK LOGIN is the same account system on browser and R36S. Bearer tokens are sent to the Worker over HTTPS. Users, sessions, friends, block relations, messages, reports, roles and moderation audit records are stored in D1. The browser does not require a local Python/FastAPI server.

## Safety policy

Default chat controls: 300 characters, 2-second per-account send interval, five-minute account-age gate, blocked external links, basic abusive-language filter, privacy reminder, message reporting and role-based moderation. The private message endpoint requires reciprocal accepted friendship and no block in either direction.

The native R36S client uses the same endpoints. It shows incoming/outgoing requests, sends private messages, reports the most recent received message and can block the current contact from the chat screen.

## Database migration

Production D1 migration 0002 was applied to the existing database. It adds role/mute/ban/rate-limit fields to users, soft-delete metadata to messages, and friend_blocks, reports, mod_logs and chat_settings. Existing user accounts and messages were preserved.

See docs/CHAT-SAFETY.md and backend/README.md for endpoints, controls and limitations.
