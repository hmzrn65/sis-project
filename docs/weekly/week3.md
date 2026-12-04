# Week 3 — C++ application, tests, CI and release

**Dates:** 10–18 December 2026
**Milestone:** v1.0

## Goals

- Implement the complete C++ CLI with libpqxx.
- Add validation, logging, transaction management and meaningful errors.
- Write unit and integration tests (10+ checks).
- Make the GitHub Actions pipeline green.
- Finish README, INSTALL and MANUAL.
- Publish the final Docker Hub image and create the `v1.0` release.
- Rehearse the live demo and prepare the presentation.

## Completed

- [x] `sis add/list/get/update/delete` works.
- [x] Transaction rollback is covered by a test.
- [x] `ctest --output-on-failure` passes.
- [ ] CI is green on `main` and `develop`.
- [ ] Docker Hub image is public and linked in README.
- [x] Documentation is complete.
- [ ] Release `v1.0` exists.
- [ ] Demo rehearsal completed.
- [ ] Blackboard submission uploaded before 18 December.

## Evidence

Unit tests (validation only, no database):

```text
$ ./build/sis_unit_tests
19/19 tests passed.
```

Integration tests against PostgreSQL 16:

```text
$ SIS_INTEGRATION=1 PGHOST=127.0.0.1 PGUSER=sis \
    PGPASSWORD=sis_password PGDATABASE=sis_test ./build/sis_integration_tests
11/11 tests passed.
```

Orchestration:

```text
$ shellcheck scripts/*.sh sis
$ echo $?
0

$ ./scripts/start.sh          # second run
==> Network sis-net already exists
==> Database container sis-db is already running
==> PostgreSQL is ready
==> Application image hmzrn/sis-project-app:v1.0 already exists
==> Application container sis-app is already running
==> SIS is ready. Try: ./sis list
```

Image size: **83.6 MB** (`hmzrn/sis-project-app:v1.0`), runtime runs as uid 999.

## Problems found and fixed

| Problem | Cause | Fix |
|---|---|---|
| `pqxx::connection` forward declaration failed | libpqxx 6.4 defines it as a `using` alias, not a class | include `<pqxx/connection>` instead |
| `postgres:latest` could not start on the volume | PostgreSQL 18 changed the default `PGDATA` | set `PGDATA=/var/lib/postgresql/data/pgdata` explicitly |
| A script stopped after the first `./sis` call | `docker exec -i` consumed the caller's stdin | removed `-i`; the CLI never reads stdin |
| `POSTGRES_IMAGE=... ./scripts/start.sh` was ignored | `.env` was `source`d and overwrote the environment | parse `.env`; only apply variables that are unset |
| Log lines appeared before stdout | stdout was buffered when redirected | `std::cout << std::unitbuf` in `main` |

## Retrospective

- **What went well:** the orchestration and the database layer were testable
  early; the integration suite caught the rollback and duplicate cases that are
  hard to see by hand.
- **What was difficult:** the libpqxx 6.4 vs 7.x API difference and the
  PostgreSQL 18 `PGDATA` change. Both were found by running against real
  environments instead of assuming.
- **What would I improve:** add CI in the first week, and add a small
  `docker exec` smoke test before writing the wrapper.

## Presentation

- Slides: [`docs/presentation/SUNUM.md`](../presentation/SUNUM.md)
- Demo script: [`docs/presentation/DEMO.md`](../presentation/DEMO.md)
- Q&A notes: [`docs/presentation/QA.md`](../presentation/QA.md)
