#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

candidate=${1:-}
if [[ -z "$candidate" || ! -f "$candidate" ]]; then
  printf 'Production candidate RPM is missing: %s\n' "${candidate:-<none>}" >&2
  exit 1
fi

mapfile -t identity < <(rpm -qp --qf '%{NAME}\n%{VERSION}\n%{RELEASE}\n%{ARCH}\n' "$candidate")
if [[ ${identity[0]:-} != proton-drive-aaha ||
      ${identity[1]:-} != 3.0.0 ||
      ${identity[2]:-} != '2.fc45' ||
      ${identity[3]:-} != x86_64 ]]; then
  printf 'Unexpected production candidate RPM identity\n' >&2
  exit 1
fi

if [[ $(rpm -qp --qf '%{LICENSE}' "$candidate") != 'Apache-2.0 AND CC-BY-4.0' ]]; then
  printf 'Unexpected production candidate RPM license expression\n' >&2
  exit 1
fi

# Compare the Fedora RPM's SHA-256 file digests to the reviewed source.
# The RPM flag "l" marks %license files that survive --excludedocs.
source_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
file_metadata=$(rpm -qp --qf '[%{FILENAMES} %{FILEFLAGS:fflags} %{FILEDIGESTS}\n]' "$candidate")
for source in LICENSE NOTICE LICENSES/CC-BY-4.0.txt LICENSES/GPL-3.0-only.txt LICENSES/LGPL-3.0-only.txt; do
  path=/usr/share/licenses/proton-drive-aaha/${source##*/}
  digest=$(sha256sum < "$source_root/$source")
  if ! grep -Fxq "$path l ${digest%% *}" <<< "$file_metadata"; then
    printf 'Missing or incorrect %%license file in production RPM: %s\n' "$path" >&2
    exit 1
  fi
done

# The launcher paths are shared with Tauri. Verify the approved contents too.
for mapping in \
  'assets/qt/aaha-drive-folder.svg:/usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg' \
  'packaging/fedora/proton-drive-aaha.desktop:/usr/share/applications/proton-drive-aaha.desktop'; do
  digest=$(sha256sum < "$source_root/${mapping%%:*}")
  if ! grep -Fxq "${mapping#*:}  ${digest%% *}" <<< "$file_metadata"; then
    printf 'Incorrect AAHA Drive launcher or icon: %s\n' "${mapping#*:}" >&2
    exit 1
  fi
done

mapfile -t payload < <(rpm -qlp "$candidate")
has_path() {
  local expected=$1 path
  for path in "${payload[@]}"; do
    [[ "$path" == "$expected" ]] && return 0
  done
  return 1
}
for required in \
  /usr/bin/proton-drive-aaha \
  /usr/share/applications/proton-drive-aaha.desktop \
  /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha.svg \
  /usr/share/doc/proton-drive-aaha/SECURITY.md \
  /usr/share/doc/proton-drive-aaha/docs/testing/fedora-qt-production.md \
  /usr/share/doc/proton-drive-aaha/docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md \
  /usr/share/doc/proton-drive-aaha/docs/research/2026-12-08-proton-drive-qt-provider-rights.md; do
  if ! has_path "$required"; then
    printf 'Production candidate RPM lacks %s\n' "$required" >&2
    exit 1
  fi
done
for forbidden in \
  /usr/bin/proton-drive-aaha-qt-preview \
  /usr/share/applications/proton-drive-aaha-qt-preview.desktop \
  /usr/share/icons/hicolor/scalable/apps/proton-drive-aaha-qt-preview.svg; do
  if has_path "$forbidden"; then
    printf 'Production candidate RPM owns preview path %s\n' "$forbidden" >&2
    exit 1
  fi
done
for path in "${payload[@]}"; do
  if [[ "$path" == /usr/share/icons/hicolor/*/apps/proton-drive-aaha.png ]]; then
    printf 'Production candidate RPM carries an old Tauri icon: %s\n' "$path" >&2
    exit 1
  fi
  if [[ "$path" == *.AppImage || "$path" == *.deb ]]; then
    printf 'Production candidate RPM carries a legacy release artifact\n' >&2
    exit 1
  fi
done
requirements=$(rpm -qp --requires "$candidate")
for requirement in 'qt6-qtbase >= 6.12.1' 'qt6-qtwebengine >= 6.140.1'; do
  if ! grep -Fxq "$requirement" <<< "$requirements"; then
    printf 'Production candidate RPM lacks dependency: %s\n' "$requirement" >&2
    exit 1
  fi
done
if ! rpm -qp --conflicts "$candidate" | grep -Fxq proton-drive-aaha-qt-preview; then
  printf 'Production candidate RPM does not conflict with the preview package\n' >&2
  exit 1
fi
printf 'Verified %s %s %s %s\n' "${identity[@]}"
