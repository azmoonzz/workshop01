#ifndef DATABASE_H
#define DATABASE_H

#include "cirms.h"

class DB {
public:
    DB();
    unique_ptr<sql::PreparedStatement> prepare(const string& query);
    bool executeWithLog(unique_ptr<sql::PreparedStatement> stmt, const string& action);

private:
    sql::Driver* driver;
    unique_ptr<sql::Connection> conn;
};

#endif