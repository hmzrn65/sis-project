#!/usr/bin/env bash
#
# check-env.sh - readiness check for a fresh Ubuntu VM.
#
# Verifies the OS, the toolchain, Docker access, libpqxx, Guest Additions and
# network reachability. It only reads state; nothing is installed or changed.
#
# Usage: bash scripts/check-env.sh
# Exit code: 0 when no check failed, 1 otherwise.

set -euo pipefail

PASS=0
WARN=0
FAIL=0

ok() { printf '[ OK ] %s\n' "$*"; PASS=$((PASS + 1)); }
warn() { printf '[WARN] %s\n' "$*"; WARN=$((WARN + 1)); }
fail() { printf '[FAIL] %s\n' "$*"; FAIL=$((FAIL + 1)); }
have() { command -v "$1" >/dev/null 2>&1; }
first_line() { head -n 1; }

echo "== System =="
if [[ -r /etc/os-release ]]; then
  # shellcheck disable=SC1091
  . /etc/os-release
  printf 'OS: %s\n' "${PRETTY_NAME:-unknown}"
else
  warn '/etc/os-release not found'
fi
printf 'Kernel: %s\n' "$(uname -r)"
printf 'Architecture: %s\n' "$(uname -m)"
printf 'User: %s (uid=%s)\n' "$(id -un)" "$(id -u)"
printf 'CPU cores: %s\n' "$(nproc)"
printf 'Memory: %s\n' "$(free -h | awk '/^Mem:/ {print $2}')"
printf 'Disk (/): %s\n' "$(df -h / | awk 'NR==2 {print $4 " free of " $2}')"

echo
echo "== Tools =="
for tool in git docker cmake g++ make shellcheck psql curl; do
  if have "$tool"; then
    version="$("$tool" --version 2>&1 | first_line || true)"
    ok "$tool: $version"
  else
    fail "$tool not found"
  fi
done

echo
echo "== Docker =="
if have docker; then
  if docker info >/dev/null 2>&1; then
    ok 'Docker daemon is reachable'
    if docker run --rm hello-world >/dev/null 2>&1; then
      ok 'docker run hello-world works'
    else
      fail 'docker run hello-world failed'
    fi
  else
    fail 'Docker daemon not reachable (start it or add the user to the docker group)'
  fi
  if id -nG | grep -qw docker; then
    ok 'User is in the docker group'
  else
    warn 'User is not in the docker group (run: sudo usermod -aG docker <user>)'
  fi
fi

echo
echo "== libpqxx =="
if have pkg-config && pkg-config --exists libpqxx 2>/dev/null; then
  ok "libpqxx: $(pkg-config --modversion libpqxx)"
elif dpkg -l 2>/dev/null | grep -q '^ii[[:space:]]\+libpqxx'; then
  ok 'libpqxx package installed (pkg-config metadata not found)'
else
  fail 'libpqxx development package not found (sudo apt install libpqxx-dev)'
fi

echo
echo "== VirtualBox =="
if have VBoxControl; then
  ok "Guest Additions: $(VBoxControl --version 2>/dev/null || echo unknown)"
else
  warn 'VBoxControl not found (Guest Additions missing; the Git workflow still works)'
fi

echo
echo "== Network =="
if have curl; then
  if curl -fsS --max-time 8 https://github.com >/dev/null 2>&1; then
    ok 'Internet access (github.com)'
  else
    fail 'No internet access to github.com'
  fi
  docker_hub_status="$(curl -sS -o /dev/null -w '%{http_code}' --max-time 8 \
    https://registry-1.docker.io/v2/ || true)"
  if [[ "${docker_hub_status}" == "200" || "${docker_hub_status}" == "401" ]]; then
    ok 'Docker Hub reachable'
  else
    warn "Docker Hub endpoint returned HTTP ${docker_hub_status:-unknown}"
  fi
fi

echo
echo "== Summary =="
printf 'PASS=%d WARN=%d FAIL=%d\n' "$PASS" "$WARN" "$FAIL"
if ((FAIL > 0)); then
  exit 1
fi
exit 0
