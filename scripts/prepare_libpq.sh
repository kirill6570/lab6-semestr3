#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
if [ -f /usr/include/postgresql/libpq-fe.h ]; then exit 0; fi
if [ -f .deps/usr/include/postgresql/libpq-fe.h ]; then exit 0; fi
if ! command -v apt-get >/dev/null || ! command -v dpkg-deb >/dev/null; then
  echo 'Установи libpq-dev средствами своей системы.' >&2
  exit 1
fi
mkdir -p .deps/downloads
(cd .deps/downloads && apt-get download libpq-dev libpq5)
for package in .deps/downloads/*.deb; do dpkg-deb -x "$package" .deps; done
