# Nexus Web — delivery status

## Product boundary

Nexus is a standalone browser application and installable PWA. Telegram and cloud synchronization are excluded from the product. No Supabase, remote database, user accounts or server-side data storage are required.

## Current implementation

- Responsive single-page web application.
- Dashboard, personal diary, student/school diary, calendar, tasks, notes, weather, reminders, finance and projects.
- Student diary is organized around dated weeks and a daily-first landing view. Each week has explicit start/end dates; each lesson is attached to a calendar date, lesson number, time, subject, teacher and room.
- Each lesson entry can carry its own homework, due date and status, practical/lab work and due date, and additional notes.
- Separate screens for today's schedule and lesson outcomes, weekly overview, consolidated assignments, and attendance/grade history.
- Existing recurring weekday timetable templates can be materialized into the current dated week, preserving the previous timetable workflow.
- Lesson outcomes track topics, attendance and absence reasons, grades, and comments.
- Project-linked tasks and cross-module search.
- Local-first persistence in the current browser using `localStorage`.
- Versioned JSON export/import with structure validation, including dated study weeks and lesson entries.
- Automatic previous-version snapshot before successful saves, plus manual restore.
- Storage usage and last-save status in Settings.
- PWA manifest, app icon and service worker with an offline app-shell cache.
- GitHub Actions checks for inline JavaScript, service-worker syntax, manifest JSON, storage/recovery/import, and student diary tests.

## Data ownership and limitations

- Records stay in the browser profile and device where they were created.
- There is no account, cloud database, background upload or cross-device synchronization.
- Clearing browser site data, deleting the browser profile or using private browsing can make records unavailable.
- The automatic recovery point is stored in the same browser and is not an independent backup.
- Downloaded JSON backups are the portable copy. Export regularly and keep the file somewhere outside the browser.
- To move Nexus to another device, export the backup on the old device and import it on the new one.
- Offline mode caches the app shell. Weather and other network-backed features still require internet.
- Browser reminders are not guaranteed when the app is closed.
- The PWA has passed repository-level syntax/manifest checks, but real-device installation and offline behavior still require hands-on testing.

## Storage design

The current application uses browser `localStorage` synchronously because the existing Nexus modules read and write a single structured workspace object. This is intentionally local-only. A future IndexedDB migration should happen only if measured data size or binary attachments justify it; it must preserve existing records through a verified migration.

## Branch and release policy

- The web application is merged into `main` (PR #2, squash merge).
- `main` is the canonical application branch; future changes should use pull requests into `main`.
- Existing C++ source files are retained as historical material; the Telegram bot is excluded from the web product.
- Never claim real-device compatibility before it is implemented and tested.

## Current release state

- Student diary and local-first Nexus workspace are merged into `main`.
- CI checks JavaScript syntax, service worker, manifest, storage/recovery/import, and student diary structure.
- Real-device testing on iOS Safari and Windows browsers remains outstanding.

## Next acceptance gates

- [ ] Verify all modules, including dated student weeks and lesson records, continue to save and reload after browser restart.
- [ ] Test JSON export/import on desktop and iOS Safari.
- [ ] Test PWA install and offline reload on iOS Safari and desktop browsers.
- [ ] Verify restore behavior with malformed and valid backups.
- [ ] User acceptance before any production switch.
