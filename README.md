# Student Information System (SIS)

A Dockerized C++17 command-line application that manages student records in
PostgreSQL. Two containers, a private network, a named volume and plain Bash
orchestration — no `docker-compose`.

[![CI](https://github.com/hmzrn65/sis-project/actions/workflows/ci.yml/badge.svg)](https://github.com/hmzrn65/sis-project/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/hmzrn65/sis-project?label=release)](https://github.com/hmzrn65/sis-project/releases/tag/v1.0)
[![Docker Hub](https://img.shields.io/badge/docker%20hub-hmzrn%2Fsis--project--app-2496ED?logo=docker&logoColor=white)](https://hub.docker.com/r/hmzrn/sis-project-app)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

| | |
|---|---|
| **Course** | CENG 303 — System Programming, Term Project |
| **Student** | Hamza EREN — 240304304 |
| **Language** | C++17 |
| **Database** | PostgreSQL 16 (official image) |
| **Container image** | [`hmzrn/sis-project-app`](https://hub.docker.com/r/hmzrn/sis-project-app) |

---

## Overview

The application is a small but complete record manager for students. It
supports adding, listing, inspecting, updating and deleting records, with
input validation, transactional writes, structured logging and meaningful exit
codes. The whole stack is started, stopped and reset through Bash scripts, as
required by the assignment.

The application container is **long-lived**. It is started once with
`sleep infinity`; every CLI call is executed inside it with `docker exec`. This
keeps the startup cost out of the CRUD loop and makes `start.sh` trivially
idempotent, while the compiled binary still runs in its own container with its
own filesystem and environment.

```
        host                          private bridge network: sis-net
 ┌──────────────────┐              ┌──────────────────────────────────────┐
 │  ./sis list      │  docker exec │  sis-app (custom C++ image)          │
 │  ./scripts/*.sh  │ ───────────► │  /usr/local/bin/sis                  │
 └──────────────────┘              │  env: PGHOST=sis-db, PGUSER=sis, ... │
                                   └───────────────┬──────────────────────┘
                                                   │ libpqxx / libpq
                                   ┌───────────────▼──────────────────────┐
                                   │  sis-db (postgres:16-alpine)         │
                                   │  volume: sis-db-data                 │
                                   └──────────────────────────────────────┘
```

The database port is **not** published to the host. The only way in is through
the application container over the private network.

## Features

- **Full CRUD** — `add`, `list`, `get`, `update`, `delete`, plus `init` to
  create or verify the schema.
- **Validation before and after the database** — non-empty names, length
  limits, control-character rejection, email syntax and domain checks, all
  duplicated by `CHECK` constraints in PostgreSQL.
- **Transactions** — every write runs inside a `pqxx::work` transaction and is
  rolled back on failure; duplicate ids and emails map to a dedicated conflict
  error.
- **Meaningful exit codes** — `0` success, `2` usage/validation, `3` not
  found, `4` database, `5` conflict, `1` unexpected. Scripts and CI can branch
  on the failure category.
- **Structured logging** — UTC timestamps, level filtering through
  `SIS_LOG_LEVEL`, optional file output through `SIS_LOG_FILE`.
- **Self-healing schema** — `db/schema.sql` is embedded into the binary at
  build time, so the application creates its own schema idempotently.
- **Tested** — unit tests without a database and integration tests against a
  real PostgreSQL instance; both run in CI.
- **ShellCheck-clean orchestration** — every script is checked in CI.

## Quick start

Requirements: Docker Engine 20.10+ (or Docker Desktop), Bash, and `git`.

```bash
git clone https://github.com/hmzrn65/sis-project.git
cd sis-project

cp .env.example .env
# edit .env and choose a real POSTGRES_PASSWORD

./scripts/start.sh
```

`start.sh` creates the network, the database container and the application
image, waits for `pg_isready`, starts the application container and creates the
schema. **It is idempotent — running it twice is safe and is part of the
acceptance test.**

Then use the CLI through the wrapper:

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis get --id 1001
./sis update --id 1001 --dept AI --email ali.yilmaz@school.edu
./sis list --dept AI
./sis delete --id 1001
```

Stop and clean up:

```bash
./scripts/stop.sh     # removes containers, keeps the data volume
./scripts/status.sh   # read-only health report
./scripts/reset.sh    # removes containers, volume and network (destructive)
```

## Container image

The public image is published on Docker Hub:

**<https://hub.docker.com/r/hmzrn/sis-project-app>**

```bash
docker pull hmzrn/sis-project-app:v1.0
```

- **Digest:** `sha256:da0dd4ec4fb27b00ac2e2710a78bf7a5afbfcf4a57425e6afba2b965b2d1cbe6`
- **Compressed size:** 31.8 MB (83.6 MB on disk)
- **Release:** <https://github.com/hmzrn65/sis-project/releases/tag/v1.0>

`./scripts/push.sh` builds the image, smoke-tests it and pushes both `v1.0`
and `latest`.

## CLI reference

```
sis <command> [options]

Commands
  add      Add a student
  list     List students (optionally filter by department)
  get      Show one student
  update   Update student fields
  delete   Delete a student
  init     Create or verify the database schema
  help     Show help for a command
  --version
```

| Command | Options |
|---|---|
| `add` | `--id ID --name NAME --surname SURNAME --dept DEPARTMENT --email EMAIL` (all required) |
| `list` | `--dept DEPARTMENT` (optional) |
| `get` | `--id ID` |
| `update` | `--id ID` plus at least one of `--name --surname --dept --email` |
| `delete` | `--id ID` |

Options accept both `--name value` and `--name=value`.

```console
$ ./sis list
ID      NAME              SURNAME           DEPARTMENT    EMAIL
----------------------------------------------------------------------------------------
1001    Ali               Yilmaz            AI            ali.yilmaz@school.edu

$ ./sis get --id 404; echo "exit=$?"
error: student not found: 404
exit=3
```

## Configuration

All settings live in `.env` (see `.env.example`). Values exported by the shell
take precedence over the file, and the file takes precedence over built-in
defaults.

| Variable | Default | Purpose |
|---|---|---|
| `POSTGRES_USER` | `sis` | Database user created by the official image |
| `POSTGRES_PASSWORD` | — | Database password; required in `.env` |
| `POSTGRES_DB` | `sis` | Database name |
| `POSTGRES_IMAGE` | `postgres:16-alpine` | Official image; override with `postgres:latest` to match the assignment wording |
| `NETWORK_NAME` | `sis-net` | Private bridge network |
| `VOLUME_NAME` | `sis-db-data` | Named volume holding `PGDATA` |
| `DB_CONTAINER_NAME` | `sis-db` | Database container |
| `APP_CONTAINER_NAME` | `sis-app` | Application container |
| `DOCKERHUB_USER` | `hmzrn` | Account used by `push.sh` |
| `IMAGE_NAME` | `sis-project-app` | Repository name on Docker Hub |
| `IMAGE_TAG` | `v1.0` | Version tag |
| `SIS_LOG_LEVEL` | `INFO` | `DEBUG`, `INFO`, `WARN` or `ERROR` |
| `SIS_LOG_FILE` | unset | Optional log file path inside the container |
| `SIS_FORCE_BUILD` | `0` | Set to `1` to rebuild the image on `start.sh` |

The application reads the standard libpq variables (`PGHOST`, `PGPORT`,
`PGUSER`, `PGPASSWORD`, `PGDATABASE`), which `start.sh` injects into the
container. A sensible `PGCONNECT_TIMEOUT` is set as well, so an unreachable
database fails quickly instead of hanging.

## Scripts

| Script | What it does |
|---|---|
| `scripts/lib.sh` | Shared configuration, `.env` loading and Docker helpers |
| `scripts/start.sh` | Creates network, database, image and app container; waits with `pg_isready`; initializes the schema |
| `scripts/stop.sh` | Removes both containers, keeps the named volume |
| `scripts/reset.sh` | Removes containers, volume and network (`--force` skips the prompt) |
| `scripts/status.sh` | Read-only report; exits non-zero if something is unhealthy |
| `scripts/push.sh` | Builds, smoke-tests and pushes the image to Docker Hub |
| `scripts/check-env.sh` | Diagnoses a fresh Ubuntu VM (Docker, compiler, libpqxx, shellcheck) |
| `sis` | Wrapper that runs the CLI inside `sis-app` |

All scripts start with `set -euo pipefail` and pass `shellcheck`.

## Data model

```sql
CREATE TABLE IF NOT EXISTS students (
    id          BIGINT       PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(100) NOT NULL CHECK (length(btrim(name)) > 0),
    surname     VARCHAR(100) NOT NULL CHECK (length(btrim(surname)) > 0),
    department  VARCHAR(100) NOT NULL CHECK (length(btrim(department)) > 0),
    email       VARCHAR(254) NOT NULL UNIQUE CHECK (position('@' IN email) > 1),
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),
    updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now()
);
```

`department` is indexed because `list --dept` filters on it. `db/schema.sql` is
the single source of truth: CMake embeds it into the binary, and
`Database::ensure_schema()` executes it on every command, so the schema is
created on first use and never duplicated.

## Testing

**Unit tests** cover validation rules, require no database and always run:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

**Integration tests** exercise the real SQL against PostgreSQL. They are
skipped unless `SIS_INTEGRATION=1` is set:

```bash
SIS_INTEGRATION=1 \
PGHOST=127.0.0.1 PGUSER=sis PGPASSWORD=sis_password PGDATABASE=sis_test \
./build/sis_integration_tests
```

They verify schema idempotency, add/get, listing and filtering, partial
updates, deletes, duplicate id and email rejection, and rollback after a failed
insert.

CI runs unit tests, integration tests against a PostgreSQL service container,
`shellcheck`, and a Docker image build on every push and pull request.

## Project layout

```
.
├── CMakeLists.txt          # build, tests, schema embedding
├── Dockerfile              # two-stage build (Ubuntu 22.04 + libpqxx 6.4)
├── db/schema.sql           # single source of truth for the schema
├── include/sis/            # public headers
├── src/                    # implementation
├── tests/                  # unit and integration tests
├── scripts/                # Bash orchestration
├── sis                     # CLI wrapper (docker exec)
├── docs/                   # plan, weekly notes, presentation material
└── .github/workflows/ci.yml
```

Source layout: `student.hpp` (record), `errors.hpp` (exception hierarchy and
exit codes), `validation.hpp` (input rules), `logger.hpp` (timestamped
logging), `database.hpp` (libpqxx wrapper), `cli.hpp` (argument parsing),
`app.hpp` (command dispatch).

## Documentation

- [INSTALL.md](INSTALL.md) — from a bare Ubuntu VM to a running stack
- [MANUAL.md](MANUAL.md) — command-by-command user manual
- [docs/PROJE-PLANI.md](docs/PROJE-PLANI.md) — project plan and schedule (Turkish)
- [docs/weekly/](docs/weekly/) — weekly progress notes
- [Presentation, English (PDF)](docs/presentation/SIS-Presentation-EN.pdf) — 16-slide step-by-step deck + guide + 16 speaker-note pages (33 pages), used in class
- [Presentation, Turkish (PDF)](docs/presentation/SIS-Sunum-TR.pdf) — the same step-by-step deck with Turkish explanations and speaker notes (33 pages)
- [Presentation guide (Turkish)](docs/presentation/SUNUM.md), [demo script](docs/presentation/DEMO.md) and [Q&A notes](docs/presentation/QA.md)

## Troubleshooting

| Symptom | Cause and fix |
|---|---|
| `Cannot connect to the Docker daemon` | Start Docker and make sure your user is in the `docker` group: `sudo usermod -aG docker "$USER"`, then log out and back in |
| `PostgreSQL did not become ready` | Check `docker logs sis-db`; a changed `POSTGRES_PASSWORD` on an existing volume is the usual cause — `./scripts/reset.sh` |
| `password authentication failed` | The volume was created with a different password; reset it |
| `port is already allocated` | The database port is not published, so this usually means a leftover container; `./scripts/status.sh` |
| `permission denied: ./scripts/start.sh` | `chmod +x scripts/*.sh sis` |
| `error while loading shared libraries: libpqxx` | Use the Docker image; locally install `libpqxx-dev` |

## License

Released under the [MIT License](LICENSE).

**Author:** Hamza EREN — 240304304 — <hamza.eren@stu.fbu.edu.tr>
