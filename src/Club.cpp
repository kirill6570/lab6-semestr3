#include "Club.h"
#include <iostream>
#include <limits>

using namespace std;

namespace {
struct Report {
  string title, file;
  vector<string> prompts, defaults;
};
const vector<Report> reports = {
    {"Компьютеры и залы", "01_computers.sql", {}, {}},
    {"Свободные места на период",
     "02_available.sql",
     {"Начало (ГГГГ-ММ-ДД ЧЧ:ММ): ", "Конец (ГГГГ-ММ-ДД ЧЧ:ММ): "},
     {"2026-12-07 14:00", "2026-12-07 16:00"}},
    {"История клиента",
     "03_client_history.sql",
     {"Телефон (11 цифр): "},
     {"79000000001"}},
    {"Посещения и платежи клиентов", "04_client_totals.sql", {}, {}},
    {"Выручка по дням",
     "05_daily_revenue.sql",
     {"Первая дата (ГГГГ-ММ-ДД): ", "Последняя дата: ",
      "Минимальная выручка: "},
     {"2026-12-01", "2026-12-31", "0"}},
    {"Популярность компьютеров", "06_popular_computers.sql", {}, {}},
    {"Тарифы дороже среднего", "07_expensive_tariffs.sql", {}, {}},
    {"Неоплаченные завершённые сеансы", "08_unpaid_sessions.sql", {}, {}},
    {"Постоянные клиенты",
     "09_regular_clients.sql",
     {"Минимум посещений: "},
     {"1"}},
    {"Статистика залов", "10_room_statistics.sql", {}, {}}};

string input(const string &prompt) {
  cout << prompt;
  string value;
  if (!getline(cin, value))
    throw runtime_error("Ввод завершён");
  if (value.find_first_not_of(" \t\r") == string::npos)
    throw runtime_error("Пустой ввод");
  return value;
}
int integer(const string &prompt, int low, int high) {
  string text = input(prompt);
  size_t end = 0;
  long long value = stoll(text, &end);
  if (end != text.size() || value < low || value > high)
    throw runtime_error("Число вне диапазона");
  return int(value);
}
string id(const string &prompt) {
  return to_string(integer(prompt, 1, numeric_limits<int>::max()));
}

void queriesMenu(Database &db) {
  cout << "\n10 запросов к базе компьютерного клуба:\n";
  for (size_t i = 0; i < reports.size(); ++i)
    cout << i + 1 << " — " << reports[i].title << '\n';
  int number = integer("Номер запроса [1..10]: ", 1, 10);
  vector<string> parameters;
  for (const auto &prompt : reports[number - 1].prompts)
    parameters.push_back(input(prompt));
  runReport(db, number, parameters, false);
}

void tableCounts(Database &db) {
  printResult(
      db.query("SELECT 'clients' AS table_name,count(*) FROM clients UNION ALL "
               "SELECT 'rooms',count(*) FROM rooms UNION ALL "
               "SELECT 'computers',count(*) FROM computers UNION ALL "
               "SELECT 'tariffs',count(*) FROM tariffs UNION ALL "
               "SELECT 'sessions',count(*) FROM sessions UNION ALL "
               "SELECT 'payments',count(*) FROM payments"));
}
} // namespace

void initializeDatabase(Database &db) {
  db.execute(readFile("sql/schema.sql"));
  try {
    db.execute(readFile("sql/seed.sql"));
  } catch (...) {
    db.execute("ROLLBACK");
    throw;
  }
  cout << "База готова. Тестовые данные загружены.\n";
  tableCounts(db);
}

