# Nexus

Nexus is a C++17 Telegram bot with weather, reminders, and schedule modules.

## Requirements

- CMake 3.20+
- C++17 compiler
- `curl` available on PATH at runtime
- Docker and Docker Compose (recommended deployment)

## Configuration

Copy `.env.example` to `.env` and fill in:

- `BOT_TOKEN` — Telegram bot token.
- `PROXY_URL` — optional reverse-proxy base URL.
- `PROXY_SECRET` — shared secret expected by that proxy.

Do not commit `.env` or real bot tokens. The application also supports a legacy token fallback in `data/config.txt`; prefer environment variables for deployments.

## Run with Docker Compose

```sh
cp .env.example .env
# Edit .env and provide the required values.
docker compose up --build -d
```

The `data/` directory is mounted into the container and persists between restarts.

## Build locally

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Ensure `curl` is installed and available on PATH before starting the executable.

## Current limitations

- The HTTP transport launches `curl` directly without a command shell. Request configuration, including the proxy secret and bot-token URL, is passed through a private stdin pipe rather than process arguments. Keep `curl` installed and available on PATH.
- CI currently verifies compilation on Linux and Windows. It does not validate Telegram credentials, proxy behavior, or live API integration.
- Keep secrets out of source control and rotate any token that may have been committed.
