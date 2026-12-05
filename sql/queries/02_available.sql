-- Запрос 2. Свободные компьютеры на полуинтервале [начало, конец).
SELECT pc.id, pc.number AS "Место", r.name AS "Зал"
FROM computers pc JOIN rooms r ON r.id=pc.room_id
LEFT JOIN sessions s ON s.computer_id=pc.id AND s.status<>'cancelled'
 AND tsrange(s.starts_at,s.ends_at,'[)') && tsrange($1::timestamp,$2::timestamp,'[)')
WHERE pc.operational AND s.id IS NULL AND $2::timestamp>$1::timestamp
ORDER BY pc.number;
