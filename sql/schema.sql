BEGIN;
CREATE EXTENSION IF NOT EXISTS btree_gist;

CREATE TABLE IF NOT EXISTS clients (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    full_name text NOT NULL CHECK (length(trim(full_name)) BETWEEN 2 AND 120),
    phone varchar(11) NOT NULL UNIQUE CHECK (phone ~ '^[0-9]{11}$'),
    registered_at timestamp NOT NULL DEFAULT localtimestamp
);
CREATE TABLE IF NOT EXISTS rooms (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name text NOT NULL UNIQUE CHECK (length(trim(name)) > 0),
    category text NOT NULL CHECK (category IN ('standard', 'vip'))
);
CREATE TABLE IF NOT EXISTS computers (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    room_id bigint NOT NULL REFERENCES rooms(id) ON DELETE RESTRICT,
    number integer NOT NULL UNIQUE CHECK (number > 0),
    cpu text NOT NULL,
    gpu text NOT NULL,
    ram_gb integer NOT NULL CHECK (ram_gb > 0),
    operational boolean NOT NULL DEFAULT true
);
CREATE TABLE IF NOT EXISTS tariffs (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    name text NOT NULL UNIQUE,
    price_per_hour numeric(10,2) NOT NULL CHECK (price_per_hour > 0)
);
CREATE TABLE IF NOT EXISTS sessions (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    client_id bigint NOT NULL REFERENCES clients(id) ON DELETE RESTRICT,
    computer_id bigint NOT NULL REFERENCES computers(id) ON DELETE RESTRICT,
    tariff_id bigint NOT NULL REFERENCES tariffs(id) ON DELETE RESTRICT,
    starts_at timestamp NOT NULL CHECK (isfinite(starts_at)),
    ends_at timestamp NOT NULL CHECK (isfinite(ends_at)),
    hourly_rate numeric(10,2) NOT NULL CHECK (hourly_rate > 0),
    status text NOT NULL DEFAULT 'reserved' CHECK (status IN ('reserved', 'completed', 'cancelled')),
    total_cost numeric(12,2) GENERATED ALWAYS AS
        (round(extract(epoch FROM (ends_at - starts_at)) / 3600 * hourly_rate, 2)) STORED,
    CHECK (ends_at > starts_at AND ends_at <= starts_at + interval '24 hours'),
    -- Соседние интервалы разрешены, пересекающиеся бронирования запрещены.
    EXCLUDE USING gist (computer_id WITH =, tsrange(starts_at, ends_at, '[)') WITH &&)
        WHERE (status <> 'cancelled'),
    EXCLUDE USING gist (client_id WITH =, tsrange(starts_at, ends_at, '[)') WITH &&)
        WHERE (status <> 'cancelled')
);
CREATE TABLE IF NOT EXISTS payments (
    id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    session_id bigint NOT NULL UNIQUE REFERENCES sessions(id) ON DELETE RESTRICT,
    amount numeric(12,2) NOT NULL CHECK (amount > 0),
    method text NOT NULL CHECK (method IN ('cash', 'card')),
    paid_at timestamp NOT NULL DEFAULT localtimestamp
);
CREATE INDEX IF NOT EXISTS sessions_tariff_idx ON sessions(tariff_id);
CREATE INDEX IF NOT EXISTS computers_room_idx ON computers(room_id);
CREATE INDEX IF NOT EXISTS payments_date_idx ON payments(paid_at);

CREATE OR REPLACE FUNCTION validate_payment() RETURNS trigger LANGUAGE plpgsql AS $$
DECLARE session_status text; expected numeric;
BEGIN
    SELECT status, total_cost INTO session_status, expected
    FROM sessions WHERE id = NEW.session_id FOR UPDATE;
    IF NOT FOUND THEN
        RAISE EXCEPTION 'Сеанс не найден' USING ERRCODE = '23503';
    END IF;
    IF session_status <> 'completed' OR NEW.amount <> expected THEN
        RAISE EXCEPTION 'Оплата разрешена только для завершённого сеанса и на полную стоимость'
            USING ERRCODE = '23514';
    END IF;
    RETURN NEW;
END $$;
DROP TRIGGER IF EXISTS payment_check ON payments;
CREATE TRIGGER payment_check BEFORE INSERT OR UPDATE ON payments
FOR EACH ROW EXECUTE FUNCTION validate_payment();

CREATE OR REPLACE FUNCTION validate_session() RETURNS trigger LANGUAGE plpgsql AS $$
DECLARE working boolean;
BEGIN
    IF TG_OP = 'UPDATE' AND OLD.status <> 'reserved' AND NEW IS DISTINCT FROM OLD THEN
        RAISE EXCEPTION 'Завершённый или отменённый сеанс изменять нельзя' USING ERRCODE = '23514';
    END IF;
    SELECT operational INTO working FROM computers WHERE id = NEW.computer_id FOR UPDATE;
    IF NOT FOUND THEN
        RAISE EXCEPTION 'Компьютер не найден' USING ERRCODE = '23503';
    END IF;
    IF NOT working AND NEW.status <> 'cancelled' THEN
        RAISE EXCEPTION 'Компьютер находится на обслуживании' USING ERRCODE = '23514';
    END IF;
    RETURN NEW;
END $$;
DROP TRIGGER IF EXISTS session_check ON sessions;
CREATE TRIGGER session_check BEFORE INSERT OR UPDATE ON sessions
FOR EACH ROW EXECUTE FUNCTION validate_session();
COMMIT;
