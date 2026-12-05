#pragma once
#include <libpq-fe.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

class DatabaseError : public runtime_error {
public:
  string state;
  DatabaseError(const string &message, const string &code)
      : runtime_error(message), state(code) {}
};

class Result {
  unique_ptr<PGresult, decltype(&PQclear)> result;

public:
  explicit Result(PGresult *value) : result(value, PQclear) {}
  int rows() const { return PQntuples(result.get()); }
  int columns() const { return PQnfields(result.get()); }
  string column(int index) const { return PQfname(result.get(), index); }
  string value(int row, int column = 0) const {
    return PQgetisnull(result.get(), row, column)
               ? "NULL"
               : PQgetvalue(result.get(), row, column);
  }
};

class Database {
  unique_ptr<PGconn, decltype(&PQfinish)> connection;
  Result checked(PGresult *raw);

public:
  Database();
  Result execute(const string &sql);
  Result query(const string &sql, const vector<string> &parameters = {});
};

string readFile(const string &path);
void printResult(const Result &result);
