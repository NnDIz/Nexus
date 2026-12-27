-- Workspace snapshot storage for the current Nexus local-first data model.
-- Apply after 202612270001_initial_schema.sql.
-- One JSONB document per authenticated user keeps all existing modules in sync
-- without lossy field mapping. Optimistic revision checks prevent silent overwrites.

create table if not exists public.workspace_state (
  user_id uuid primary key references auth.users(id) on delete cascade,
  data jsonb not null default '{}'::jsonb
    check (jsonb_typeof(data) = 'object' and pg_column_size(data) <= 5242880),
  revision bigint not null default 0 check (revision >= 0),
  updated_at timestamptz not null default now()
);

alter table public.workspace_state enable row level security;

-- PostgREST table access is still constrained by the owner-only RLS policies below.
grant select, insert, update on public.workspace_state to authenticated;

drop policy if exists workspace_owner_select on public.workspace_state;
create policy workspace_owner_select on public.workspace_state
  for select to authenticated
  using (user_id = (select auth.uid()));

drop policy if exists workspace_owner_insert on public.workspace_state;
create policy workspace_owner_insert on public.workspace_state
  for insert to authenticated
  with check (user_id = (select auth.uid()));

drop policy if exists workspace_owner_update on public.workspace_state;
create policy workspace_owner_update on public.workspace_state
  for update to authenticated
  using (user_id = (select auth.uid()))
  with check (user_id = (select auth.uid()));

create or replace function public.save_workspace_state(
  p_data jsonb,
  p_expected_revision bigint
)
returns bigint
language plpgsql
security invoker
set search_path = ''
as $$
declare
  v_user_id uuid := auth.uid();
  v_revision bigint;
begin
  if v_user_id is null then
    raise exception 'authentication_required';
  end if;
  if p_data is null or jsonb_typeof(p_data) <> 'object' then
    raise exception 'workspace_data_must_be_object';
  end if;
  if pg_column_size(p_data) > 5242880 then
    raise exception 'workspace_data_too_large';
  end if;
  if p_expected_revision is null or p_expected_revision < 0 then
    raise exception 'invalid_expected_revision';
  end if;

  if p_expected_revision = 0 then
    insert into public.workspace_state (user_id, data, revision, updated_at)
    values (v_user_id, p_data, 1, now())
    on conflict (user_id) do nothing
    returning revision into v_revision;
  else
    update public.workspace_state
       set data = p_data,
           revision = revision + 1,
           updated_at = now()
     where user_id = v_user_id
       and revision = p_expected_revision
    returning revision into v_revision;
  end if;

  if v_revision is null then
    raise exception 'workspace_revision_conflict';
  end if;
  return v_revision;
end;
$$;

revoke all on function public.save_workspace_state(jsonb, bigint) from public;
grant execute on function public.save_workspace_state(jsonb, bigint) to authenticated;
