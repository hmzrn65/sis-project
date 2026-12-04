#!/usr/bin/env bash
#
# Build the application image and publish it to Docker Hub.
#
# Requires an authenticated Docker Hub session (docker login) for the account
# in DOCKERHUB_USER. Both the version tag and "latest" are pushed.
#
# Usage: ./scripts/push.sh

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=lib.sh
# shellcheck disable=SC1091  # lib.sh is linted separately in the same run
source "${SCRIPT_DIR}/lib.sh"

require_docker

if [[ "${DOCKERHUB_USER}" == "your_dockerhub_username" ]]; then
  die "set DOCKERHUB_USER in .env before pushing"
fi

log "Building ${APP_IMAGE}"
docker build \
  --tag "${APP_IMAGE}" \
  --tag "${IMAGE_REPO}:latest" \
  "${PROJECT_ROOT}"

log "Smoke-testing the image"
docker run --rm "${APP_IMAGE}" sis --version

log "Pushing ${APP_IMAGE}"
if ! docker push "${APP_IMAGE}"; then
  die "push failed; run 'docker login' with an account that owns ${IMAGE_REPO}"
fi

log "Pushing ${IMAGE_REPO}:latest"
if ! docker push "${IMAGE_REPO}:latest"; then
  die "push of the latest tag failed"
fi

log "Published: https://hub.docker.com/r/${IMAGE_REPO}"
