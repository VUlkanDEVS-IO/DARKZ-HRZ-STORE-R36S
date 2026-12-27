# DARKZ HRZ STORE — R36S + Web Portal

DARKZ × HRZ — Two teams. One vision.

https://vulkandevs-io.github.io/DARKZ-HRZ-STORE-R36S/

The public portal includes HOME, ROMS, Store, Search, My Games, Downloads, Ports HRZ, Friends & private Chat, Achievements, Settings and About.

## Shared DARK LOGIN backend

Browser and R36S share the same Cloudflare Worker and D1 database:

- Worker: darkz-hrz-store-auth
- API: https://darkz-hrz-store-auth.enzolas140.workers.dev
- D1: darkz-hrz-store-auth
- D1 binding: DB

DARK LOGIN accounts, hashed password credentials, sessions, friends, DARK POINTS, XP, achievements, reports, moderation records and private messages are stored in D1.

## Social and chat

Friend requests require acceptance. Both browser and R36S share the same friend graph and message history. Chat protection includes rate limits, link and language filters, a five-minute account-age gate, message length caps, block/report controls, moderation roles and audit logs. Private chats are 1:1 and limited to accepted, unblocked friends.

See docs/CHAT-SAFETY.md and docs/WEB-PORTAL.md.

## R36S native edition

Native SDL2 frontend targets ArkOS-compatible R36S devices (RK3326, ARM64, 640×480). Current native release line starts from Build 008; social/chat changes are being packaged separately. Physical LCD/controller confirmation must be tested on the device.

## Repository layout

- index.html, assets/ — browser portal and UI resources.
- backend/worker.js — deployed Worker source.
- backend/migrations/ — D1 migrations.
- src/ — native SDL2 frontend.
- releases/ — native release notes/checksums.
- docs/ — architecture, testing, controls and social safety.
- screenshots/ — existing project artwork and captures.
