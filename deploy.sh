#!/usr/bin/env bash
# Cross-build the .deb and (optionally) copy it to a device over SSH.
#
#   ./deploy.sh                                  # just build dist/ZeroShare_*.deb
#   REMOTE_USER=oruam REMOTE_HOST=zero.oruam.cloud ./deploy.sh   # build + copy
set -euo pipefail

WORKFLOW_PRESET="${WORKFLOW_PRESET:-cp0-cross-package}"
REMOTE_USER="${REMOTE_USER:-}"
REMOTE_HOST="${REMOTE_HOST:-}"
REMOTE_DIR="${REMOTE_DIR:-/home/${REMOTE_USER}}"
PACKAGE_GLOB="${PACKAGE_GLOB:-dist/ZeroShare_*_arm64.deb}"

printf '\n==> cmake --workflow --preset %s\n' "${WORKFLOW_PRESET}"
cmake --workflow --preset "${WORKFLOW_PRESET}"

shopt -s nullglob
packages=( ${PACKAGE_GLOB} )
shopt -u nullglob
if (( ${#packages[@]} == 0 )); then
  printf 'No package matched: %s\n' "${PACKAGE_GLOB}" >&2
  exit 1
fi
latest="$(ls -t "${packages[@]}" | head -n 1)"

if [[ -z "${REMOTE_USER}" || -z "${REMOTE_HOST}" ]]; then
  printf 'Package ready: %s\n' "${latest}"
  printf 'Set REMOTE_USER and REMOTE_HOST to copy it to a device.\n' >&2
  exit 0
fi

printf '\n==> scp %s -> %s@%s:%s\n' "${latest}" "${REMOTE_USER}" "${REMOTE_HOST}" "${REMOTE_DIR}"
scp "${latest}" "${REMOTE_USER}@${REMOTE_HOST}:${REMOTE_DIR}"
printf '\n==> Done. On the device: sudo apt install %s/%s\n' "${REMOTE_DIR}" "$(basename "${latest}")"
