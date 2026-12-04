#!/usr/bin/env bash
#
# Report the state of every SIS Docker resource without changing anything.
#
# Exit code: 0 when the database and application containers are running and
# PostgreSQL accepts connections, 1 otherwise.
#
# Usage: ./scripts/status.sh

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib.sh
# shellcheck disable=SC1091  # lib.sh is linted separately in the same run
source "${SCRIPT_DIR}/lib.sh"

require_docker

run_psql() {
  docker exec "${DB_CONTAINER_NAME}" \
    psql -v ON_ERROR_STOP=1 -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" -tAc "$1"
}

healthy=0
printf 'SIS status\n'
printf '==========\n'

if docker network inspect "${NETWORK_NAME}" >/dev/null 2>&1; then
  printf '  %-8s %-20s %s\n' "network" "${NETWORK_NAME}" "present"
else
  printf '  %-8s %-20s %s\n' "network" "${NETWORK_NAME}" "missing"
fi

if docker volume inspect "${VOLUME_NAME}" >/dev/null 2>&1; then
  printf '  %-8s %-20s %s\n' "volume" "${VOLUME_NAME}" "present"
else
  printf '  %-8s %-20s %s\n' "volume" "${VOLUME_NAME}" "missing"
fi

if container_running "${DB_CONTAINER_NAME}"; then
  printf '  %-8s %-20s %s\n' "db" "${DB_CONTAINER_NAME}" \
    "running (health: $(container_health "${DB_CONTAINER_NAME}"))"
else
  if container_exists "${DB_CONTAINER_NAME}"; then
    state="stopped"
  else
    state="missing"
  fi
  printf '  %-8s %-20s %s\n' "db" "${DB_CONTAINER_NAME}" "${state}"
  healthy=1
fi

if container_running "${APP_CONTAINER_NAME}"; then
  app_image="$(docker container inspect -f '{{.Config.Image}}' "${APP_CONTAINER_NAME}")"
  printf '  %-8s %-20s %s\n' "app" "${APP_CONTAINER_NAME}" "running (${app_image})"
else
  if container_exists "${APP_CONTAINER_NAME}"; then
    state="stopped"
  else
    state="missing"
  fi
  printf '  %-8s %-20s %s\n' "app" "${APP_CONTAINER_NAME}" "${state}"
  healthy=1
fi

if container_running "${DB_CONTAINER_NAME}" &&
  docker exec "${DB_CONTAINER_NAME}" \
    pg_isready -q -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" >/dev/null 2>&1; then
  printf '  %-8s %-20s %s\n' "database" "${POSTGRES_DB}" "accepting connections"
  if [[ "$(run_psql "SELECT to_regclass('public.students') IS NOT NULL")" == "t" ]]; then
    students="$(run_psql 'SELECT count(*) FROM students')"
    printf '  %-8s %-20s %s\n' "schema" "students" "ready, ${students} row(s)"
  else
    printf '  %-8s %-20s %s\n' "schema" "students" "not created yet (run ./sis init)"
  fi
else
  printf '  %-8s %-20s %s\n' "database" "${POSTGRES_DB}" "not reachable"
  healthy=1
fi

if [[ "${healthy}" -eq 0 ]]; then
  printf '\nAll services are healthy.\n'
  exit 0
fi

printf '\nSome services are not healthy. Run ./scripts/start.sh.\n'
exit 1
