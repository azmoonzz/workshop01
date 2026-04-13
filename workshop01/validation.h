#ifndef VALIDATION_H
#define VALIDATION_H

#include "cirms.h"

class InputValidator {
public:
    static bool isValidUsername(const string& username);
    static bool isStrongPassword(const string& password);
    static bool isValidPhone(const string& phone);
    static bool isValidName(const string& name);
    static string sanitizeInput(const string& input);
    static bool isValidRole(const string& role);
    static bool isValidSeverity(int severity);
};

class ErrorHandler {
public:
    static void logError(const string& error);
    static void showError(const string& message);
    static bool handleSQLException(sql::SQLException& e, const string& context);
};

#endif