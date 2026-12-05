BEGIN;
-- Повторная загрузка примера не создаёт дубликатов.
INSERT INTO rooms(name,category) VALUES ('Основной зал','standard'),('VIP-зал','vip')
ON CONFLICT (name) DO NOTHING;
INSERT INTO tariffs(name,price_per_hour) VALUES ('Стандарт',100),('VIP',180),('Утренний',80)
ON CONFLICT (name) DO NOTHING;
INSERT INTO clients(full_name,phone) VALUES
('Иванов Иван Иванович','79000000001'),('Петров Пётр Петрович','79000000002'),
('Сидорова Анна Сергеевна','79000000003'),('Кузнецов Алексей Олегович','79000000004'),
('Смирнова Мария Игоревна','79000000005') ON CONFLICT (phone) DO NOTHING;
INSERT INTO computers(room_id,number,cpu,gpu,ram_gb,operational)
SELECT r.id,v.number,v.cpu,v.gpu,v.ram,v.working
FROM (VALUES
('Основной зал',1,'Intel Core i5','RTX 3060',16,true),
('Основной зал',2,'Intel Core i5','RTX 3060',16,true),
('Основной зал',3,'AMD Ryzen 5','RTX 4060',32,true),
('VIP-зал',4,'Intel Core i7','RTX 4070',32,true),
('VIP-зал',5,'AMD Ryzen 7','RTX 4070',32,true),
('VIP-зал',6,'AMD Ryzen 7','RTX 4080',64,false)
) AS v(room,number,cpu,gpu,ram,working) JOIN rooms r ON r.name=v.room
ON CONFLICT (number) DO NOTHING;
INSERT INTO sessions(client_id,computer_id,tariff_id,starts_at,ends_at,hourly_rate,status)
SELECT c.id,pc.id,t.id,v.start_time::timestamp,v.end_time::timestamp,t.price_per_hour,v.status
FROM (VALUES
('79000000001',1,'Стандарт','2026-12-06 10:00','2026-12-06 12:00','completed'),
('79000000002',2,'Утренний','2026-12-06 10:00','2026-12-06 11:30','completed'),
('79000000003',4,'VIP','2026-12-06 12:00','2026-12-06 14:00','completed'),
('79000000001',3,'Стандарт','2026-12-07 14:00','2026-12-07 16:00','reserved'),
('79000000004',5,'VIP','2026-12-07 15:00','2026-12-07 17:00','reserved'),
('79000000002',1,'Стандарт','2026-12-07 09:00','2026-12-07 10:00','cancelled')
) AS v(phone,number,tariff,start_time,end_time,status)
JOIN clients c ON c.phone=v.phone JOIN computers pc ON pc.number=v.number
JOIN tariffs t ON t.name=v.tariff
WHERE NOT EXISTS (SELECT 1 FROM sessions s WHERE s.client_id=c.id
                  AND s.computer_id=pc.id AND s.starts_at=v.start_time::timestamp);
INSERT INTO payments(session_id,amount,method,paid_at)
SELECT s.id,s.total_cost,'card',s.ends_at FROM sessions s
JOIN clients c ON c.id=s.client_id
WHERE s.status='completed' AND c.phone IN ('79000000001','79000000002')
AND s.starts_at='2026-12-06 10:00'::timestamp
ON CONFLICT (session_id) DO NOTHING;
COMMIT;
