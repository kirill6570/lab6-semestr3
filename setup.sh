#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
bash scripts/prepare_libpq.sh
bash scripts/start_db.sh
bash build.sh
bash run.sh --no-build --init-demo
echo 'Всё готово. Запуск: bash run.sh'
