# Nexus Web

Nexus is a standalone personal web system. Telegram is excluded from the product and roadmap. Historical C++ source remains in the repository only; the web application does not depend on it.

## Modules

- Dashboard
- Diary
- Calendar and events
- Tasks, optionally linked to projects
- Notes
- Weather via Open-Meteo
- Reminders
- Finance ledger
- Projects
- Cross-module search
- Settings and data recovery

## Run locally

Serve the repository root with any static HTTP server and open the local address. The service worker requires HTTP(S); opening the HTML file directly does not provide PWA/offline behavior. Weather lookup requires internet access.

## Install / offline

The repository root contains:
- `manifest.webmanifest`
- `icon.svg`
- `sw.js`

The service worker caches the app shell and updates the cached shell after a successful online navigation. Offline reload can open the cached application, while network-backed features such as weather remain unavailable offline. On iPhone, use Safari's Share menu and choose Add to Home Screen. Installation and offline behavior still need real-device acceptance testing.

## Data storage and recovery

The current active application stores records in browser `localStorage`. Before each successful data save, it attempts to keep one previous version as an automatic recovery point. Settings shows the current storage footprint, last save and recovery-point status.

Use **Download backup** regularly and store the JSON file somewhere outside the browser. The import flow accepts both the current Nexus backup envelope and earlier plain-object JSON exports, validates the structure, and asks before replacing current data. Browser storage is not a cloud backup and clearing site data can remove both current records and automatic recovery.

## Cloud sync foundation

Supabase migrations are provided in `supabase/migrations`:
1. `202612270001_initial_schema.sql` — relational tables with owner-only row-level security.
2. `202612270002_workspace_state.sql` — full JSONB workspace snapshot per authenticated user, 5 MiB limit and optimistic revision checks.

The schema is not yet applied to a live Supabase project and the frontend is not yet connected to Supabase. Authentication, cloud sync, conflict UI and server-side reminders are future implementation work. Never put a Supabase service-role key in client-side code.

## Development and release

- Canonical frontend: root `index.html`.
- Active branch: `web-migration`.
- `main` is intentionally untouched.
- GitHub Actions validates inline JavaScript, service-worker syntax and the web manifest; GitHub Pages publishes the branch preview.
- A successful CI run is not the same as a real-browser or device acceptance test.
