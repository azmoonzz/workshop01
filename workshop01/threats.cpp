#include "threats.h"
#include <string>
#include <cctype>
#include <algorithm>

// Helper function to check if threat exists
bool threatExists(DB& db, int threat_id) {
    try {
        auto s = db.prepare("SELECT threat_id FROM threats WHERE threat_id = ?");
        s->setInt(1, threat_id);
        unique_ptr<sql::ResultSet> rs(s->executeQuery());
        return rs->next();
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Check threat existence");
        return false;
    }
}

// New Helper function to show specific threat details
void showThreatDetails(DB& db, int id) {
    try {
        auto stmt = db.prepare("SELECT name, description, solution FROM threats WHERE threat_id = ?");
        stmt->setInt(1, id);
        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        if (rs->next()) {
            string name = rs->getString("name");
            string desc = rs->getString("description");
            string sol = rs->getString("solution");

            if (sol.empty()) sol = "No specific guidelines provided for this threat yet.";

            clearScreen();
            cout << string(60, '=') << "\n";
            cout << "THREAT DETAILS: " << name << " (ID: " << id << ")\n";
            cout << string(60, '=') << "\n\n";

            cout << "--- DESCRIPTION ---\n";
            cout << desc << "\n\n";

            cout << "--- RECOMMENDED SOLUTION / GUIDELINES ---\n";
            cout << sol << "\n";
            cout << string(60, '-') << "\n";

            logAction(db, 1, "View Guidelines", "Viewed solution for: " + name);
        }
        else {
            cout << "\n[!] Error: Threat ID " << id << " not found.\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "View Threat Details");
    }
    pause(); // Wait for user to read before returning to list
}

void threatMenu(DB& db) {
    int choice;
    do {
        clearScreen();
        cout << "===== THREAT MANAGEMENT =====\n";
        cout << "1. List Threats & Solutions\n"; // Renamed
        cout << "2. Add Threat\n";
        cout << "3. Update Threat\n";
        cout << "4. Delete Threat\n";
        cout << "5. Search Threat\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        cin >> choice;

        if (choice == 0) return;

        // --- OPTION 1: LIST THREATS + VIEW SOLUTIONS ---
        else if (choice == 1) {
            int currentPage = 1;
            const int pageSize = 15;
            string input; // We use string to capture both 'n' and numbers

            do {
                clearScreen();
                cout << "===== THREAT LIST (Page " << currentPage << ") =====\n";

                // 1. Get total count
                auto countStmt = db.prepare("SELECT COUNT(*) AS total FROM threats");
                unique_ptr<sql::ResultSet> countRs(countStmt->executeQuery());
                int totalThreats = 0;
                if (countRs->next()) totalThreats = countRs->getInt("total");

                if (totalThreats == 0) {
                    cout << "No threats found.\n";
                    pause();
                    break;
                }

                PageInfo pageInfo = Paginator::calculatePageInfo(totalThreats, currentPage, pageSize);

                // 2. Fetch Page
                auto s = db.prepare(
                    "SELECT threat_id, name, description FROM threats ORDER BY threat_id ASC LIMIT ? OFFSET ?"
                );
                s->setInt(1, pageSize);
                s->setInt(2, (currentPage - 1) * pageSize);
                unique_ptr<sql::ResultSet> rs(s->executeQuery());

                cout << left << setw(6) << "ID" << setw(25) << "Threat Name" << "Description\n";
                cout << string(85, '-') << "\n";

                while (rs->next()) {
                    string desc = rs->getString("description");
                    if (desc.length() > 80) desc = desc.substr(0, 77) + "...";

                    cout << left << setw(6) << rs->getInt("threat_id")
                        << setw(25) << rs->getString("name")
                        << desc << "\n";
                }

                cout << "\n";
                Paginator::displayPageNavigation(pageInfo);

                // 3. Combined Prompt
                cout << "--------------------------------------------------------\n";
                cout << "[?] Enter Threat ID to view Solution/Guidelines\n";
                cout << "[?] OR Enter Navigation (N=Next, P=Prev, 0=Back): ";
                cin >> input;

                // 4. Logic to handle mixed input
                bool isNumber = !input.empty() && all_of(input.begin(), input.end(), ::isdigit);

                if (isNumber && input != "0") {
                    // User entered a Threat ID
                    int id = stoi(input);
                    showThreatDetails(db, id);
                    // Loop continues, so it re-draws the list after viewing details
                }
                else {
                    // User entered navigation command
                    char cmd = tolower(input[0]);
                    if (input == "0") break;
                    else if (cmd == 'n' && pageInfo.hasNext) currentPage++;
                    else if (cmd == 'p' && pageInfo.hasPrev) currentPage--;
                    else if (cmd != 'n' && cmd != 'p') {
                        cout << "Invalid input.\n";
                        pause();
                    }
                }

            } while (true);
        }

        else if (choice == 2) {
            // ... (Same Add Logic as before) ...
            string n, d, sol;
            cout << "Name: "; cin.ignore(); getline(cin, n);
            if (n.empty()) { cout << "Error: Empty name.\n"; pause(); continue; }

            cout << "Description: "; getline(cin, d);
            cout << "Solution/Guidelines:\n> "; getline(cin, sol);

            try {
                auto s = db.prepare("INSERT INTO threats(name, description, solution) VALUES(?, ?, ?)");
                s->setString(1, n);
                s->setString(2, d);
                s->setString(3, sol);
                s->execute();
                cout << "Threat added successfully.\n";
                logAction(db, 1, "Add Threat", "Threat: " + n);
            }
            catch (sql::SQLException& e) { ErrorHandler::handleSQLException(e, "Add Threat"); }
            pause();
        }

        else if (choice == 3) {
            // ... (Same Update Logic as before) ...
            cout << "\n--- Update Threat ---\n";
            // Simple list for selection
            {
                auto list = db.prepare("SELECT threat_id, name FROM threats ORDER BY threat_id ASC");
                unique_ptr<sql::ResultSet> rs(list->executeQuery());
                while (rs->next()) cout << rs->getInt("threat_id") << ". " << rs->getString("name") << endl;
            }

            cout << "\nEnter Threat ID (0=back): ";
            int id; cin >> id;
            if (id == 0) continue;

            if (!threatExists(db, id)) { cout << "Invalid ID.\n"; pause(); continue; }

            string n, d, sol;
            cin.ignore();
            cout << "New Name (leave blank to keep): "; getline(cin, n);
            cout << "New Description (leave blank to keep): "; getline(cin, d);
            cout << "New Solution (leave blank to keep): "; getline(cin, sol);

            string query = "UPDATE threats SET ";
            bool first = true;
            if (!n.empty()) { query += "name=?"; first = false; }
            if (!d.empty()) { if (!first) query += ", "; query += "description=?"; first = false; }
            if (!sol.empty()) { if (!first) query += ", "; query += "solution=?"; first = false; }

            if (first) { cout << "No changes.\n"; pause(); continue; }

            query += " WHERE threat_id=?";
            try {
                auto s = db.prepare(query);
                int idx = 1;
                if (!n.empty()) s->setString(idx++, n);
                if (!d.empty()) s->setString(idx++, d);
                if (!sol.empty()) s->setString(idx++, sol);
                s->setInt(idx, id);
                s->execute();
                cout << "Updated successfully.\n";
                logAction(db, 1, "Update Threat", "ID: " + to_string(id));
            }
            catch (sql::SQLException& e) { ErrorHandler::handleSQLException(e, "Update Threat"); }
            pause();
        }

        else if (choice == 4) {
            cout << "\n--- Delete Threat ---\n";
            // List for easy selection
            {
                auto list = db.prepare("SELECT threat_id, name FROM threats ORDER BY threat_id ASC");
                unique_ptr<sql::ResultSet> rs(list->executeQuery());
                while (rs->next()) cout << rs->getInt("threat_id") << ". " << rs->getString("name") << endl;
            }

            cout << "\nEnter ID to delete (0=back): ";
            int id;
            if (!(cin >> id)) { // Handle non-integer input gracefully
                cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n');
                continue;
            }
            if (id == 0) continue;

            // 1. First, fetch the name to confirm existence AND show the user what they are deleting
            string threatName = "";
            bool exists = false;
            try {
                auto check = db.prepare("SELECT name FROM threats WHERE threat_id=?");
                check->setInt(1, id);
                unique_ptr<sql::ResultSet> rs(check->executeQuery());
                if (rs->next()) {
                    threatName = rs->getString("name");
                    exists = true;
                }
            }
            catch (sql::SQLException& e) { ErrorHandler::handleSQLException(e, "Check Threat"); }

            if (!exists) {
                cout << "\n[!] Error: Threat ID " << id << " does not exist.\n";
                pause();
                continue;
            }

            // 2. Ask for confirmation
            cout << "\n[WARNING] You are about to delete: " << threatName << "\n";
            cout << "Are you sure you want to delete? (y/n): ";
            char confirm;
            cin >> confirm;

            if (tolower(confirm) == 'y') {
                try {
                    auto s = db.prepare("DELETE FROM threats WHERE threat_id=?");
                    s->setInt(1, id);
                    s->execute();
                    cout << "\n[SUCCESS] Threat '" << threatName << "' has been deleted.\n";
                    logAction(db, 1, "Delete Threat", "Deleted: " + threatName);
                }
                catch (sql::SQLException& e) { ErrorHandler::handleSQLException(e, "Delete Threat"); }
            }
            else {
                cout << "\n[CANCELLED] Deletion cancelled.\n";
            }
            pause();
            }

        else if (choice == 5) {
            // ... (Same Search Logic) ...
            string k; cout << "Keyword: "; cin.ignore(); getline(cin, k);
            if (k == "0") continue;
            auto s = db.prepare("SELECT * FROM threats WHERE name LIKE ? ORDER BY threat_id ASC");
            s->setString(1, "%" + k + "%");
            unique_ptr<sql::ResultSet> rs(s->executeQuery());
            cout << "\n--- Results ---\n";
            while (rs->next()) cout << rs->getInt("threat_id") << ". " << rs->getString("name") << " - " << rs->getString("description") << endl;
            pause();
        }

    } while (choice != 0);
}