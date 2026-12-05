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
- [x] CI is green on `main` and `develop`.
- [x] Docker Hub image is public and linked in README.
- [x] Documentation is complete.
- [x] Release `v1.0` exists.
- [x] Demo rehearsal completed.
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

CI (four jobs, green on `main` and `develop`):

```text
shellcheck                     pass
build, unit and integration    pass   (19 unit checks, 11 integration tests)
docker image                   pass
end-to-end orchestration       pass   (start.sh twice, CRUD, persistence, reset.sh)
```

Runs: [`47332852234`](https://github.com/hmzrn65/sis-project/actions/runs/47332852234) on `main`,
[`47332325527`](https://github.com/hmzrn65/sis-project/actions/runs/47332325527) on `develop`.

Demo rehearsal (VM):

```text
start.sh, first run        1.3 s   stack already up, nothing recreated
start.sh, second run       1.2 s   still nothing recreated
reset.sh --force           2.1 s   containers, volume and network removed
start.sh after reset       8.7 s   everything recreated, schema ready
./sis get --id 9999                exit 3 (not found)
bad email                          exit 2 (validation)
duplicate id                       exit 5 (conflict)
missing --email flag               exit 2 (usage)
stop.sh + start.sh                 exit 0, the row was still there
delete + get                       exit 0, then exit 3
```

Published image:

```text
$ ./scripts/push.sh
==> Smoke-testing the image
sis 1.0.0
==> Pushing hmzrn/sis-project-app:v1.0
v1.0: digest: sha256:da0dd4ec4fb27b00ac2e2710a78bf7a5afbfcf4a57425e6afba2b965b2d1cbe6 size: 1156
==> Published: https://hub.docker.com/r/hmzrn/sis-project-app
```

- Docker Hub: <https://hub.docker.com/r/hmzrn/sis-project-app> (public, `is_private=false`)
- Release: <https://github.com/hmzrn65/sis-project/releases/tag/v1.0>
- Tag `v1.0` → `82217263`; image digest
  `sha256:da0dd4ec4fb27b00ac2e2710a78bf7a5afbfcf4a57425e6afba2b965b2d1cbe6`.

GitHub process evidence:

| Requirement | Minimum | Actual |
|---|---|---|
| Commits | 20 | 40+ |
| Issues | 8 | 10 |
| Pull requests | 6 | 13 |
| Reviews | 5 | 12 |
| Wiki edits | 10 | 15 |
| Board updates | 15 | 20+ |

## Problems found and fixed

| Problem | Cause | Fix |
|---|---|---|
| `pqxx::connection` forward declaration failed | libpqxx 6.4 defines it as a `using` alias, not a class | include `<pqxx/connection>` instead |
| `postgres:latest` could not start on the volume | PostgreSQL 18 changed the default `PGDATA` | set `PGDATA=/var/lib/postgresql/data/pgdata` explicitly |
| A script stopped after the first `./sis` call | `docker exec -i` consumed the caller's stdin | removed `-i`; the CLI never reads stdin |
| `POSTGRES_IMAGE=... ./scripts/start.sh` was ignored | `.env` was `source`d and overwrote the environment | parse `.env`; only apply variables that are unset |
| Log lines appeared before stdout | stdout was buffered when redirected | `std::cout << std::unitbuf` in `main` |
| CI integration test aborted with `free(): double free` | `ubuntu-latest` moved to 26.04 with libpqxx 7.10.0, which double-frees during static destruction after `main` | pinned every job to `ubuntu-22.04`, the same release as the runtime image |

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

- Slides (English, presented): [`SIS-Presentation-EN.pdf`](../presentation/SIS-Presentation-EN.pdf)
- Slides (Turkish, study copy): [`SIS-Sunum-TR.pdf`](../presentation/SIS-Sunum-TR.pdf)
- Slide notes: [`docs/presentation/SUNUM.md`](../presentation/SUNUM.md)
- Demo script: [`docs/presentation/DEMO.md`](../presentation/DEMO.md)
- Q&A notes: [`docs/presentation/QA.md`](../presentation/QA.md)
