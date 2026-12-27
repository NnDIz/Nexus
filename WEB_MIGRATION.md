# Nexus Web — delivery status

## Product boundary

Nexus is being developed as a standalone web application and installable PWA. Telegram is not part of the Nexus product, its roadmap, or its target architecture. Existing C++ source files are retained in the repository as historical material only; this project does not depend on a Telegram bot or its runtime.

## Current implementation

- Responsive single-page web application.
- Dashboard, diary, calendar, tasks, notes, weather, reminders, finance and projects.
- Project-linked tasks and cross-module search.
- Local-first persistence using `localStorage`.
- Versioned JSON export/import with structure validation.
- Automatic previous-version snapshot before successful saves, plus manual restore.
- Storage usage and last-save status in Settings.
- PWA manifest, app icon and service worker with an offline app-shell cache.
- GitHub Actions checks for inline JavaScript, service-worker syntax and manifest JSON.
- GitHub Pages deployment from the isolated `web-migration` branch.

## Data safety and current limitations

- Existing app records remain on the device/browser where they were created.
- The automatic recovery point is stored in the same browser's local storage; it is not an external backup and can be lost if browser site data is cleared.
- Downloaded JSON backups are the reliable portable copy. Keep them outside the browser.
- Offline mode caches the app shell. Weather and other network-backed features still require internet.
- Supabase authentication UI is implemented (sign-up, sign-in, sign-out, persisted session and refresh-token renewal). It requires a real Supabase project and applied migrations.
- Manual full-workspace upload/download is implemented with optimistic revision checks. Sync is intentionally user-triggered; local edits are not silently pushed to the cloud.
- Initial cloud/local selection is explicit. Existing cloud data cannot be overwritten by an unacknowledged stale local revision.
- Browser reminders are not guaranteed when the app is closed.
- The PWA has passed repository-level syntax/manifest checks, but real-device installation and offline behavior still require hands-on testing.

## Cloud synchronization foundation

The repository contains:
- `supabase/migrations/202612270001_initial_schema.sql`: relational schema with owner-only RLS.
- `supabase/migrations/202612270002_workspace_state.sql`: one JSONB workspace snapshot per authenticated user, owner-only RLS, 5 MiB limit and optimistic revision checking.

The second migration is designed to preserve the current complete Nexus data object during the first cloud-sync release. Neither migration is considered deployed until applied to a real Supabase project and verified.

### Required before enabling cloud sync

1. Create a Supabase project.
2. Apply migrations in filename order.
3. Configure the project URL and public anon/publishable key in the frontend build. Never expose a service-role key.
4. Enter the project URL and public anon/publishable key in Nexus Settings; register or sign in.
5. Test explicit local-to-cloud upload and cloud-to-local download against the real project.
6. Decide whether to add background/automatic synchronization after conflict and offline behavior are accepted.
7. Test account isolation, stale revisions, offline edits, recovery and multi-device behavior.

## Branch and release policy

- Development continues on `web-migration`.
- Do not modify `main` or switch production until acceptance tests pass.
- Do not delete the historical C++ files as part of web development.
- Never claim cloud sync, server-side notifications or real-device compatibility before they are implemented and tested.

## Next acceptance gates

- [ ] Apply both Supabase migrations to a real project.
- [x] Implement the frontend authentication flow and session refresh.
- [x] Implement explicit full-workspace upload/download with revision conflict protection.
- [ ] Configure and test against a real Supabase project.
- [ ] Test migration from local data without overwriting existing cloud records.
- [ ] Test two separate accounts for RLS isolation.
- [ ] Test PWA install and offline reload on iOS Safari and desktop browsers.
- [ ] Implement server-side reminder delivery if notifications while closed are required.
- [ ] Verify backup restore and export/import on real devices.
- [ ] User acceptance before any production switch.
