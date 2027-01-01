#!/usr/bin/env bash
# Builds the Perkkari installer.
#
#   installer/build_pkg.sh <Perkkari.component> <output folder>
#
# The plugin is signed without an Apple certificate, which is enough for your own
# Mac. macOS asks you to approve the installer once in System Settings.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
AU="$1" OUT="$2"
VERSION="$(head -1 "${HERE}/../VERSION")"
WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

mkdir -p "${WORK}/root/Library/Audio/Plug-Ins/Components" "${WORK}/pkgs" "${OUT}"
PLUGIN="${WORK}/root/Library/Audio/Plug-Ins/Components/Perkkari.component"
ditto "${AU}" "${PLUGIN}"
codesign --force --sign - "${PLUGIN}"
codesign --verify --strict "${PLUGIN}"

pkgbuild --quiet --root "${WORK}/root" --scripts "${HERE}/scripts" \
  --identifier com.perkkari.plugin --version "${VERSION}" --install-location / "${WORK}/pkgs/perkkari.pkg"
sed "s/@VERSION@/${VERSION}/g" "${HERE}/distribution.xml" > "${WORK}/distribution.xml"
productbuild --distribution "${WORK}/distribution.xml" --package-path "${WORK}/pkgs" \
  --resources "${HERE}/resources" "${OUT}/Perkkari-${VERSION}.pkg"
ls -lh "${OUT}/Perkkari-${VERSION}.pkg"
