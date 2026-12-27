-- Nexus production data model (Supabase / PostgreSQL)
-- Apply in the Supabase SQL Editor. No secrets belong in this file.
-- Every user-owned row is protected by RLS and tied to auth.uid().

create extension if not exists pgcrypto;

create or replace function public.set_updated_at()
returns trigger
language plpgsql
as $$
begin
  new.updated_at = now();
  return new;
end;
$$;

create table if not exists public.profiles (
  id uuid primary key references auth.users(id) on delete cascade,
  display_name text not null default '',
  city text not null default 'Moscow',
  weather_notifications_enabled boolean not null default false,
  weather_notification_time time not null default '09:00',
  timezone text not null default 'Europe/Moscow',
  last_weather_notification_date date,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);

create table if not exists public.schedule_events (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  event_date date not null,
  event_time time not null,
  title varchar(100) not null check (length(btrim(title)) > 0),
  description text not null default '',
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists schedule_events_user_date_idx
  on public.schedule_events(user_id, event_date, event_time);

create table if not exists public.diary_entries (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  entry_date date not null default current_date,
  title text not null default '',
  content text not null default '',
  mood text not null default '',
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists diary_entries_user_date_idx
  on public.diary_entries(user_id, entry_date desc);

create table if not exists public.tasks (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  title text not null check (length(btrim(title)) > 0),
  description text not null default '',
  due_at timestamptz,
  priority text not null default 'normal'
    check (priority in ('low', 'normal', 'high')),
  completed_at timestamptz,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists tasks_user_due_idx
  on public.tasks(user_id, due_at);

create table if not exists public.notes (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  title text not null default '',
  content text not null default '',
  is_favorite boolean not null default false,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists notes_user_created_idx
  on public.notes(user_id, created_at desc);

create table if not exists public.reminders (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  title text not null check (length(btrim(title)) > 0),
  details text not null default '',
  remind_at timestamptz not null,
  recurrence text not null default 'none'
    check (recurrence in ('none', 'daily', 'weekly', 'monthly')),
  completed_at timestamptz,
  delivered_at timestamptz,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists reminders_due_idx
  on public.reminders(remind_at) where completed_at is null;

create table if not exists public.finance_transactions (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  transaction_type text not null check (transaction_type in ('income', 'expense')),
  amount numeric(12,2) not null check (amount > 0),
  category text not null default 'Other',
  description text not null default '',
  occurred_on date not null default current_date,
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists finance_transactions_user_date_idx
  on public.finance_transactions(user_id, occurred_on desc);

create table if not exists public.projects (
  id uuid primary key default gen_random_uuid(),
  user_id uuid not null references auth.users(id) on delete cascade,
  title text not null check (length(btrim(title)) > 0),
  description text not null default '',
  status text not null default 'active'
    check (status in ('active', 'paused', 'completed')),
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now()
);
create index if not exists projects_user_status_idx
  on public.projects(user_id, status);

-- Create a profile automatically for each new authenticated account.
create or replace function public.handle_new_user()
returns trigger
language plpgsql
security definer
set search_path = ''
as $$
begin
  insert into public.profiles (id, display_name)
  values (new.id, coalesce(new.raw_user_meta_data ->> 'name', ''))
  on conflict (id) do nothing;
  return new;
end;
$$;

drop trigger if exists on_auth_user_created on auth.users;
create trigger on_auth_user_created
  after insert on auth.users
  for each row execute procedure public.handle_new_user();

-- Keep updated_at consistent.
do $$
declare
  table_name text;
begin
  foreach table_name in array array[
    'profiles', 'schedule_events', 'diary_entries', 'tasks',
    'notes', 'reminders', 'finance_transactions', 'projects'
  ]
  loop
    execute format('drop trigger if exists set_updated_at on public.%I', table_name);
    execute format(
      'create trigger set_updated_at before update on public.%I
       for each row execute procedure public.set_updated_at()', table_name
    );
  end loop;
end;
$$;

-- Enable row-level security on every user-owned table.
alter table public.profiles enable row level security;
alter table public.schedule_events enable row level security;
alter table public.diary_entries enable row level security;
alter table public.tasks enable row level security;
alter table public.notes enable row level security;
alter table public.reminders enable row level security;
alter table public.finance_transactions enable row level security;
alter table public.projects enable row level security;

-- Idempotently recreate owner-only policies.
do $$
declare
  table_name text;
begin
  foreach table_name in array array[
    'schedule_events', 'diary_entries', 'tasks', 'notes',
    'reminders', 'finance_transactions', 'projects'
  ]
  loop
    execute format('drop policy if exists owner_all on public.%I', table_name);
    execute format(
      'create policy owner_all on public.%I
       for all to authenticated
       using (user_id = (select auth.uid()))
       with check (user_id = (select auth.uid()))',
      table_name
    );
  end loop;
end;
$$;

drop policy if exists profile_owner_all on public.profiles;
create policy profile_owner_all on public.profiles
  for all to authenticated
  using (id = (select auth.uid()))
  with check (id = (select auth.uid()));

-- Do not grant anon access. Supabase's normal authenticated grants are used;
-- RLS is the ownership boundary. Never put a service-role key in the browser.