void runReport(Database &db, int number, const vector<string> &supplied,
               bool useDefaults) {
  if (number < 1 || number > int(reports.size()))
    throw runtime_error("Номер запроса: от 1 до 10");
  const auto &report = reports[number - 1];
  auto parameters = useDefaults ? report.defaults : supplied;
  if (parameters.size() != report.prompts.size())
    throw runtime_error("Неверное число параметров запроса");
  if (number == 2) {
    auto valid = db.query("SELECT $2::timestamp>$1::timestamp", parameters);
    if (valid.value(0) != "t")
      throw runtime_error("Конец периода должен быть позже начала");
  }
  if (number == 5) {
    auto valid = db.query("SELECT $2::date >= $1::date AND $3::numeric >= 0",
                          parameters);
    if (valid.value(0) != "t")
      throw runtime_error("Неверный период или отрицательный порог");
  }
  if (number == 9 &&
      db.query("SELECT $1::integer>0", parameters).value(0) != "t")
    throw runtime_error("Количество посещений должно быть положительным");
  cout << "\nЗапрос " << number << ". " << report.title << '\n';
  printResult(db.query(readFile("sql/queries/" + report.file), parameters));
}

void interactiveMenu(Database &db) {
  for (;;) {
    cout << "\nЛабораторная №6 — Компьютерный клуб, C++ и PostgreSQL\n"
         << "1 — 10 SQL-запросов\n2 — Добавить клиента\n3 — Изменить телефон "
            "клиента\n"
         << "4 — Удалить клиента без истории\n5 — Забронировать сеанс\n"
         << "6 — Завершить сеанс\n7 — Оплатить сеанс\n8 — Отменить бронь\n"
         << "9 — Количество записей в таблицах\n0 — Выход\n";
    if (cin.eof())
      return;
    try {
      int action = integer("Выбор: ", Exit, ShowTables);
      switch (action) {
      case Exit:
        return;
      case Reports:
        queriesMenu(db);
        break;
      case AddClient: {
        string name = input("ФИО: "), phone = input("Телефон (11 цифр): ");
        printResult(db.query("INSERT INTO clients(full_name,phone) "
                             "VALUES($1,$2) RETURNING id,full_name,phone",
                             {name, phone}));
        break;
      }
      case UpdatePhone: {
        string client = id("ID клиента: "), phone = input("Новый телефон: ");
        printResult(db.query("UPDATE clients SET phone=$2 WHERE id=$1::bigint "
                             "RETURNING id,full_name,phone",
                             {client, phone}));
        break;
      }
      case DeleteClient: {
        string client = id("ID клиента без сеансов: ");
        printResult(db.query(
            "DELETE FROM clients WHERE id=$1::bigint RETURNING id,full_name",
            {client}));
        break;
      }
      case BookSession: {
        string client = id("ID клиента: "), computer = id("ID компьютера: "),
               tariff = id("ID тарифа: ");
        string start = input("Начало (ГГГГ-ММ-ДД ЧЧ:ММ): "),
               end = input("Конец: ");
        printResult(db.query("INSERT INTO "
                             "sessions(client_id,computer_id,tariff_id,starts_"
                             "at,ends_at,hourly_rate) "
                             "SELECT "
                             "$1::bigint,$2::bigint,id,$4::timestamp,$5::"
                             "timestamp,price_per_hour "
                             "FROM tariffs WHERE id=$3::bigint RETURNING "
                             "id,starts_at,ends_at,total_cost,status",
                             {client, computer, tariff, start, end}));
        break;
      }
      case CompleteSession: {
        string session = id("ID сеанса: ");
        printResult(db.query(
            "UPDATE sessions SET status='completed' WHERE id=$1::bigint AND "
            "status='reserved' RETURNING id,status,total_cost",
            {session}));
        break;
      }
      case PaySession: {
        string session = id("ID завершённого сеанса: ");
        string method = input("Способ оплаты (cash или card): ");
        printResult(db.query(
            "INSERT INTO payments(session_id,amount,method) "
            "SELECT id,total_cost,$2 FROM sessions WHERE id=$1::bigint "
            "RETURNING id,session_id,amount,method",
            {session, method}));
        break;
      }
      case CancelSession: {
        string session = id("ID брони: ");
        printResult(
            db.query("UPDATE sessions SET status='cancelled' WHERE "
                     "id=$1::bigint AND status='reserved' RETURNING id,status",
                     {session}));
        break;
      }
      case ShowTables:
        tableCounts(db);
        break;
      }
    } catch (const exception &error) {
      cerr << "Ошибка: " << error.what() << '\n';
      if (cin.eof())
        return;
    }
  }
}
