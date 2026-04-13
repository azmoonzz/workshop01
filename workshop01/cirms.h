#ifndef CIRMS_H
#define CIRMS_H

#include <iostream>
#include <iomanip>
#include <string>
#include <memory>
#include <map>
#include <algorithm>
#include <sstream>
#include <vector>
#include <cctype>
#include <ctime>
#include <fstream>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/resultset_metadata.h>
#include "mysql_driver.h"
#include "mysql_connection.h"

using namespace std;

// Forward declarations
void pause();
void clearScreen();
string getHiddenPassword();

// Application Constants
extern const string DB_HOST;
extern const string DB_USER;
extern const string DB_PASS;
extern const string DB_NAME;
extern const vector<string> VALID_ROLES;
extern const vector<string> INCIDENT_STATUSES;
extern const int MAX_USERNAME_LENGTH;
extern const int MAX_NAME_LENGTH;
extern const int MAX_PHONE_LENGTH;
extern const int MIN_PASSWORD_LENGTH;

#endif