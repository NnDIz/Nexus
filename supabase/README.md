# Supabase setup for Nexus

The migration in `migrations/202612270001_initial_schema.sql` creates the first database schema. It does **not** connect the frontend or deploy a scheduler.

## Create the project

1. Create a Supabase project in the user's own Supabase account.
2. Open **SQL Editor** in that project.
3. Paste the complete contents of `migrations/202612270001_initial_schema.sql` and run it.
4. In **Authentication → Providers**, enable the sign-in provider to use for Nexus (email/password is the simplest starting point).
5. In **Project Settings → API**, copy the Project URL and the public anon/publishable key.

Do not share or put the service-role/secret key in the browser. The frontend must use only the public key; row-level security is the database boundary.

## What the schema creates

- `profiles`: display name, city, weather notification preferences and timezone.
- `schedule_events`: date/time events.
- `diary_entries`, `tasks`, `notes`, `reminders`, `finance_transactions`, `projects`: the web application's personal modules.
- Owner-only RLS policies: authenticated users can access only rows whose `user_id` (or profile `id`) matches their authenticated account.
- A profile is automatically created when a new Auth user is registered.

## Current status

The schema is a committed starting point. It has not been run against a live Supabase project, and the static HTML frontend still uses `localStorage`. Do not assume cloud sync, account login or background notifications work until the integration and tests are completed.

To continue the live integration, the required non-secret browser configuration is:
- Supabase Project URL
- Supabase public anon/publishable key

Never send a service-role key. If the project is already created, the user can provide only the Project URL and public anon/publishable key.
