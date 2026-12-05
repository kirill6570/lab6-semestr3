#pragma once
#include "Database.h"

using namespace std;

enum MenuAction {
  Exit = 0,
  Reports,
  AddClient,
  UpdatePhone,
  DeleteClient,
  BookSession,
  CompleteSession,
  PaySession,
  CancelSession,
  ShowTables
};

void initializeDatabase(Database &db);
void runReport(Database &db, int number, const vector<string> &parameters,
               bool useDefaults);
void interactiveMenu(Database &db);
void selfTest(Database &db);
