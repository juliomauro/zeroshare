#!/usr/bin/env bash
#
# Fetch the bundled File Browser server binary (linux/arm64) that ZeroShare
# ships in its .deb. Pinned by version and SHA-256 so CI and local builds are
# reproducible. Idempotent: a verified binary already in place is left alone.
#
# File Browser is MIT-licensed: https://github.com/filebrowser/filebrowser
set -euo pipefail

FB_VERSION="v2.63.23"
FB_ASSET="linux-arm64-filebrowser.tar.gz"
FB_SHA256="3dce8e94612fe8dd74343ed0fb34907e61dd3598f6ba0977f089d0d677302665"

here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
dest_dir="${here}/third_party/filebrowser"
dest="${dest_dir}/filebrowser"

sha_of() { # portable sha256 -> stdout
  if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1" | awk '{print $1}';
  else shasum -a 256 "$1" | awk '{print $1}'; fi
}

if [[ -f "${dest}" ]] && [[ "$(sha_of "${dest}")" == "${FB_SHA256}" ]]; then
  echo "filebrowser ${FB_VERSION} already present and verified."
  exit 0
fi

mkdir -p "${dest_dir}"
tmp="$(mktemp -d)"
trap 'rm -rf "${tmp}"' EXIT

url="https://github.com/filebrowser/filebrowser/releases/download/${FB_VERSION}/${FB_ASSET}"
echo "Downloading ${url}"
curl -fsSL "${url}" -o "${tmp}/fb.tgz"
tar -xzf "${tmp}/fb.tgz" -C "${tmp}" filebrowser
# Ship the bundled server's MIT license next to it.
tar -xzf "${tmp}/fb.tgz" -C "${tmp}" LICENSE 2>/dev/null \
  && install -m 0644 "${tmp}/LICENSE" "${dest_dir}/LICENSE.filebrowser" || true

got="$(sha_of "${tmp}/filebrowser")"
if [[ "${got}" != "${FB_SHA256}" ]]; then
  echo "ERROR: filebrowser checksum mismatch" >&2
  echo "  expected ${FB_SHA256}" >&2
  echo "  got      ${got}" >&2
  exit 1
fi

install -m 0755 "${tmp}/filebrowser" "${dest}"
echo "Installed verified filebrowser ${FB_VERSION} -> ${dest}"
