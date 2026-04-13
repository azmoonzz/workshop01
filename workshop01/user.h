#ifndef USER_H
#define USER_H

#include "cirms.h"
#include "database.h"
#include "validation.h"
#include "pagination.h"

struct User {
    int id;
    string username;
    string role;
    string employee_id;
};

// Function declarations
void registerStaff(DB& db);
User login(DB& db);
void userMenu(DB& db);
string formatEmployeeId(int id);
void logAction(DB& db, int userId, const string& action, const string& detail);

#endif