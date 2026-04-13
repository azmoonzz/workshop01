#include "database.h"
#include "validation.h"

DB::DB() {
    try {
        driver = sql::mysql::get_mysql_driver_instance();
        conn.reset(driver->connect(DB_HOST, DB_USER, DB_PASS));
        conn->setSchema(DB_NAME);
        cout << " Database connected successfully\n";
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Database connection failed");
        throw runtime_error("Database connection failed");
    }
}

unique_ptr<sql::PreparedStatement> DB::prepare(const string& query) {
    try {
        return unique_ptr<sql::PreparedStatement>(conn->prepareStatement(query));
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Query preparation failed");
        return nullptr;
    }
}

bool DB::executeWithLog(unique_ptr<sql::PreparedStatement> stmt, const string& action) {
    try {
        stmt->execute();
        return true;
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, action);
        return false;
    }
}