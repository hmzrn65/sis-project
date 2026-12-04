#!/usr/bin/env bash
#
# Start the SIS stack.
#
# Safe to run repeatedly: every step inspects the current state first and only
# creates what is missing. Running it twice must not fail or duplicate anything.
#
#   1. private bridge network
#   2. PostgreSQL container on a named volume
#   3. wait until pg_isready accepts connections
#   4. application image (built once) and long-lived application container
#   5. idempotent schema creation through the application itself
#
# Usage: ./scripts/start.sh

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib.sh
# shellcheck disable=SC1091  # lib.sh is linted separately in the same run
source "${SCRIPT_DIR}/lib.sh"

require_docker

if [[ "${POSTGRES_PASSWORD}" == "change_me_strong_password" ]]; then
  warn "POSTGRES_PASSWORD is still the example value from .env.example"
  warn "copy .env.example to .env and pick your own password"
fi

# --- 1. network -----------------------------------------------------------
if docker network inspect "${NETWORK_NAME}" >/dev/null 2>&1; then
  log "Network ${NETWORK_NAME} already exists"
else
  docker network create "${NETWORK_NAME}" >/dev/null
  log "Created network ${NETWORK_NAME}"
fi

# --- 2. database container ------------------------------------------------
if container_exists "${DB_CONTAINER_NAME}"; then
  if container_running "${DB_CONTAINER_NAME}"; then
    log "Database container ${DB_CONTAINER_NAME} is already running"
  else
    docker start "${DB_CONTAINER_NAME}" >/dev/null
    log "Started existing database container ${DB_CONTAINER_NAME}"
  fi
else
  log "Creating database container ${DB_CONTAINER_NAME} from ${POSTGRES_IMAGE}"
  docker run -d \
    --name "${DB_CONTAINER_NAME}" \
    --network "${NETWORK_NAME}" \
    --volume "${VOLUME_NAME}:/var/lib/postgresql/data" \
    --env "POSTGRES_USER=${POSTGRES_USER}" \
    --env "POSTGRES_PASSWORD=${POSTGRES_PASSWORD}" \
    --env "POSTGRES_DB=${POSTGRES_DB}" \
    --env "PGDATA=/var/lib/postgresql/data/pgdata" \
    --health-cmd "pg_isready -U ${POSTGRES_USER} -d ${POSTGRES_DB}" \
    --health-interval 2s \
    --health-timeout 3s \
    --health-retries 30 \
    "${POSTGRES_IMAGE}" >/dev/null
fi

# --- 3. wait for PostgreSQL ----------------------------------------------
log "Waiting for PostgreSQL to accept connections"
ready=0
for _ in $(seq 1 60); do
  if docker exec "${DB_CONTAINER_NAME}" \
    pg_isready -q -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" >/dev/null 2>&1; then
    ready=1
    break
  fi
  sleep 1
done

if [[ "${ready}" -ne 1 ]]; then
  warn "last database log lines:"
  docker logs --tail 20 "${DB_CONTAINER_NAME}" >&2 || true
  die "PostgreSQL did not become ready within 60 seconds"
fi
log "PostgreSQL is ready"

# --- 4. application image -------------------------------------------------
if [[ "${SIS_FORCE_BUILD:-0}" == "1" ]] || ! image_exists "${APP_IMAGE}"; then
  log "Building application image ${APP_IMAGE} (first run takes a few minutes)"
  docker build \
    --tag "${APP_IMAGE}" \
    --tag "${IMAGE_REPO}:latest" \
    "${PROJECT_ROOT}"
else
  log "Application image ${APP_IMAGE} already exists (set SIS_FORCE_BUILD=1 to rebuild)"
fi

# A rebuilt image must replace an application container that still runs the
# previous one, otherwise the demo would silently use stale code.
if container_exists "${APP_CONTAINER_NAME}"; then
  running_image_id="$(docker container inspect -f '{{.Image}}' "${APP_CONTAINER_NAME}")"
  wanted_image_id="$(docker image inspect -f '{{.Id}}' "${APP_IMAGE}")"
  if [[ "${running_image_id}" != "${wanted_image_id}" ]]; then
    log "Application image changed; recreating container ${APP_CONTAINER_NAME}"
    docker rm -f "${APP_CONTAINER_NAME}" >/dev/null
  fi
fi

# --- 5. application container --------------------------------------------
if container_exists "${APP_CONTAINER_NAME}"; then
  if container_running "${APP_CONTAINER_NAME}"; then
    log "Application container ${APP_CONTAINER_NAME} is already running"
  else
    docker start "${APP_CONTAINER_NAME}" >/dev/null
    log "Started existing application container ${APP_CONTAINER_NAME}"
  fi
else
  log "Creating application container ${APP_CONTAINER_NAME}"
  docker run -d \
    --name "${APP_CONTAINER_NAME}" \
    --network "${NETWORK_NAME}" \
    --env "PGHOST=${DB_CONTAINER_NAME}" \
    --env "PGPORT=5432" \
    --env "PGUSER=${POSTGRES_USER}" \
    --env "PGPASSWORD=${POSTGRES_PASSWORD}" \
    --env "PGDATABASE=${POSTGRES_DB}" \
    --env "PGCONNECT_TIMEOUT=10" \
    --env "SIS_LOG_LEVEL=${SIS_LOG_LEVEL}" \
    "${APP_IMAGE}" >/dev/null
fi

log "Verifying the application container"
docker exec "${APP_CONTAINER_NAME}" sis --version
docker exec "${APP_CONTAINER_NAME}" sis init

log "SIS is ready. Try: ./sis list"
