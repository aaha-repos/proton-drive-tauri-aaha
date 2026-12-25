#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

revision=${1:?Usage: build-preview-rpm.sh <exact-git-revision>}
force_container=${AAHA_PREVIEW_USE_FEDORA_CONTAINER:-0}
if [[ "$force_container" != 0 && "$force_container" != 1 ]]; then
  printf 'AAHA_PREVIEW_USE_FEDORA_CONTAINER must be 0 or 1\n' >&2
  exit 1
fi
repo_root=$(git rev-parse --show-toplevel)
resolved=$(git -C "$repo_root" rev-parse --verify "$revision^{commit}")
head=$(git -C "$repo_root" rev-parse HEAD)
if [[ "$resolved" != "$head" ]]; then
  printf 'Build requires the checked-out exact revision\n' >&2
  exit 1
fi
if [[ -n $(git -C "$repo_root" status --porcelain --untracked-files=normal) ]]; then
  printf 'Build requires a clean worktree\n' >&2
  exit 1
fi

name=proton-drive-aaha-qt-preview
version='3.0.0~preview'
topdir="$repo_root/build/rpm"
output="$repo_root/dist/qt-preview"
mkdir -p "$topdir"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS} "$output"
archive="$topdir/SOURCES/$name-$version.tar.gz"
git -C "$repo_root" archive --format=tar --prefix="$name-$version/" "$resolved" -- \
  CMakeLists.txt src-qt tests/qt assets/qt/aaha-drive.svg \
  packaging/fedora/Containerfile.preview \
  packaging/fedora/proton-drive-aaha-qt-preview.desktop \
  packaging/fedora/proton-drive-aaha-qt-preview.spec \
  tools/build-preview-rpm.sh tools/verify-preview-rpm.sh tools/verify-preview-source.sh \
  LICENSE LICENSES/CC-BY-4.0.txt LICENSES/GPL-3.0-only.txt LICENSES/LGPL-3.0-only.txt README.md PRIVACY.md SECURITY.md NOTICE CHANGELOG.md \
  docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md \
  docs/research/2026-12-08-proton-drive-qt-provider-rights.md \
  docs/testing/fedora-qt-preview.md docs/testing/fedora-qt-production.md | gzip -n > "$archive"
tools/verify-preview-source.sh "$archive"
cp "$repo_root/packaging/fedora/$name.spec" "$topdir/SPECS/$name.spec"
if [[ "$force_container" != 1 ]] && command -v rpmbuild >/dev/null 2>&1; then
  if [[ $(rpm -E '%{fedora}') != 45 || $(rpm -E '%{_arch}') != x86_64 ||
        $(uname -m) != x86_64 ]]; then
    printf 'Local rpmbuild must run on Fedora 45 x86_64\n' >&2
    exit 1
  fi
  rpmbuild --define "_topdir $topdir" -ba "$topdir/SPECS/$name.spec"
else
  builder=localhost/aaha-fedora45-qt-preview-builder:latest
  podman build -q -t "$builder" -f "$repo_root/packaging/fedora/Containerfile.preview" \
    "$repo_root/packaging/fedora"
  podman run --rm --network=none --userns=keep-id \
    --user "$(id -u):$(id -g)" --env HOME=/tmp --shm-size=512m \
    --volume "$topdir:$topdir:Z" "$builder" \
    rpmbuild --define "_topdir $topdir" -ba "$topdir/SPECS/$name.spec"
fi

binary="$topdir/RPMS/x86_64/$name-$version-6.fc45.x86_64.rpm"
source="$topdir/SRPMS/$name-$version-6.fc45.src.rpm"
if [[ ! -f "$binary" || ! -f "$source" ]]; then
  printf 'Expected Fedora 45 preview RPM and SRPM\n' >&2
  exit 1
fi
cp "$binary" "$source" "$output/"
tools/verify-preview-rpm.sh "$output/$(basename "$binary")"
(
  cd "$output"
  sha256sum "$(basename "$binary")" "$(basename "$source")" > SHA256SUMS
)
printf '%s\n' "$resolved" > "$output/source-revision.txt"
printf 'Built preview from %s in %s\n' "$resolved" "$output"
