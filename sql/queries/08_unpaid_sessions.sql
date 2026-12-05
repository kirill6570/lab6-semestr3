-- Запрос 8. Завершённые неоплаченные сеансы: LEFT JOIN и IS NULL.
SELECT s.id,c.full_name AS "Клиент",pc.number AS "Место",s.total_cost AS "К оплате"
FROM sessions s JOIN clients c ON c.id=s.client_id JOIN computers pc ON pc.id=s.computer_id
LEFT JOIN payments p ON p.session_id=s.id
WHERE s.status='completed' AND p.id IS NULL ORDER BY s.id;
