#include "Club.h"
#include <functional>
#include <iostream>

using namespace std;

namespace {
void require(bool valid, const string &message) {
  if (!valid)
    throw runtime_error("Тест не пройден: " + message);
}
void expectFailure(Database &db, const string &state,
                   const function<void()> &operation) {
  db.execute("SAVEPOINT expected_error");
  bool rejected = false;
  try {
    operation();
  } catch (const DatabaseError &error) {
    db.execute("ROLLBACK TO SAVEPOINT expected_error");
    rejected = error.state == state;
  }
  db.execute("RELEASE SAVEPOINT expected_error");
  require(rejected, "ожидался SQLSTATE " + state);
}
} // namespace

void selfTest(Database &db) {
  for (int number = 1; number <= 10; ++number)
    runReport(db, number, {}, true);
  db.execute("BEGIN");
  try {
    string suffix = db.query("SELECT txid_current()::text").value(0);
    string phone =
        db.query("SELECT n::text FROM "
                 "generate_series(99000000000::bigint,99000000999::bigint) n "
                 "WHERE NOT EXISTS(SELECT 1 FROM clients WHERE phone=n::text) "
                 "LIMIT 1")
            .value(0);
    string unusual = "Тест O'Брайен; DROP TABLE clients; --";
    string client =
        db.query(
              "INSERT INTO clients(full_name,phone) VALUES($1,$2) RETURNING id",
              {unusual, phone})
            .value(0);
    require(
        db.query("SELECT full_name FROM clients WHERE id=$1::bigint", {client})
                .value(0) == unusual,
        "параметризованный ввод");
    db.query("UPDATE clients SET full_name=$2 WHERE id=$1::bigint",
             {client, "Тестовый клиент"});
    require(
        db.query("SELECT full_name FROM clients WHERE id=$1::bigint", {client})
                .value(0) == "Тестовый клиент",
        "обновление клиента");
    expectFailure(db, "23505", [&] {
      db.query("INSERT INTO clients(full_name,phone) VALUES('Дубликат',$1)",
               {phone});
    });
    expectFailure(db, "23514", [&] {
      db.query("INSERT INTO clients(full_name,phone) VALUES('Неверный "
               "номер','abc')");
    });
    string room = db.query("INSERT INTO rooms(name,category) "
                           "VALUES($1,'standard') RETURNING id",
                           {"Тест " + suffix})
                      .value(0);
    string tariff = db.query("INSERT INTO tariffs(name,price_per_hour) "
                             "VALUES($1,120) RETURNING id",
                             {"Тест " + suffix})
                        .value(0);
    string computer =
        db.query("INSERT INTO computers(room_id,number,cpu,gpu,ram_gb) "
                 "SELECT $1::bigint,coalesce(max(number),0)+10000,'Test "
                 "CPU','Test GPU',16 FROM computers RETURNING id",
                 {room})
            .value(0);
    auto book = [&](const string &start, const string &end) {
      return db.query("INSERT INTO "
                      "sessions(client_id,computer_id,tariff_id,starts_at,ends_"
                      "at,hourly_rate) "
                      "VALUES($1::bigint,$2::bigint,$3::bigint,$4::timestamp,$"
                      "5::timestamp,120) RETURNING id,total_cost",
                      {client, computer, tariff, start, end});
    };
    auto session = book("2031-01-01 10:00", "2031-01-01 11:00");
    string sessionId = session.value(0);
    require(session.value(0, 1) == "120.00", "точная стоимость часа");
    expectFailure(db, "23P01",
                  [&] { book("2031-01-01 10:30", "2031-01-01 11:30"); });
    require(book("2031-01-01 11:00", "2031-01-01 12:00").rows() == 1,
            "соседние интервалы допустимы");
    expectFailure(db, "23514",
                  [&] { book("2031-01-01 15:00", "2031-01-01 14:00"); });
    expectFailure(db, "23514", [&] {
      db.query("INSERT INTO payments(session_id,amount,method) "
               "VALUES($1::bigint,120,'card')",
               {sessionId});
    });
    db.query("UPDATE sessions SET status='completed' WHERE id=$1::bigint",
             {sessionId});
    expectFailure(db, "23514", [&] {
      db.query("INSERT INTO payments(session_id,amount,method) "
               "VALUES($1::bigint,1,'card')",
               {sessionId});
    });
    db.query("INSERT INTO payments(session_id,amount,method) "
             "VALUES($1::bigint,120,'card')",
             {sessionId});
    expectFailure(db, "23505", [&] {
      db.query("INSERT INTO payments(session_id,amount,method) "
               "VALUES($1::bigint,120,'cash')",
               {sessionId});
    });
    expectFailure(db, "23503", [&] {
      db.query("DELETE FROM clients WHERE id=$1::bigint", {client});
    });
    expectFailure(db, "23514", [&] {
      db.query("UPDATE sessions SET status='cancelled' WHERE id=$1::bigint",
               {sessionId});
    });
    db.query("DELETE FROM payments WHERE session_id=$1::bigint", {sessionId});
    db.query("DELETE FROM sessions WHERE client_id=$1::bigint", {client});
    require(db.query("DELETE FROM clients WHERE id=$1::bigint RETURNING id",
                     {client})
                    .rows() == 1,
            "удаление клиента без истории");
    db.execute("ROLLBACK");
    cout << "SELF_TEST_OK — 10 запросов, CRUD, параметры, ограничения, "
            "интервалы и платежи.\n";
  } catch (...) {
    db.execute("ROLLBACK");
    throw;
  }
}
