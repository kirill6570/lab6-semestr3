-- Запрос 1. Компьютеры и залы: INNER JOIN.
SELECT pc.id, pc.number AS "Место", r.name AS "Зал", pc.cpu AS "Процессор",
       pc.gpu AS "Видеокарта", pc.ram_gb AS "ОЗУ", pc.operational AS "Исправен"
FROM computers pc INNER JOIN rooms r ON r.id=pc.room_id ORDER BY pc.number;
