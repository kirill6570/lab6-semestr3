-- Запрос 3. История посещений клиента: JOIN четырёх таблиц и WHERE.
SELECT s.id, c.full_name AS "Клиент", pc.number AS "Место", t.name AS "Тариф",
       s.starts_at AS "Начало",s.ends_at AS "Конец",s.status AS "Статус",s.total_cost AS "Стоимость"
FROM sessions s JOIN clients c ON c.id=s.client_id
JOIN computers pc ON pc.id=s.computer_id JOIN tariffs t ON t.id=s.tariff_id
WHERE c.phone=$1 ORDER BY s.starts_at;
