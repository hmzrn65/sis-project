# Week 2 — Docker containers and Bash orchestration

**Dates:** 3–9 December 2026
**Milestone:** Week 2 check-in

## Goals

- Build the C++ application image with a multi-stage Dockerfile.
- Create the private bridge network and the named database volume.
- Implement `start.sh` with idempotent container creation and `pg_isready` readiness.
- Implement `stop.sh`, `status.sh`, `reset.sh` and `push.sh`.
- Publish the first public image to Docker Hub.
- Keep `shellcheck scripts/*.sh` clean.

## Completed

- [x] `docker build` succeeds.
- [x] `start.sh` runs twice without errors.
- [x] `stop.sh` removes containers and keeps the volume.
- [x] `reset.sh` removes the volume and gives a clean database.
- [x] `status.sh` prints network, volume, containers, health and row count.
- [x] `push.sh` publishes `v1.0` and `latest`.
- [x] Docker Hub link added to README.
- [x] `shellcheck scripts/*.sh sis` exits 0.

## Evidence

Second run of `start.sh` — nothing is recreated:

```text
==> Network sis-net already exists
==> Database container sis-db is already running
==> Waiting for PostgreSQL to accept connections
==> PostgreSQL is ready
==> Application image hmzrn/sis-project-app:v1.0 already exists (set SIS_FORCE_BUILD=1 to rebuild)
==> Application container sis-app is already running
==> Verifying the application container
sis 1.0.0
Database schema ready.
==> SIS is ready. Try: ./sis list
```

`status.sh`:

```text
SIS status
==========
  network  sis-net              present
  volume   sis-db-data          present
  db       sis-db               running (health: healthy)
  app      sis-app              running (hmzrn/sis-project-app:v1.0)
  database sis                  accepting connections
  schema   students             ready, 3 row(s)

All services are healthy.
```

Persistence across `stop.sh`:

```text
$ ./scripts/stop.sh
==> Removed container sis-app
==> Removed container sis-db
==> Volume sis-db-data was kept (use ./scripts/reset.sh to delete it)

$ ./scripts/start.sh
...
$ ./sis get --id 1001
ID:         1001
Name:       Ali
Surname:    Yilmaz
Department: AI
Email:      ali.yilmaz@school.edu
```

Image size: **83.6 MB** (`hmzrn/sis-project-app:v1.0`).

## Problems found and fixed

| Problem | Cause | Fix |
|---|---|---|
| `postgres:latest` failed to start on the volume | PostgreSQL 18 moved the default `PGDATA` | set `PGDATA=/var/lib/postgresql/data/pgdata` explicitly |
| A script stopped after the first `./sis` call | `docker exec -i` consumed the caller's stdin | removed `-i`; the CLI never reads stdin |
| `POSTGRES_IMAGE=... ./scripts/start.sh` was ignored | `.env` was `source`d and overwrote the environment | `.env` is parsed; only unset variables are applied |

## Blockers / risks

- Docker Hub authentication is interactive; `push.sh` requires `docker login`
  before it can publish.

## Next week

- Implement the C++ validation, logging and database layers.
- Complete all CRUD operations with transactions.
- Add unit/integration tests and the GitHub Actions pipeline.
- Finish documentation and the `v1.0` release.
