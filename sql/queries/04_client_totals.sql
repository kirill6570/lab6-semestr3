-- Запрос 4. Посещения и платежи всех клиентов, включая клиентов без посещений.
SELECT c.id,c.full_name AS "Клиент",count(s.id) FILTER (WHERE s.status='completed') AS "Посещений",
       coalesce(sum(p.amount),0)::numeric(12,2) AS "Оплачено"
FROM clients c LEFT JOIN sessions s ON s.client_id=c.id
LEFT JOIN payments p ON p.session_id=s.id
GROUP BY c.id ORDER BY "Оплачено" DESC,c.id;
