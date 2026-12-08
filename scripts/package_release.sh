#!/usr/bin/env bash
# Thin wrapper around the shared psxrecomp bundled-release packager.
# Autofilled by tools/new_project_layout/setup_project.{sh,ps1}.
#
# Ships the COMPILED game built from this repo's committed generated/ C:
# executable, runtime data, bundled OpenBIOS, mod catalog, overlay toolchain.
# No sources, emitters, CLI, generated C, or BIOS dumps.
#
# Usage:
#   scripts/package_release.sh <build-dir> <artifact-tag> [recompiler-build-dir]
#
# Writes: dist/moh-<VERSION>-<artifact-tag>.zip
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-}"
ARTIFACT_TAG="${2:-}"
RECOMPILER_BUILD="${3:-build-recompiler}"

if [[ -z "${BUILD_DIR}" || -z "${ARTIFACT_TAG}" ]]; then
  echo "usage: $0 <build-dir> <artifact-tag> [recompiler-build-dir]" >&2
  exit 2
fi

PACKAGER="${ROOT}/scripts/package_game_release.sh"
if [[ ! -f "${PACKAGER}" ]]; then
  PACKAGER="${ROOT}/psxrecomp/tools/package_game_release.sh"
fi
if [[ ! -f "${PACKAGER}" ]]; then
  echo "error: no bundled-release packager found (scripts/package_game_release.sh)" >&2
  exit 1
fi
chmod +x "${PACKAGER}" 2>/dev/null || true

EXTRA=()
# Overlay shard cache. It is compiled FROM THE DISC, so CI (no disc) cannot
# build one: the committed static AOT shard is linked into the executable and
# the bundled overlay_toolchain/ compiles the rest from the player's disc at
# runtime. A developer packaging locally with a cache can ship it instead:
#   PSX_OVERLAY_CACHE_ROOT=/path/to/cache scripts/package_release.sh ...
if [[ -n "${PSX_OVERLAY_CACHE_ROOT:-}" ]]; then
  EXTRA+=(--overlay-cache-root "${PSX_OVERLAY_CACHE_ROOT}")
else
  EXTRA+=(--ship-without-overlay-cache-because \
    "no disc at package time: the committed static AOT shard is compiled in and overlay_toolchain/ autocompiles the rest on the player's machine")
fi
# Extra docs and launchers shipped at the archive root.
DOCS=(recomplauncher.json ALPHA_README.md)
if [[ "${ARTIFACT_TAG}" == linux-* ]]; then
  DOCS+=(scripts/linux-release/run-flat.sh)
else
  DOCS+=(RunFlat.bat RunVR-VDXR.bat RunVR-SteamVR.bat RunVR-SteamVR-Pace.bat
         RunVR-Oculus.bat)
fi
for _doc in "${DOCS[@]}"; do
  if [[ -f "${ROOT}/${_doc}" ]]; then
    EXTRA+=(--doc "${_doc}")
  fi
done

# Linux launchers are tar archives; Windows keeps the zip.
ARCHIVE_ARGS=()
case "${ARTIFACT_TAG}" in
  linux-*) ARCHIVE_ARGS+=(--archive tar.gz) ;;
esac

cd "${ROOT}"
bash "${PACKAGER}" \
  --root "${ROOT}" \
  --build-dir "${BUILD_DIR}" \
  --artifact "${ARTIFACT_TAG}" \
  --zip-prefix moh \
  --exe-name Medal_of_Honor__Recompiled \
  --display-name "Medal of Honor  Recompiled" \
  --recompiler-build "${RECOMPILER_BUILD}" \
  --version-env RELEASE_VERSION \
  --disc-hint "your legally owned Medal of Honor disc" \
  "${ARCHIVE_ARGS[@]}" \
  "${EXTRA[@]}"

if [[ "${ARTIFACT_TAG}" == windows-* ]]; then
  "${PSX_RELEASE_STAGE_PYTHON:-python3}" scripts/finalize_alpha.py \
    --build-dir "${BUILD_DIR}" --version "$(tr -d '[:space:]' < VERSION)" --artifact "${ARTIFACT_TAG}"
fi
