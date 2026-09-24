#!/usr/bin/env bash
# Locked, non-publishing build. Produces an AppImage, RPM, and DEB plus SHA256SUMS.
set -euo pipefail
cd "$(dirname "$0")"
npm ci
(cd src-tauri && cargo test --locked --release)
rm -rf dist src-tauri/target/release/bundle
npx tauri build --ci -- --locked
mkdir -p dist
find src-tauri/target/release/bundle -maxdepth 2 -type f \
  \( -name '*.AppImage' -o -name '*.rpm' -o -name '*.deb' \) -exec cp {} dist/ \;
for kind in AppImage rpm deb; do
  count="$(find dist -maxdepth 1 -name "*.${kind}" | wc -l)"
  [[ "$count" -eq 1 ]] || { echo "ERROR: expected exactly one .${kind}, found ${count}" >&2; exit 1; }
done
(cd dist && sha256sum -- *.AppImage *.rpm *.deb > SHA256SUMS && sha256sum -c SHA256SUMS)
echo "Build complete:"; ls -1 dist
