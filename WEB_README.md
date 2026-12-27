# Nexus Web

The first web implementation is available at the repository root in `index.html` and under `web/index.html`.

## Current web modules

- Home dashboard with counters and recent activity.
- Diary with dated entries, mood and search.
- Calendar with month navigation and event creation/deletion.
- Tasks with due dates, priorities and completion state.
- Notes with search.
- Weather with Open-Meteo geocoding, current conditions and a five-day forecast.
- Reminders with browser notifications while the page is open.
- Daily weather notification preferences.
- Finance ledger (income/expense).
- Project list.
- Settings plus JSON backup export/import.

## Run locally

Open `index.html` in a modern browser, or serve the repository root with any static HTTP server. Weather lookup requires internet access.

## Important limitations — not full production parity yet

This is a functional first web port, not a finished replacement for the deployed Telegram bot.

- Data is currently stored in the browser's localStorage. It does not sync between devices and is not a secure multi-device database.
- Browser reminders and daily weather notifications are checked while the page is open. Reliable delivery when the browser is closed needs a server-side scheduler and push notification infrastructure.
- The old C++ runtime data files were ignored by Git; existing user settings and schedule entries have not been imported.
- Some Telegram menu entries were placeholders in the old source. The web app provides new basic task/note/finance/project implementations rather than claiming old implementations existed.
- The existing C++ Telegram bot is retained as a reference and fallback during migration.

## Next production steps

1. Connect authenticated persistent storage (Supabase/Postgres) with row-level security.
2. Port/import old `users.txt` and `schedule.json` data if recovered from backup.
3. Move reminder scheduling to a server-side scheduled function and configure web push.
4. Add automated tests for date/time handling, CRUD and user data isolation.
5. Verify the app on iOS Safari and desktop browsers.
6. Only after parity and backup/restore testing, switch the primary production entry point.
