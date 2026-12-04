#!/usr/bin/env bash
#
# Shared configuration and helpers for the SIS orchestration scripts.
#
# This file is meant to be sourced, never executed directly:
#
#   source "$(dirname -- "${BASH_SOURCE[0]}")/lib.sh"
#
# Configuration precedence (highest first):
#   1. variables exported by the caller
#   2. values from .env in the project root
#   3. the defaults below

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd -- "${SCRIPT_DIR}/.." && pwd)"
readonly SCRIPT_DIR PROJECT_ROOT

# Load .env when it exists. Values already exported by the caller win, so
# "POSTGRES_IMAGE=postgres:latest ./scripts/start.sh" behaves as documented.
# The file is parsed instead of sourced: sourcing would overwrite the caller's
# environment and would execute arbitrary shell code from a data file.
load_env_file() {
  local file="$1"
  local line key value

  [[ -f "${file}" ]] || return 0

  while IFS= read -r line || [[ -n "${line}" ]]; do
    line="${line%$'\r'}"
    [[ "${line}" =~ ^[[:space:]]*# ]] && continue
    [[ "${line}" =~ ^[[:space:]]*$ ]] && continue
    [[ "${line}" != *=* ]] && continue

    key="${line%%=*}"
    value="${line#*=}"
    key="${key//[[:space:]]/}"
    [[ -z "${key}" ]] && continue

    if [[ -z "${!key+x}" ]]; then
      if [[ ${#value} -ge 2 ]] &&
        { [[ "${value}" == \"*\" && "${value}" == *\" ]] ||
          [[ "${value}" == \'*\' && "${value}" == *\' ]]; }; then
        value="${value:1:${#value}-2}"
      fi
      export "${key}=${value}"
    fi
  done <"${file}"
}

load_env_file "${PROJECT_ROOT}/.env"

# --- PostgreSQL -----------------------------------------------------------
POSTGRES_USER="${POSTGRES_USER:-sis}"
POSTGRES_PASSWORD="${POSTGRES_PASSWORD:-sis_dev_password}"
POSTGRES_DB="${POSTGRES_DB:-sis}"
POSTGRES_IMAGE="${POSTGRES_IMAGE:-postgres:16-alpine}"

# --- Docker resources -----------------------------------------------------
NETWORK_NAME="${NETWORK_NAME:-sis-net}"
VOLUME_NAME="${VOLUME_NAME:-sis-db-data}"
DB_CONTAINER_NAME="${DB_CONTAINER_NAME:-sis-db}"
APP_CONTAINER_NAME="${APP_CONTAINER_NAME:-sis-app}"

# --- Application image ----------------------------------------------------
DOCKERHUB_USER="${DOCKERHUB_USER:-hmzrn}"
IMAGE_NAME="${IMAGE_NAME:-sis-project-app}"
IMAGE_TAG="${IMAGE_TAG:-v1.0}"
SIS_LOG_LEVEL="${SIS_LOG_LEVEL:-INFO}"

IMAGE_REPO="${DOCKERHUB_USER}/${IMAGE_NAME}"
APP_IMAGE="${IMAGE_REPO}:${IMAGE_TAG}"

# shellcheck disable=SC2034  # consumed by the scripts that source this file
readonly_image_vars() {
  readonly IMAGE_REPO APP_IMAGE
}
readonly_image_vars

# --- Output helpers -------------------------------------------------------
log() {
  printf '==> %s\n' "$*"
}

warn() {
  printf 'warning: %s\n' "$*" >&2
}

die() {
  printf 'error: %s\n' "$*" >&2
  exit 1
}

# --- Docker helpers -------------------------------------------------------
require_docker() {
  command -v docker >/dev/null 2>&1 ||
    die "docker is not installed or not on PATH"
  docker info >/dev/null 2>&1 ||
    die "cannot reach the Docker daemon (is it running? are you in the 'docker' group?)"
}

container_exists() {
  docker container inspect "$1" >/dev/null 2>&1
}

container_running() {
  [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]
}

image_exists() {
  docker image inspect "$1" >/dev/null 2>&1
}

# Prints the container's health status, or "none" when no healthcheck exists.
container_health() {
  docker container inspect \
    -f '{{if .State.Health}}{{.State.Health.Status}}{{else}}none{{end}}' \
    "$1" 2>/dev/null || printf 'unknown\n'
}
