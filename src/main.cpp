#include "Club.h"
#include <iostream>

using namespace std;

int main(int argc, char **argv) {
    try {
        Database db;
        if (argc == 1) {
            interactiveMenu(db);
        } else if (argc == 2 && string(argv[1]) == "--init") {
            initializeDatabase(db);
        } else if (argc == 2 && string(argv[1]) == "--self-test") {
            selfTest(db);
        } else {
            throw runtime_error("Для обычного запуска используй bash run.sh");
        }
    } catch (const exception &error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
