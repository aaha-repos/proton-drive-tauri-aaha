#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

revision=${1:?Usage: build-preview-rpm.sh <exact-git-revision>}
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
  LICENSE README.md PRIVACY.md NOTICE CHANGELOG.md \
  docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md \
  docs/research/2026-12-08-proton-drive-qt-provider-rights.md \
  docs/testing/fedora-qt-preview.md | gzip -n > "$archive"
tools/verify-preview-source.sh "$archive"
cp "$repo_root/packaging/fedora/$name.spec" "$topdir/SPECS/$name.spec"
if command -v rpmbuild >/dev/null 2>&1; then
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

mapfile -t binaries < <(find "$topdir/RPMS/x86_64" -maxdepth 1 -type f -name "$name-$version-*.x86_64.rpm" -print)
mapfile -t sources < <(find "$topdir/SRPMS" -maxdepth 1 -type f -name "$name-$version-*.src.rpm" -print)
if [[ ${#binaries[@]} -ne 1 || ${#sources[@]} -ne 1 ]]; then
  printf 'Expected exactly one preview RPM and one SRPM\n' >&2
  exit 1
fi
cp "${binaries[0]}" "${sources[0]}" "$output/"
tools/verify-preview-rpm.sh "$output/$(basename "${binaries[0]}")"
(
  cd "$output"
  sha256sum "$(basename "${binaries[0]}")" "$(basename "${sources[0]}")" > SHA256SUMS
)
printf '%s\n' "$resolved" > "$output/source-revision.txt"
printf 'Built preview from %s in %s\n' "$resolved" "$output"
