#!/usr/bin/env bash
# Stage pinned release payloads for embedding in EzHEN.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CACHE="${EZHEN_CACHE_DIR:-${ROOT}/.cache/dependencies}"
VERSION="v1.06-p2k.1"
SHA256="1f534836ca24a13cd904f239e2c197313e72277a782441e849c74e952f722b76"
URL="https://github.com/Pharaoh2k/kstuff-ng-p2k/releases/download/${VERSION}/kstuff-ng-p2k-1.06.1.elf"
SMP_VERSION="1.7beta12"
SMP_SHA256="8755172ec9bef1bff5453ea75606e0caf7c41b5963f94f5a1087e7e8c6d9b1bd"
SMP_URL="https://github.com/drakmor/ShadowMountPlus/releases/download/${SMP_VERSION}/shadowmountplus.elf"
FORCE=0
VERIFY_ONLY=0

usage() {
  cat <<HELP
Stage the pinned kstuff-ng-p2k ${VERSION} (unified build for PS5 1.00
through 14.42) and ShadowMountPlus ${SMP_VERSION} ELFs.

The source revision is pinned in third_party/kstuff-ng. The release ELF is
verified against a checksum recorded in this script before it is embedded.

Options:
  --force          Download the ELF again
  --verify-only    Check the cached ELF without downloading
  --from-source    Accepted for compatibility; the verified release ELF is used
  --stub-missing   Accepted for compatibility; no stub payload is created
  -h, --help       Show this help
HELP
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --force) FORCE=1; shift ;;
    --verify-only) VERIFY_ONLY=1; shift ;;
    --from-source|--stub-missing) shift ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown option: $1" >&2; exit 1 ;;
  esac
done

verify_elf() {
  python3 - "$1" "$2" <<'PY'
import hashlib
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
data = path.read_bytes()
if not data.startswith(b"\x7fELF") or hashlib.sha256(data).hexdigest() != sys.argv[2]:
    raise SystemExit(f"Invalid ELF or SHA-256: {path}")
PY
}

mkdir -p "$CACHE"
stage_elf() {
  local name="$1" version="$2" sha="$3" url="$4"
  local dest="${CACHE}/${name}.elf"
  if [[ "$VERIFY_ONLY" -eq 1 ]]; then
    verify_elf "$dest" "$sha"
    echo "Verified cached ${name} ${version}: $dest"
    return
  fi
  if [[ "$FORCE" -eq 0 && -f "$dest" ]] && verify_elf "$dest" "$sha"; then
    echo "Verified cached ${name} ${version}: $dest"
    return
  fi
  command -v curl >/dev/null 2>&1 || { echo "curl is required" >&2; exit 1; }
  local tmp
  tmp="$(mktemp "${CACHE}/${name}.elf.XXXXXX")"
  if ! curl -fsSL --retry 3 --output "$tmp" "$url" ||
     ! verify_elf "$tmp" "$sha"; then
    rm -f "$tmp"
    return 1
  fi
  mv -f "$tmp" "$dest"
  echo "Verified ${name} ${version}: $dest"
}

stage_elf "kstuff" "$VERSION" "$SHA256" "$URL"
stage_elf "shadowmountplus" "$SMP_VERSION" "$SMP_SHA256" "$SMP_URL"
