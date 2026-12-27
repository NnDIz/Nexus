# Nexus Web Migration

## Goal

Move the primary Nexus experience from Telegram to a private, responsive web application while preserving the existing C++ project and its working domain logic. Telegram may remain an optional notification channel during the transition; it is not the primary UI.

## Repository audit (2026-12-27)

The current default branch is a C++17 Telegram bot. Confirmed source areas:

- Weather: geocoding and current conditions / five-day forecast through Open-Meteo.
- Schedule: calendar generation and per-user events with JSON file persistence.
- User settings: city, notification toggle, notification time, last notification date, stored in a local text file.
- Reminders: scheduled daily weather notification based on user settings.
- Telegram navigation and command handling.

The menu contains entries for Tasks, Notes, Steam, calculator, converter, music, and AI, but menu entries alone do not prove that these features are implemented. They must be audited individually before being represented as working web features.

## Migration rules

1. Preserve the existing `main` branch and Telegram bot while the web replacement is built on `web-migration`.
2. Do not copy secrets, bot tokens, proxy secrets, or ignored runtime data into Git.
3. Do not claim user data has been migrated: `data/users.txt`, `data/schedule.json`, and `data/config.txt` are ignored runtime files and are not present in the repository snapshot.
4. Replace Telegram-specific UI flows with web pages and API operations; retain business rules where practical.
5. Use authenticated, per-user storage. Never expose service-role keys in browser code.
6. Keep Telegram notifications optional until web notifications and scheduled jobs are verified.

## Target architecture

- Frontend: responsive web application, installable as a PWA after core flows are stable.
- Authentication and database: Supabase Auth + Postgres with row-level security.
- Server-side operations: Supabase Edge Functions or a small backend for scheduled reminders and integrations.
- Existing C++ code: reference implementation during migration; extract/rewrite tested business rules rather than trying to run a Telegram UI inside the website.
- Hosting: static frontend hosting initially; no VPS required for the frontend.

## Delivery phases

### Phase 0 — inventory and safety
- [x] Create isolated `web-migration` branch.
- [x] Confirm repository is private and branch is based on `main`.
- [x] Record confirmed implemented modules and known menu placeholders.
- [ ] Inspect all remaining source/header files and build dependencies.
- [ ] Determine whether the user has local runtime data to export from the previous host.

### Phase 1 — web foundation
- [ ] Add responsive app shell, navigation, login and protected routes.
- [ ] Add Supabase schema and row-level security policies.
- [ ] Add environment variable template without real secrets.
- [ ] Add deployment configuration and health checks.

### Phase 2 — feature parity
- [ ] Weather: city settings, current weather, forecast.
- [ ] Schedule: month calendar, today/week views, create/delete events.
- [ ] Reminders: settings and scheduled reminder delivery.
- [ ] Help/about and user settings.
- [ ] Audit Tasks, Notes and Other menu entries; implement only after confirming expected behavior.

### Phase 3 — data migration and verification
- [ ] Provide an import tool for user settings and schedule JSON if source files can be recovered.
- [ ] Verify per-user isolation, backup/restore and timezone behavior.
- [ ] Test mobile Safari and desktop browsers.
- [ ] Keep Telegram bot available until web parity is accepted.

## Acceptance criteria

The migration is complete only when each confirmed working feature is available in the website, data is stored persistently and securely, mobile and desktop flows are tested, scheduled reminders work without a permanently running personal machine, and there is a tested backup/export path.
