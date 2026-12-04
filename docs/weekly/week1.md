# Week 1 — Project start and planning

**Dates:** 1–2 December 2026
**Milestone:** Week 1 check-in

## Goals

- Verify the Ubuntu VirtualBox environment (Docker, CMake, g++, libpqxx, shellcheck).
- Create the public GitHub repository with `main` and `develop` branches.
- Add the initial repository skeleton and documentation.
- Create the GitHub Project board, milestones and first issues.
- Prepare the Bash/Dockerfile skeletons.

## Completed

- [x] VM readiness check passed.
- [x] Repository created with `main` and `develop`.
- [x] README, LICENSE, `.gitignore`, `.gitattributes`, `.env.example` added.
- [x] Project board and milestones created.
- [x] First issues opened and linked to the board.
- [x] First two pull requests opened and merged.

## Environment

```text
OS:            Ubuntu 22.04.5 LTS
Docker:        28.3.2
Compiler:      g++ 11.4.0 (C++17)
CMake:         3.22.1
libpqxx:       6.4.5 (Ubuntu package)
ShellCheck:    0.8.0
```

The VM is `CENG303-Ubuntu` on VirtualBox 7.2, reachable over SSH on
`127.0.0.1:2222`.

## Decisions

- **No `docker-compose`.** The assignment forbids it, so orchestration is
  plain Bash under `scripts/`.
- **Long-lived application container.** `sis-app` runs `sleep infinity`; the
  `./sis` wrapper executes the CLI with `docker exec`. This keeps `start.sh`
  idempotent and removes container startup cost from every command.
- **Database port stays private.** Only `sis-net` members can reach
  `sis-db:5432`.
- **Named volume** `sis-db-data` instead of a bind mount, so data survives
  `stop.sh` and is independent of the host filesystem.
- **Schema embedded in the binary.** `db/schema.sql` is compiled in, and
  `ensure_schema()` runs it idempotently on every command.

## GitHub activity

- Commits: see `git log --oneline`
- Issues: 8 project issues covering build, database, CLI, tests, Docker,
  scripts, docs and CI
- Pull requests: 7 feature PRs plus the `develop → main` release PR
- Reviews: self-review comment on every PR using the PR template checklist
- Wiki: weekly notes (`Week-1` … `Week-3`) plus architecture and troubleshooting
  pages
- Board: TODO / In Progress / Done, updated as each issue moved

## Blockers / risks

- The host runs Hyper-V/VBS, so VirtualBox falls back to NEM. A cold boot
  occasionally hangs in initramfs; a hard reset fixes it. Work is not affected.
- GitHub SSH port 22 is blocked on the network; HTTPS works.

## Next week

- Build the multi-stage C++ Docker image.
- Implement idempotent `start.sh` with network, volume and `pg_isready`.
- Add `stop.sh`, `status.sh` and `reset.sh`.
- Push the first application image to Docker Hub.
