-- Запрос 9. Клиенты с заданным числом посещений: GROUP BY и HAVING.
SELECT c.id,c.full_name AS "Клиент",count(*) AS "Посещений"
FROM clients c JOIN sessions s ON s.client_id=c.id WHERE s.status='completed'
GROUP BY c.id HAVING count(*)>=$1::integer ORDER BY "Посещений" DESC,c.id;
