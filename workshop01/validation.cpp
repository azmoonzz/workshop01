#include "validation.h"

bool InputValidator::isValidUsername(const string& username) {
    if (username.empty() || username.length() > 50) return false;
    // Only allow alphanumeric and some safe characters
    for (char c : username) {
        if (!isalnum(c) && c != '_' && c != '-') return false;
    }
    return true;
}

bool InputValidator::isStrongPassword(const string& password) {
    if (password.length() < 8) return false;
    bool hasUpper = false, hasLower = false, hasDigit = false;
    for (char c : password) {
        if (isupper(c)) hasUpper = true;
        if (islower(c)) hasLower = true;
        if (isdigit(c)) hasDigit = true;
    }
    return hasUpper && hasLower && hasDigit;
}

bool InputValidator::isValidPhone(const string& phone) {
    if (phone.empty() || phone.length() > 15) return false;
    for (char c : phone) {
        if (!isdigit(c) && c != '+' && c != '-' && c != ' ' && c != '(' && c != ')')
            return false;
    }
    return true;
}

bool InputValidator::isValidName(const string& name) {
    if (name.empty() || name.length() > 100) return false;
    for (char c : name) {
        if (!isalpha(c) && c != ' ' && c != '.' && c != '-' && c != '\'')
            return false;
    }
    return true;
}

string InputValidator::sanitizeInput(const string& input) {
    string sanitized = input;
    // Remove or escape potentially dangerous characters
    size_t pos = 0;
    while ((pos = sanitized.find_first_of(";\"'\\", pos)) != string::npos) {
        sanitized.replace(pos, 1, "");
    }
    return sanitized;
}

bool InputValidator::isValidRole(const string& role) {
    vector<string> validRoles = { "admin", "officer", "technical", "staff" };
    return find(validRoles.begin(), validRoles.end(), role) != validRoles.end();
}

bool InputValidator::isValidSeverity(int severity) {
    return severity >= 1 && severity <= 5;
}

void ErrorHandler::logError(const string& error) {
    // In real implementation, log to file
    cerr << "[ERROR] " << error << endl;
}

void ErrorHandler::showError(const string& message) {
    cout << "\nX " << message << "\n";
    pause();
}

bool ErrorHandler::handleSQLException(sql::SQLException& e, const string& context) {
    string errorMsg = context + ": " + e.what() + " (Error code: " + to_string(e.getErrorCode()) + ")";
    logError(errorMsg);
    showError("Database operation failed. Please try again.");
    return false;
}