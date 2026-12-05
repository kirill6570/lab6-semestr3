-- Запрос 10. Статистика залов: COUNT DISTINCT и условная агрегация.
SELECT r.name AS "Зал",count(DISTINCT pc.id) AS "Компьютеров",
       count(DISTINCT pc.id) FILTER (WHERE pc.operational) AS "Исправных",
       count(s.id) FILTER (WHERE s.status='completed') AS "Посещений",
       coalesce(sum(s.total_cost) FILTER (WHERE s.status='completed'),0)::numeric(12,2) AS "Начислено"
FROM rooms r LEFT JOIN computers pc ON pc.room_id=r.id LEFT JOIN sessions s ON s.computer_id=pc.id
GROUP BY r.id ORDER BY r.id;
