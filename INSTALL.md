# Installation

This guide starts from a bare Ubuntu machine and ends with a running SIS stack.
It covers both the Docker workflow (what the grader will use) and a native
developer build.

Tested on **Ubuntu 22.04.5 LTS** with Docker **28.3.2** and libpqxx **6.4.5**.

---

## 1. Prerequisites

| Component | Version | Needed for |
|---|---|---|
| Docker Engine | 20.10 or newer | Everything |
| Git | any | Cloning the repository |
| Bash | 4.0 or newer | Orchestration scripts |
| CMake | 3.16 or newer | Native build and tests |
| `build-essential` | — | Native build |
| `libpqxx-dev` | 6.4 or newer | Native build |
| `shellcheck` | 0.7 or newer | Linting the scripts (optional for running) |

## 2. Install Docker

```bash
sudo apt-get update
sudo apt-get install -y ca-certificates curl gnupg

sudo install -m 0755 -d /etc/apt/keyrings
curl -fsSL https://download.docker.com/linux/ubuntu/gpg \
  | sudo gpg --dearmor -o /etc/apt/keyrings/docker.gpg
sudo chmod a+r /etc/apt/keyrings/docker.gpg

echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.gpg] \
https://download.docker.com/linux/ubuntu $(. /etc/os-release && echo "$VERSION_CODENAME") stable" \
  | sudo tee /etc/apt/sources.list.d/docker.list >/dev/null

sudo apt-get update
sudo apt-get install -y docker-ce docker-ce-cli containerd.io docker-buildx-plugin
```

Allow your user to talk to the daemon without `sudo`, then **log out and back
in** (or run `newgrp docker`):

```bash
sudo usermod -aG docker "$USER"
```

Verify:

```bash
docker run --rm hello-world
```

## 3. Install the build dependencies

Only needed for the native build and the tests. The Docker image brings its own
toolchain.

```bash
sudo apt-get install -y build-essential cmake pkg-config libpqxx-dev shellcheck
```

On Ubuntu 22.04 this installs `libpqxx 6.4.5`. Check it:

```bash
cmake --version | head -n1        # 3.22.1 or newer
pkg-config --modversion libpqxx   # 6.4.5
```

## 4. Get the project

```bash
git clone https://github.com/hmzrn65/sis-project.git
cd sis-project
```

## 5. Configure

```bash
cp .env.example .env
```

Open `.env` and set a password of your own:

```dotenv
POSTGRES_USER=sis
POSTGRES_PASSWORD=choose_a_password
POSTGRES_DB=sis
```

`.env` is git-ignored. Everything else has a working default, and every value
can be overridden from the shell:

```bash
POSTGRES_IMAGE=postgres:latest ./scripts/start.sh
```

> The `.env` file is parsed, not sourced: values exported by the shell take
> precedence over the file. Quote values that contain spaces:
> `POSTGRES_PASSWORD='two words'`.

## 6. Start the stack

```bash
./scripts/start.sh
```

The script performs these steps, skipping anything that already exists:

1. creates the private bridge network `sis-net`;
2. creates `sis-db` from `postgres:16-alpine` on the named volume `sis-db-data`;
3. waits until `pg_isready` accepts connections (up to 60 s);
4. builds `hmzrn/sis-project-app:v1.0` if it is missing;
5. starts `sis-app` on the same network with the libpq environment;
6. runs `sis init` inside the container to create the schema.

Expected output on a first run:

```
==> Created network sis-net
==> Creating database container sis-db from postgres:16-alpine
==> Waiting for PostgreSQL to accept connections
==> PostgreSQL is ready
==> Building application image hmzrn/sis-project-app:v1.0 (first run takes a few minutes)
...
==> Verifying the application container
sis 1.0.0
Database schema ready.
==> SIS is ready. Try: ./sis list
```

Run it a second time to confirm idempotency — it must succeed without
recreating anything:

```bash
./scripts/start.sh
```

## 7. Verify

```bash
./scripts/status.sh

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis get --id 1001
./sis delete --id 1001
```

If `./sis` reports `permission denied`:

```bash
chmod +x scripts/*.sh sis
```

## 8. Stop and reset

```bash
./scripts/stop.sh     # containers removed, volume kept
./scripts/start.sh    # data is still there

./scripts/reset.sh    # asks for confirmation, deletes the volume too
./scripts/reset.sh --force   # no prompt (CI)
```

## 9. Native developer build (no Docker)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"
```

Unit tests need no database:

```bash
ctest --test-dir build --output-on-failure
```

Integration tests need a reachable PostgreSQL:

```bash
docker run -d --name sis-test-db \
  -e POSTGRES_USER=sis -e POSTGRES_PASSWORD=sis_password -e POSTGRES_DB=sis_test \
  -p 5432:5432 postgres:16-alpine

SIS_INTEGRATION=1 PGHOST=127.0.0.1 PGUSER=sis PGPASSWORD=sis_password \
PGDATABASE=sis_test ./build/sis_integration_tests
```

Run the binary directly by exporting the same variables:

```bash
export PGHOST=127.0.0.1 PGUSER=sis PGPASSWORD=sis_password PGDATABASE=sis_test
./build/sis --help
```

## 10. Lint

```bash
shellcheck scripts/*.sh sis
```

CI runs the same command, so a clean local run means a green pipeline.

## 11. Troubleshooting

| Symptom | Fix |
|---|---|
| `permission denied while trying to connect to the Docker daemon socket` | `sudo usermod -aG docker "$USER"` and log in again |
| `PostgreSQL did not become ready within 60 seconds` | `docker logs sis-db`; the volume may hold data created with another password |
| `password authentication failed for user "sis"` | `./scripts/reset.sh --force`, then `./scripts/start.sh` |
| `Cannot connect to PostgreSQL` inside the app | `./scripts/status.sh`; confirm both containers are on `sis-net` |
| Build error about `pqxx::connection` | Check `pkg-config --modversion libpqxx`; the project is tested with 6.4.5 (Ubuntu 22.04) and 7.8.1 (Ubuntu 24.04) |
| `cmake: command not found` | `sudo apt-get install -y cmake` |

A clean rebuild of everything:

```bash
./scripts/reset.sh --force
docker rmi hmzrn/sis-project-app:v1.0 2>/dev/null || true
./scripts/start.sh
```
