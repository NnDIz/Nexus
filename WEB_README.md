# Nexus Web

The active web prototype is the repository-root `index.html` on branch `web-migration`. The older `web/index.html` is a historical copy and may be out of sync; use the root file as the current prototype.

## What is actually in the old Telegram bot

Audited against the C++ source on 2026-12-27:

| Area | Source status | Verified behavior |
|---|---|---|
| Weather | Implemented | City geocoding, current conditions and five-day forecast via Open-Meteo. |
| Weather preferences | Implemented | City, notification toggle, notification time and last-delivery date. |
| Daily weather reminder | Implemented in bot runtime | Checks every second in the bot's polling loop; sends once per local date when enabled and time matches. |
| Schedule | Partially implemented | Month calendar, today's events, date lookup and multi-step event creation; JSON persistence. |
| Week view | Placeholder | Bot explicitly replies that week view will be added later. |
| Reminder manager | Placeholder | The menu exists, but the Reminders state returns an under-development message. It is not a CRUD reminder system. |
| Tasks / Notes | Placeholder | Menu entries exist; actions return an under-development message. |
| Steam / Calculator / Converter | Placeholders | The bot explicitly says these modules are under development. |
| Music | Placeholder | Menu marks it as coming soon. |
| AI mode | Placeholder | Menu marks it as coming soon. |
| Help / timezone | Placeholder | Help is under development; timezone action is a placeholder. |

Important: the old C++ schedule module does not expose an event-delete action in its Telegram flow, even though its repository has an internal remove method. Do not describe that as a user-facing bot feature.

## Current web prototype

The root `index.html` currently contains:

- Home dashboard and dated diary.
- Calendar with month navigation and event creation/deletion.
- Tasks, notes, finance ledger and project list (new web functionality, not old-bot parity).
- Weather lookup and five-day forecast via Open-Meteo.
- Browser reminders and daily weather notification preferences.
- Settings and JSON backup export/import.

## Run locally

Open `index.html` in a modern browser, or serve the repository root with a static HTTP server. Weather lookup requires internet access.

## Current limitations

This is a local-first prototype, not a finished production replacement.

- All app records currently live in browser `localStorage`; there is no authentication or cross-device sync.
- The prototype's reminder checks run only while its page is open. It cannot deliver reliably while the browser is closed.
- The new `supabase/migrations/202612270001_initial_schema.sql` defines a proposed authenticated Postgres schema with owner-only RLS. It has not been applied to a Supabase project and is not connected to the frontend.
- No Supabase project URL or anon key has been configured. Never place a service-role key in browser code.
- Runtime bot files `data/users.txt`, `data/schedule.json` and `data/config.txt` are ignored by Git and were not migrated. A backup from the previous host is required to recover those records.
- The browser app has not yet passed automated or real-device testing. In particular, iOS Safari, timezone boundaries, persistence and data import/export still need verification.
- No production deployment has been switched over. The C++ bot and `main` branch remain untouched.

## Next steps

1. Connect Supabase Auth and the schema in the migration file.
2. Replace localStorage reads/writes with authenticated database operations, preserving export/import.
3. Add a server-side scheduler and push delivery for reminders; browser timers are not a substitute.
4. Build a safe one-time importer for legacy user settings and schedule JSON if the old runtime files can be recovered.
5. Add automated tests and verify iOS Safari plus desktop browsers.
6. Only then assess parity and consider a production switch.
