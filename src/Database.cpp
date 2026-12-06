#include "Database.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

Database::Database()
    : connection(
          PQconnectdb("connect_timeout=5 application_name=lab6_computer_club"),
          PQfinish) {
  if (!connection || PQstatus(connection.get()) != CONNECTION_OK)
    throw runtime_error(
        "Не удалось подключиться к PostgreSQL. Запусти bash setup.sh.\n" +
        string(connection ? PQerrorMessage(connection.get()) : "Нет памяти"));
  if (PQsetClientEncoding(connection.get(), "UTF8") != 0)
    throw runtime_error("Не удалось установить UTF-8");
}

Result Database::checked(PGresult *raw) {
  if (!raw)
    throw runtime_error(PQerrorMessage(connection.get()));
  auto status = PQresultStatus(raw);
  if (status != PGRES_TUPLES_OK && status != PGRES_COMMAND_OK) {
    const char *code = PQresultErrorField(raw, PG_DIAG_SQLSTATE);
    string state = code ? code : "";
    string message = PQresultErrorMessage(raw);
    PQclear(raw);
    throw DatabaseError(message, state);
  }
  return Result(raw);
}

Result Database::execute(const string &sql) {
  return checked(PQexec(connection.get(), sql.c_str()));
}

Result Database::query(const string &sql, const vector<string> &parameters) {
  vector<const char *> values;
  for (const auto &parameter : parameters)
    values.push_back(parameter.c_str());
  // Значения передаются отдельно от SQL, включая кавычки и текст пользователя.
  return checked(PQexecParams(connection.get(), sql.c_str(), int(values.size()),
                              nullptr, values.data(), nullptr, nullptr, 0));
}

string readFile(const string &path) {
  ifstream input(path);
  if (!input)
    throw runtime_error("Не удалось открыть " + path +
                        ". Запускай из папки проекта.");
  ostringstream contents;
  contents << input.rdbuf();
  return contents.str();
}

namespace {
size_t textWidth(const string &text) {
  size_t width = 0;
  // В UTF-8 русская буква занимает несколько байт, но одну позицию.
  for (unsigned char symbol : text)
    if ((symbol & 0xC0) != 0x80)
      ++width;
  return width;
}
} // namespace

void printResult(const Result &result) {
  vector<size_t> widths(result.columns());
  for (int column = 0; column < result.columns(); ++column) {
    widths[column] = textWidth(result.column(column));
    for (int row = 0; row < result.rows(); ++row)
      widths[column] = max(widths[column], textWidth(result.value(row, column)));
  }
  auto printCell = [&](const string &text, int column) {
    if (column)
      cout << " | ";
    cout << text << string(widths[column] - textWidth(text), ' ');
  };
  cout << '\n';
  for (int column = 0; column < result.columns(); ++column)
    printCell(result.column(column), column);
  cout << '\n';
  for (int column = 0; column < result.columns(); ++column) {
    if (column)
      cout << "-+-";
    cout << string(widths[column], '-');
  }
  cout << '\n';
  for (int row = 0; row < result.rows(); ++row) {
    for (int column = 0; column < result.columns(); ++column)
      printCell(result.value(row, column), column);
    cout << '\n';
  }
  cout << "Строк: " << result.rows() << '\n';
}
