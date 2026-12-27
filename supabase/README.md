# Supabase setup for Nexus

The database migrations are applied in numeric filename order. They are a prepared cloud-sync foundation; they do not mean the frontend is already connected.

## Create the project

1. Create a Supabase project in your own Supabase account.
2. Open **SQL Editor**.
3. Run the complete contents of `migrations/202612270001_initial_schema.sql`.
4. Then run `migrations/202612270002_workspace_state.sql`.
5. In **Authentication → Providers**, enable email/password sign-in (or another provider selected for Nexus).
6. In **Project Settings → API**, copy the Project URL and the public anon/publishable key.

Never put a service-role/secret key in browser code or send it in chat. The public key is safe to use with properly configured row-level security.

## Database layout

- Relational module tables: profiles, schedule events, diary entries, tasks, notes, reminders, finance transactions and projects.
- `workspace_state`: the full current Nexus workspace as one JSONB document per authenticated user. This preserves existing local data fields without lossy conversion.
- Owner-only RLS policies restrict each row to its authenticated owner.
- `save_workspace_state(data, expected_revision)` performs revision-checked writes. If another device has already changed the document, the RPC returns a conflict instead of silently overwriting the newer data.
- Workspace document size is limited to 5 MiB.

## Current status

Neither migration has been applied to a live project, and the frontend still uses browser `localStorage`. No login, cloud sync, conflict UI or server-side reminders are active yet.

## What is needed to continue

Create the Supabase project and provide only:
- Project URL
- Public anon/publishable key

Do not provide a service-role key, database password or personal login credentials. Once the public configuration is available, the frontend can be wired to Supabase Auth and the revision-checked workspace RPC.