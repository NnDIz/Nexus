# Nexus Web

Nexus is a standalone personal workspace that runs in your browser.

## Features

- Dashboard, personal diary, dedicated student/school diary, calendar, tasks, notes, weather and reminders.
- Student diary: weekly timetable, lesson logs, topics, attendance and absence reasons, grades, homework/deadlines, submitted work and open-work tracking.
- Finance and project tracking.
- Search across workspace modules.
- Local browser storage: no account or cloud service required.
- JSON backup export/import and previous-version recovery.
- Installable PWA shell with basic offline app loading.

## Data storage

Nexus stores its workspace in the current browser profile using `localStorage`. Data does not automatically move between browsers or devices. Export a JSON backup in Settings to move your workspace to another device.

Clearing site data or the browser profile can remove local records. Keep backups outside the browser.

## Development

The active application and release branch is `main`. Feature work may use short-lived branches and pull requests. The Telegram bot and cloud synchronization are not part of this web product.
