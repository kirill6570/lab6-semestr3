#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
container=lab6-computer-club-postgres
if [ ! -f .env ] && docker container inspect "$container" >/dev/null 2>&1; then
  echo "Контейнер уже существует, но .env отсутствует. Восстанови .env из исходной папки проекта." >&2
  exit 1
fi
if [ ! -f .env ]; then
  umask 077
  password=$(od -An -N24 -tx1 /dev/urandom | tr -d ' \n')
  cat > .env <<ENV
PGHOST=127.0.0.1
PGPORT=5466
PGDATABASE=computer_club
PGUSER=clubstudent
PGPASSWORD=$password
ENV
fi
set -a
source .env
set +a
if docker container inspect "$container" >/dev/null 2>&1; then
  label=$(docker inspect --format '{{index .Config.Labels "lab6.project"}}' "$container")
  if [ "$label" != computer-club ]; then echo 'Имя контейнера занято другим проектом.' >&2; exit 1; fi
  docker start "$container" >/dev/null
else
  export POSTGRES_PASSWORD="$PGPASSWORD"
  docker run -d --name "$container" --label lab6.project=computer-club \
    -p "127.0.0.1:$PGPORT:5432" -v lab6_computer_club_data:/var/lib/postgresql/data \
    -e POSTGRES_USER="$PGUSER" -e POSTGRES_DB="$PGDATABASE" -e POSTGRES_PASSWORD \
    --health-cmd='pg_isready -U "$POSTGRES_USER" -d "$POSTGRES_DB"' \
    --health-interval=2s --health-timeout=2s --health-retries=30 \
    postgres:16-alpine >/dev/null
fi
for attempt in $(seq 1 60); do
  if [ "$(docker inspect --format '{{.State.Health.Status}}' "$container")" = healthy ]; then
    echo "PostgreSQL готов: 127.0.0.1:$PGPORT, база $PGDATABASE"
    exit 0
  fi
  sleep 1
done
echo 'Сервер не запустился. Проверь docker logs lab6-computer-club-postgres.' >&2
exit 1
