#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

candidate=${1:-}
if [[ -z "$candidate" || ! -f "$candidate" ]]; then
  printf 'Preview RPM is missing: %s\n' "${candidate:-<none>}" >&2
  exit 1
fi

mapfile -t identity < <(rpm -qp --qf '%{NAME}\n%{VERSION}\n%{RELEASE}\n%{ARCH}\n' "$candidate")
if [[ ${identity[0]:-} != proton-drive-aaha-qt-preview ||
      ${identity[1]:-} != '3.0.0~preview' ||
      ${identity[2]:-} != '6.fc45' ||
      ${identity[3]:-} != x86_64 ]]; then
  printf 'Unexpected preview RPM identity\n' >&2
  exit 1
fi

mapfile -t payload < <(rpm -qlp "$candidate")
has_path() {
  local expected=$1
  local path
  for path in "${payload[@]}"; do
    [[ "$path" == "$expected" ]] && return 0
  done
  return 1
}

for required in \
  /usr/bin/proton-drive-aaha-qt-preview \
  /usr/share/applications/proton-drive-aaha-qt-preview.desktop \
  /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha-qt-preview.svg \
  /usr/share/doc/proton-drive-aaha-qt-preview/SECURITY.md \
  /usr/share/doc/proton-drive-aaha-qt-preview/docs/testing/fedora-qt-preview.md \
  /usr/share/doc/proton-drive-aaha-qt-preview/docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md \
  /usr/share/doc/proton-drive-aaha-qt-preview/docs/research/2026-12-08-proton-drive-qt-provider-rights.md; do
  if ! has_path "$required"; then
    printf 'Preview RPM lacks %s\n' "$required" >&2
    exit 1
  fi
done

for forbidden in \
  /usr/bin/proton-drive-aaha \
  /usr/share/applications/proton-drive-aaha.desktop \
  /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg; do
  if has_path "$forbidden"; then
    printf 'Preview RPM collides with Tauri path %s\n' "$forbidden" >&2
    exit 1
  fi
done

for path in "${payload[@]}"; do
  if [[ "$path" == *.AppImage || "$path" == *.deb ]]; then
    printf 'Preview RPM carries a legacy release artifact\n' >&2
    exit 1
  fi
done
webengine_dependency=false
while IFS= read -r requirement; do
  [[ "$requirement" == libQt6WebEngineWidgets.so.6* ]] && webengine_dependency=true
done < <(rpm -qp --requires "$candidate")
if [[ "$webengine_dependency" != true ]]; then
  printf 'Preview RPM lacks a Qt WebEngine runtime dependency\n' >&2
  exit 1
fi

printf 'Verified %s %s %s %s\n' "${identity[@]}"
