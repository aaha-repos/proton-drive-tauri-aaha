#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

revision=${1:?Usage: build-production-rpm.sh <exact-git-revision>}
if [[ ! "$revision" =~ ^[0-9a-f]{40}$ ]]; then
  printf 'Build requires a full 40-character Git commit SHA\n' >&2
  exit 1
fi
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
repo_root=$(git -C "$script_dir" rev-parse --show-toplevel)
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

name=proton-drive-aaha
version=3.0.0
release=4.fc45
topdir="$repo_root/build/rpm-production"
output="$repo_root/dist/qt-production"
mkdir -p "$topdir"/{BUILD,BUILDROOT,RPMS,SOURCES,SPECS,SRPMS} "$output"
archive="$topdir/SOURCES/$name-$version.tar.gz"
git -C "$repo_root" archive --format=tar --prefix="$name-$version/" "$resolved" -- \
  CMakeLists.txt src-qt tests/qt assets/qt/aaha-drive-folder.svg \
  packaging/fedora/Containerfile.production \
  packaging/fedora/proton-drive-aaha.desktop \
  packaging/fedora/proton-drive-aaha.spec \
  tools/build-production-rpm.sh tools/verify-production-rpm.sh \
  tools/verify-production-source.sh tools/test-production-lifecycle.sh \
  LICENSE LICENSES/CC-BY-4.0.txt LICENSES/GPL-3.0-only.txt LICENSES/LGPL-3.0-only.txt \
  README.md PRIVACY.md SECURITY.md NOTICE CHANGELOG.md \
  docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md \
  docs/research/2026-12-08-proton-drive-qt-provider-rights.md \
  docs/testing/fedora-qt-production.md | gzip -n > "$archive"
"$repo_root/tools/verify-production-source.sh" "$archive" "$resolved"
cp "$repo_root/packaging/fedora/$name.spec" "$topdir/SPECS/$name.spec"
if [[ ${AAHA_IN_PINNED_FEDORA_CONTAINER:-} == 1 ]]; then
  if [[ ! -f /.dockerenv && ! -f /run/.containerenv ]] ||
     [[ $(rpm -E '%{fedora}') != 45 || $(uname -m) != x86_64 ]] ||
     [[ $(rpm -q --qf '%{VERSION}-%{RELEASE}' qt6-qtbase) != 6.12.1-1.fc45 ]] ||
     [[ $(rpm -q --qf '%{VERSION}-%{RELEASE}' qt6-qtwebengine) != 6.140.1-1.fc45 ]]; then
    printf 'Current container must be pinned Fedora 45 x86_64 with the reviewed Qt pair\n' >&2
    exit 1
  fi
  rpmbuild --define "_topdir $topdir" -ba "$topdir/SPECS/$name.spec"
else
  builder=localhost/aaha-fedora45-qt-production-builder:latest
  podman build -q -t "$builder" -f "$repo_root/packaging/fedora/Containerfile.production" \
    "$repo_root/packaging/fedora"
  podman run --rm --network=none --userns=keep-id \
    --user "$(id -u):$(id -g)" --env HOME=/tmp --shm-size=512m \
    --volume "$topdir:$topdir:Z" "$builder" \
    rpmbuild --define "_topdir $topdir" -ba "$topdir/SPECS/$name.spec"
fi

binary="$topdir/RPMS/x86_64/$name-$version-$release.x86_64.rpm"
source="$topdir/SRPMS/$name-$version-$release.src.rpm"
if [[ ! -f "$binary" || ! -f "$source" ]]; then
  printf 'Expected Fedora 45 production candidate RPM and SRPM\n' >&2
  exit 1
fi
cp "$binary" "$source" "$output/"
"$repo_root/tools/verify-production-rpm.sh" "$output/$(basename "$binary")"
(
  cd "$output"
  sha256sum "$(basename "$binary")" "$(basename "$source")" > SHA256SUMS
)
printf '%s\n' "$resolved" > "$output/source-revision.txt"
printf 'Built production candidate from %s in %s\n' "$resolved" "$output"
