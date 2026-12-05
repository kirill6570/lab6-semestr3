-- Запрос 7. Тарифы дороже среднего: скалярный подзапрос и AVG.
SELECT id,name AS "Тариф",price_per_hour AS "Рублей в час" FROM tariffs
WHERE price_per_hour>(SELECT avg(price_per_hour) FROM tariffs)
ORDER BY price_per_hour DESC;
