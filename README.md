# DARKZ HRZ STORE — R36S + Web Portal

**A DARKZ × HRZ partnership project.** One browser portal and one native R36S frontend, sharing the same DARK LOGIN identity and Cloudflare backend.

## Open the public portal

https://vulkandevs-io.github.io/DARKZ-HRZ-STORE-R36S/

The portal includes HOME, ROMS (GBA/PS1 catalogue), Store, Search, My Games, Downloads, Ports HRZ, Friends & private Chat, Achievements, Settings and About. It is a browser-first version of the existing DARKZ HRZ STORE web application, not a second promotional landing page.

## DARK LOGIN / Cloudflare

The browser and R36S use the same Worker API:

https://darkz-hrz-store-auth.enzolas140.workers.dev

Worker: darkz-hrz-store-auth  
D1 database: darkz-hrz-store-auth  
Worker D1 binding: DB

The D1 database stores accounts, hashed credentials, sessions, friends, activity events and private messages. The browser keeps the bearer session token in local storage and calls the Worker directly over HTTPS. See [Web portal and backend configuration](docs/WEB-PORTAL.md).

## R36S native edition

The native SDL2 frontend targets ArkOS-compatible R36S devices (RK3326, ARM64, 640×480). The current published device package is Build 008. Its final physical LCD/controller validation is separate from browser validation.

## Repository layout

- index.html, assets/ — public browser portal and UI resources.
- backend/worker.js — Worker source used by DARK LOGIN, ROM catalogue and chat.
- backend/migrations/ — D1 schema migrations.
- src/ — native R36S SDL2 application.
- releases/ — R36S release notes and checksums.
- screenshots/ — existing project screenshots.
- docs/ — architecture, testing, controls and deployment notes.

## Partnership

**DARKZ × HRZ — Two identities. One shared vision.**

The public repository documents the project; third-party game names and artwork remain the property of their respective owners. The catalogue is metadata-driven; users are responsible for ensuring they have rights to any game files they download or use.
