#include "Club.h"
#include <iostream>

using namespace std;

int main(int argc, char **argv) {
  try {
    Database db;
    if (argc == 1) {
      interactiveMenu(db);
      return 0;
    }
    string command = argv[1];
    if (command == "--init-demo" && argc == 2)
      initializeDemo(db);
    else if (command == "--self-test" && argc == 2)
      selfTest(db);
    else if (command == "--demo" && argc == 2)
      for (int number = 1; number <= 10; ++number)
        runReport(db, number, {}, true);
    else if (command == "--query" && argc >= 3) {
      size_t end = 0;
      int number = stoi(argv[2], &end);
      if (end != string(argv[2]).size())
        throw runtime_error("Неверный номер запроса");
      vector<string> parameters;
      for (int i = 3; i < argc; ++i)
        parameters.emplace_back(argv[i]);
      runReport(db, number, parameters, false);
    } else
      throw runtime_error(
          "Команды: --init-demo, --self-test, --demo, --query N [параметры]");
  } catch (const exception &error) {
    cerr << "Ошибка: " << error.what() << '\n';
    return 1;
  }
}
