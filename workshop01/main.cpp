#include "cirms.h"
#include "database.h"
#include "user.h"
#include "threats.h"
#include "incidents.h"
#include "reports.h"
#include "audit.h"
#include "utils.h"

// Application Constants
const string DB_HOST = "tcp://127.0.0.1:3306";
const string DB_USER = "root";
const string DB_PASS = ""; 
const string DB_NAME = "cirms01";
const vector<string> VALID_ROLES = { "admin", "officer", "technical", "staff" };
const vector<string> INCIDENT_STATUSES = { "reported", "investigating", "resolved", "closed" };
const int MAX_USERNAME_LENGTH = 50;
const int MAX_NAME_LENGTH = 100;
const int MAX_PHONE_LENGTH = 15;
const int MIN_PASSWORD_LENGTH = 8;

int main() {
    DB db;
    User user;
    while (true) {
        // Login Screen with Register option
        clearScreen();
        cout << "===== Cyber Incident Report Management System =====\n";
        cout << "1. Login\n2. Register \n0. Exit\nChoice: ";
        int entryChoice; cin >> entryChoice;
        if (entryChoice == 2) {
            registerStaff(db);
            continue;
        }
        else if (entryChoice == 0) {
            cout << "Goodbye.\n";
            return 0;
        }
        else if (entryChoice != 1) {
            continue;
        }

        // Perform login
        user = login(db);
        if (user.id == -2) continue; // user chose to go back
        if (user.id == -1) continue;

        int choice;
        do {
            clearScreen();
            cout << "===== MAIN MENU (" << user.role << ") =====\n";

            // Build menu and track options
            vector<string> menuOptions;

            if (user.role == "admin") {
                menuOptions.push_back("User Management");
            }

            if (user.role != "staff") { 
                menuOptions.push_back("Threat Management"); }

            menuOptions.push_back("Incident Management");

            if (user.role == "admin" || user.role == "officer") {
                menuOptions.push_back("Reports");
            }

            if (user.role == "admin") {
                menuOptions.push_back("View Activity Logs");
            }

            // Display menu
            for (int i = 0; i < menuOptions.size(); i++) {
                cout << (i + 1) << ". " << menuOptions[i] << "\n";
            }
            cout << "0. Logout\nChoice: ";
            cin >> choice;

            // Handle menu choice
            if (choice == 0) break;

            int optionIndex = choice - 1;
            if (optionIndex < 0 || optionIndex >= menuOptions.size()) {
                cout << "Invalid choice.\n";
                pause();
                continue;
            }

            string selectedOption = menuOptions[optionIndex];

            if (selectedOption == "User Management") {
                userMenu(db);
            }
            else if (selectedOption == "Threat Management") {
                threatMenu(db);
            }
            else if (selectedOption == "Incident Management") {
                incidentsMenu(db, user);
            }
            else if (selectedOption == "Reports") {
                reportMenu(db);
            }
            else if (selectedOption == "View Activity Logs") {
                viewAuditLogs(db);
            }
            else {
                cout << "Invalid or access denied.\n";
                pause();
            }

        } while (choice != 0);
    }
    return 0;
}