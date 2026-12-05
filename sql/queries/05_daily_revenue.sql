-- Запрос 5. Выручка по дням: WHERE, GROUP BY, SUM, HAVING.
SELECT paid_at::date AS "Дата",count(*) AS "Платежей",sum(amount) AS "Выручка"
FROM payments WHERE paid_at >= $1::date AND paid_at < $2::date+interval '1 day'
GROUP BY paid_at::date HAVING sum(amount)>=$3::numeric ORDER BY "Дата";
