# Схема базы данных компьютерного клуба

Все таблицы имеют первичный ключ id типа bigint, создаваемый PostgreSQL.

| Сущность | Назначение | Основные поля |
|---|---|---|
| clients | Клиенты | full_name, phone, registered_at |
| rooms | Залы клуба | name, category |
| computers | Компьютерные места | room_id, number, cpu, gpu, ram_gb, operational |
| tariffs | Тарифы | name, price_per_hour |
| sessions | Сеансы и бронирования | client_id, computer_id, tariff_id, starts_at, ends_at, hourly_rate, status, total_cost |
| payments | Платежи | session_id, amount, method, paid_at |

## Связи

- rooms.id → computers.room_id: один зал содержит много компьютеров.
- clients.id → sessions.client_id: у клиента может быть много сеансов.
- computers.id → sessions.computer_id: на компьютере бывает много сеансов в разные интервалы.
- tariffs.id → sessions.tariff_id: тариф используется многими сеансами.
- sessions.id → payments.session_id: у сеанса ноль или один платёж; session_id уникален.

Таким образом, все таблицы входят в одну связанную схему.
Для внешних ключей используется ON DELETE RESTRICT: история не удаляется каскадно.

## Атрибуты

| Таблица | Атрибут | Тип | Обязателен | Ограничение |
|---|---|---|---|---|
| clients | full_name | text | Да | От 2 до 120 символов после trim |
| clients | phone | varchar(11) | Да | 11 цифр, UNIQUE |
| clients | registered_at | timestamp | Да | По умолчанию время регистрации |
| rooms | name | text | Да | Непустой, UNIQUE |
| rooms | category | text | Да | standard или vip |
| computers | room_id | bigint | Да | FK rooms |
| computers | number | integer | Да | Больше нуля, UNIQUE |
| computers | cpu, gpu | text | Да | Названия комплектующих |
| computers | ram_gb | integer | Да | Больше нуля |
| computers | operational | boolean | Да | По умолчанию true |
| tariffs | name | text | Да | UNIQUE |
| tariffs | price_per_hour | numeric(10,2) | Да | Больше нуля |
| sessions | client_id | bigint | Да | FK clients |
| sessions | computer_id | bigint | Да | FK computers |
| sessions | tariff_id | bigint | Да | FK tariffs |
| sessions | starts_at, ends_at | timestamp | Да | Конечные даты, длительность (0;24] часов |
| sessions | hourly_rate | numeric(10,2) | Да | Цена на момент брони, больше нуля |
| sessions | status | text | Да | reserved, completed, cancelled |
| sessions | total_cost | numeric(12,2) | Вычисляется | Округление длительности в часах × hourly_rate |
| payments | session_id | bigint | Да | FK sessions, UNIQUE |
| payments | amount | numeric(12,2) | Да | Больше нуля, равна стоимости завершённого сеанса |
| payments | method | text | Да | cash или card |
| payments | paid_at | timestamp | Да | По умолчанию время оплаты |

Данные клиента, компьютера и тарифа не копируются в каждый сеанс.
Отдельный hourly_rate хранит историческую цену бронирования, которая может отличаться
от актуальной цены тарифа. total_cost вычисляется, а не вводится вручную.
Расширение btree_gist используется для ограничений пересечения интервалов;
оно устанавливается владельцем подготовленной учебной базы.

Документация библиотек:
- [libpq и параметры запросов](https://www.postgresql.org/docs/16/libpq-exec.html)
- [Диапазоны и исключающие ограничения](https://www.postgresql.org/docs/16/rangetypes.html)
