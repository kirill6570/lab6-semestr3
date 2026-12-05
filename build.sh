#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
mkdir -p bin
flags=()
if [ -f .deps/usr/include/postgresql/libpq-fe.h ]; then
  arch=$(dpkg-architecture -qDEB_HOST_MULTIARCH)
  flags=(-I.deps/usr/include/postgresql -L".deps/usr/lib/$arch" "-Wl,-rpath,\$ORIGIN/../.deps/usr/lib/$arch")
elif [ -f /usr/include/postgresql/libpq-fe.h ]; then
  flags=(-I/usr/include/postgresql)
else
  echo 'Не найден libpq-dev. Выполни bash scripts/prepare_libpq.sh или установи libpq-dev.' >&2
  exit 1
fi
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude "${flags[@]}" \
  src/main.cpp src/Database.cpp src/Club.cpp src/Tests.cpp -lpq -o bin/lab6_cpp
