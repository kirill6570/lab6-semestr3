-- Запрос 6. Популярность компьютеров по завершённым сеансам.
SELECT pc.number AS "Место",count(s.id) AS "Посещений",
       round(coalesce(sum(extract(epoch FROM (s.ends_at-s.starts_at))/3600),0),2) AS "Часов"
FROM computers pc LEFT JOIN sessions s ON s.computer_id=pc.id AND s.status='completed'
GROUP BY pc.id ORDER BY "Посещений" DESC,pc.number;
