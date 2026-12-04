#!/usr/bin/env bash
#
# Remove every SIS Docker resource: containers, the named volume and the
# private network. This deletes all student data and cannot be undone.
#
# Usage: ./scripts/reset.sh [--force]
#   --force  do not ask for confirmation (needed in scripts and CI)

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib.sh
# shellcheck disable=SC1091  # lib.sh is linted separately in the same run
source "${SCRIPT_DIR}/lib.sh"

require_docker

force=0
case "${1:-}" in
  -f | --force)
    force=1
    ;;
  "")
    ;;
  *)
    die "usage: $0 [--force]"
    ;;
esac

if [[ "${force}" -ne 1 ]]; then
  if [[ ! -t 0 ]]; then
    die "stdin is not a terminal; pass --force to reset without confirmation"
  fi
  printf 'This deletes containers, volume %s and network %s.\n' \
    "${VOLUME_NAME}" "${NETWORK_NAME}"
  printf 'All student data will be lost. Continue? [y/N] '
  read -r answer
  case "${answer}" in
    y | Y | yes | YES)
      ;;
    *)
      log "Aborted; nothing was changed"
      exit 0
      ;;
  esac
fi

for container in "${APP_CONTAINER_NAME}" "${DB_CONTAINER_NAME}"; do
  if container_exists "${container}"; then
    docker rm -f "${container}" >/dev/null
    log "Removed container ${container}"
  else
    log "Container ${container} is not present"
  fi
done

if docker volume inspect "${VOLUME_NAME}" >/dev/null 2>&1; then
  docker volume rm "${VOLUME_NAME}" >/dev/null
  log "Removed volume ${VOLUME_NAME}"
else
  log "Volume ${VOLUME_NAME} is not present"
fi

if docker network inspect "${NETWORK_NAME}" >/dev/null 2>&1; then
  docker network rm "${NETWORK_NAME}" >/dev/null
  log "Removed network ${NETWORK_NAME}"
else
  log "Network ${NETWORK_NAME} is not present"
fi

log "Reset complete"
