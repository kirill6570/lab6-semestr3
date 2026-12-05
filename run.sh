#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
if [ ! -f .env ]; then echo 'Сначала выполни bash setup.sh.' >&2; exit 1; fi
set -a
source .env
set +a
if [ "${1:-}" = --no-build ]; then shift; else bash build.sh; fi
exec ./bin/lab6_cpp "$@"
