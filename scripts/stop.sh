#!/usr/bin/env bash
#
# Stop and remove the SIS containers.
#
# The named volume is deliberately kept: student data must survive a restart.
# Use ./scripts/reset.sh to delete the volume as well.
#
# Usage: ./scripts/stop.sh

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib.sh
# shellcheck disable=SC1091  # lib.sh is linted separately in the same run
source "${SCRIPT_DIR}/lib.sh"

require_docker

for container in "${APP_CONTAINER_NAME}" "${DB_CONTAINER_NAME}"; do
  if container_exists "${container}"; then
    docker rm -f "${container}" >/dev/null
    log "Removed container ${container}"
  else
    log "Container ${container} is not present"
  fi
done

log "Volume ${VOLUME_NAME} was kept (use ./scripts/reset.sh to delete it)"
