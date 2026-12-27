# Browser portal and Cloudflare backend

## Shared service

The public browser portal and the R36S native application are configured to use the same API origin:

https://darkz-hrz-store-auth.enzolas140.workers.dev

The deployed Worker is darkz-hrz-store-auth. Its deployed resource binding is DB, connected to the D1 database named darkz-hrz-store-auth. The D1 database contains users, sessions, friends, events, and messages tables (plus Cloudflare's internal _cf_KV table and SQLite metadata).

## Browser features

- DARK LOGIN registration, login, session validation and logout.
- Cloud-saved profile, DARK POINTS, XP and level.
- Friends list and friend addition.
- Private chat between accepted friends using GET and POST /api/chat/messages.
- Eight achievement milestones calculated from persistent events in D1 and shown in the Achievements page.
- ROM catalogue metadata from GET /api/roms/catalog; download URLs are resolved through the same Worker origin.

The browser sends the same bearer token format used by the R36S. No Google or Microsoft OAuth is required.

## Important implementation detail

GitHub Pages is static hosting. Authentication, profiles, friends, chat, progression events and ROM catalogue API calls go directly to the Cloudflare Worker; the browser does not expect a local FastAPI/SQLite server. Device pairing and direct installation onto a connected R36S remain device/local-network workflows and are not represented as available from a remote browser session.

## Verification performed

- Cloudflare Worker architecture inspection confirmed the DB D1 resource binding and enabled workers.dev endpoint.
- GET /api/health returned ok: true and database: connected.
- D1 inspection confirmed the messages table and its conversation indexes, alongside accounts, sessions, friends and events.
- Unauthenticated chat access is rejected (HTTP 401), as expected; a signed-in browser session is required.
