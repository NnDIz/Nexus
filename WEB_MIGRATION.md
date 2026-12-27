# Nexus Web Migration

## Goal

Move the primary Nexus experience from Telegram to a private, responsive web application. Keep the existing C++ bot available until the web replacement is verified. The website may also grow beyond the old bot, but new features must not be mislabeled as old-bot parity.

## Repository audit (2026-12-27)

The C++17 source was inspected directly. The old bot's verified behavior is:

- Weather: city geocoding, current conditions and five-day forecast through Open-Meteo.
- User preferences: city, weather-notification toggle, notification time and last-notification date.
- Daily weather notification: the bot checks once per second in its polling loop and sends when the user's enabled time matches; it records one successful delivery per local date.
- Schedule: month calendar, today's events, lookup by date and multi-step event creation; data is persisted in JSON.
- Week view is a placeholder.
- The Reminders, Tasks, Notes and Help menu states are placeholders.
- Steam, calculator, converter, music, AI and timezone actions are placeholders or explicitly marked as coming soon.
- The schedule repository has a remove method, but the Telegram schedule flow does not expose a user-facing delete command.

The current web prototype adds a diary, task manager, notes, finance ledger, projects and event deletion. Those are new web capabilities, not migrated implementations from the old bot.

## Migration rules

1. Preserve `main` and the old bot while developing on `web-migration`.
2. Never commit bot tokens, proxy secrets, service-role keys or ignored runtime data.
3. Do not claim legacy data is migrated. `data/users.txt`, `data/schedule.json` and `data/config.txt` are ignored runtime files and are absent from the repository snapshot.
4. Port only verified behavior as parity. Label new capabilities as web additions.
5. Use authenticated, per-user storage with row-level security.
6. Do not switch production hosting or disable Telegram until acceptance checks pass.

## Target architecture

- Frontend: responsive web application, then installable PWA.
- Identity and database: Supabase Auth + Postgres + RLS.
- Server-side jobs: scheduled Edge Function or equivalent for reminders and integrations.
- Existing C++ code: behavior reference during migration.
- Static frontend hosting: no personal VPS required for the website itself.

## Delivery phases

### Phase 0 — inventory and safety
- [x] Create isolated `web-migration` branch.
- [x] Confirm repository is private and branch is based on `main`.
- [x] Audit C++ source and distinguish implemented features from menu placeholders.
- [x] Record the old runtime data formats and migration dependency.
- [ ] Recover/export old runtime data if a backup is available.

### Phase 1 — web foundation
- [x] Create initial responsive web prototype.
- [x] Add proposed Supabase schema for profiles, schedule, diary, tasks, notes, reminders, finances and projects.
- [x] Add owner-only RLS policies for all user-owned tables.
- [ ] Apply migration to an actual Supabase project.
- [ ] Add sign-in, session handling and protected application access.
- [ ] Replace localStorage persistence with authenticated database operations.

### Phase 2 — feature parity
- [x] Weather: city selection, current conditions and five-day forecast in web prototype.
- [x] Schedule: month view, today/date view, create and delete in web prototype.
- [ ] Confirm parity details against the C++ date/time and validation rules.
- [ ] Move daily weather notifications from page timers to a server-side scheduler.
- [ ] Add reliable notification delivery and timezone handling.
- [ ] Add backup/restore that covers cloud data.

### Phase 3 — verification and release
- [ ] Import old user settings and schedule JSON if recovered.
- [ ] Test RLS isolation with two separate accounts.
- [ ] Test CRUD, validation, timezones and daylight-saving transitions.
- [ ] Test iOS Safari and desktop browsers.
- [ ] Add automated tests and deployment checks.
- [ ] Review feature parity and obtain user acceptance before switching the primary entry point.

## Current blockers

- No Supabase project URL or anon key has been provided/configured. The schema is committed but not applied.
- Legacy runtime data is not present in Git.
- The frontend still uses browser localStorage.
- Browser notification timers stop when the page is closed.
- The web prototype has not passed automated or real-device testing.

## Acceptance criteria

Nexus is ready to replace the bot only when verified old-bot behavior exists in the website, records persist securely and sync across devices, reminders work while the browser is closed, backup/restore is tested, legacy data is imported where available, and mobile/desktop tests pass.
