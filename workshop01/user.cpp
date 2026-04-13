#include "user.h"

string formatEmployeeId(int id) {
    ostringstream ss;
    ss << "EMP" << setw(3) << setfill('0') << (id - 1);
    return ss.str();
}

void logAction(DB& db, int userId, const string& action, const string& detail) {
    try {
        auto stmt = db.prepare("INSERT INTO audit_logs(user_id, action, detail) VALUES (?, ?, ?)");
        stmt->setInt(1, userId);
        stmt->setString(2, action);
        stmt->setString(3, detail);
        stmt->execute();
    }
    catch (sql::SQLException& e) {
        cerr << "Audit log error: " << e.what() << endl;
    }
}

void registerStaff(DB& db) {
    clearScreen();
    cout << "===== STAFF REGISTER =====\n";
    cout << "Enter 0 at any prompt to go back.\n\n";

    string username, password, full_name, address, phone;

    // Username validation
    while (true) {
        cout << "Username: ";
        cin >> username;
        if (username == "0") return;

        if (!InputValidator::isValidUsername(username)) {
            ErrorHandler::showError("Invalid username. Use only letters, numbers, underscore, and hyphen (max 50 chars).");
            continue;
        }

        // Check if username exists
        auto checkStmt = db.prepare("SELECT COUNT(*) as count FROM users WHERE username = ?");
        checkStmt->setString(1, username);
        unique_ptr<sql::ResultSet> rs(checkStmt->executeQuery());
        if (rs->next() && rs->getInt("count") > 0) {
            ErrorHandler::showError("Username already exists. Please choose another.");
            continue;
        }
        break;
    }

    // Password validation
    while (true) {
        cout << "Password: ";
        password = getHiddenPassword();
        if (password == "0") return;

        if (!InputValidator::isStrongPassword(password)) {
            ErrorHandler::showError("Weak password. Must be at least 8 characters with uppercase, lowercase, and numbers.");
            continue;
        }
        break;
    }

    // Full name validation
    while (true) {
        cout << "Full name: ";
        cin.ignore();
        getline(cin, full_name);
        if (full_name == "0") return;

        full_name = InputValidator::sanitizeInput(full_name);
        if (!InputValidator::isValidName(full_name)) {
            ErrorHandler::showError("Invalid name. Use only letters, spaces, and basic punctuation.");
            continue;
        }
        break;
    }

    cout << "Email Address: ";
    getline(cin, address);
    if (address == "0") return;
    address = InputValidator::sanitizeInput(address);

    // Phone validation
    while (true) {
        cout << "Phone: ";
        getline(cin, phone);
        if (phone == "0") return;

        if (!InputValidator::isValidPhone(phone)) {
            ErrorHandler::showError("Invalid phone number format.");
            continue;
        }
        break;
    }

    try {
        // Insert with default role = staff (matches your SQL enum)
        auto ins = db.prepare("INSERT INTO users(username, password_hash, full_name, address, phone, role) VALUES(?, SHA2(?,256), ?, ?, ?, 'staff')");
        ins->setString(1, username);
        ins->setString(2, password);
        ins->setString(3, full_name);
        ins->setString(4, address);
        ins->setString(5, phone);

        if (db.executeWithLog(move(ins), "Register Staff")) {
            // Get new user_id and update employee_id
            auto last = db.prepare("SELECT LAST_INSERT_ID() AS id");
            unique_ptr<sql::ResultSet> lr(last->executeQuery());
            int newId = -1;
            if (lr->next()) newId = lr->getInt("id");

            if (newId != -1) {
                string emp = formatEmployeeId(newId);
                auto upd = db.prepare("UPDATE users SET employee_id=? WHERE user_id=?");
                upd->setString(1, emp);
                upd->setInt(2, newId);

                if (db.executeWithLog(move(upd), "Update Employee ID")) {
                    cout << "\n Registration successful. Your Employee ID: " << emp << "\n";
                    logAction(db, newId, "Register Staff", "Staff registered username: " + username + " employee_id: " + emp);
                }
            }
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Staff registration");
    }
    catch (const exception& e) {
        ErrorHandler::showError("Registration failed: " + string(e.what()));
    }

    pause();
}

User login(DB& db) {
    clearScreen();
    cout << "===== CIRMS LOGIN =====\n";
    cout << "Enter 0 at any prompt to go back.\n\n";

    string username, password;
    cout << "Username: ";
    cin >> username;
    if (username == "0") return { -2, "", "", "" };

    cout << "Password: ";
    password = getHiddenPassword();
    if (password == "0") return { -2, "", "", "" };

    try {
        auto stmt = db.prepare("SELECT user_id, username, role, employee_id FROM users WHERE username=? AND password_hash=SHA2(?,256)");
        stmt->setString(1, username);
        stmt->setString(2, password);
        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());
        if (rs->next()) {
            cout << "\n Login successful. Welcome, " << rs->getString("username") << " (" << rs->getString("role") << ")\n";
            pause();
            return {
                rs->getInt("user_id"),
                rs->getString("username"),
                rs->getString("role"),
                rs->getString("employee_id")
            };
        }
        else {
            // Enhanced login failure message with tips
            cout << "\n LOGIN FAILED - INCORRECT CREDENTIALS\n";
            cout << "[!] The username or password you entered is incorrect.\n\n";

            cout << "[i] Remember:\n";
            cout << "[*] TIP: Username is case-sensitive\n";
            cout << "[*] TIP: Password is case-sensitive\n";
            cout << "[*] TIP: Check for typos in username/password\n\n";

            cout << "[i] Troubleshooting:\n";
            cout << "[*] TIP: Contact admin if you forgot your password\n";
            cout << "[*] TIP: New staff? Register first using 'Register (Staff)' option\n";

            pause();
            return { -1, "", "", "" };
        }
    }
    catch (sql::SQLException& e) {
        // Enhanced database error message
        cout << "\n LOGIN FAILED - SYSTEM ERROR\n";
        cout << "[!] Database connection issue. Please try again.\n\n";

        cout << "[i] Troubleshooting:\n";
        cout << "[*] TIP: Check if database server is running\n";
        cout << "[*] TIP: Contact system administrator\n";

        pause();
        return { -1, "", "", "" };
    }
}

// ---------- USER MANAGEMENT ----------
void userMenu(DB& db) {
    int choice;
    do {
        clearScreen();
        cout << "===== USER MANAGEMENT =====\n";
        cout << "1. View Users\n";
        cout << "2. Add User\n";
        cout << "3. Update User\n";
        cout << "4. Delete User\n";
        cout << "5. Search User\n";
        cout << "0. Back\n";
        cout << "Choice: ";
        cin >> choice;

        if (choice == 0) return;  // go back 

        else if (choice == 1) {
            int currentPage = 1;
            char navChoice;

            do {
                clearScreen();
                cout << "===== USER LIST (Page " << currentPage << ") =====\n";
                cout << "Enter '0' to go back to main menu\n\n";

                // Get total count
                auto countStmt = db.prepare("SELECT COUNT(*) as total FROM users");
                unique_ptr<sql::ResultSet> countRs(countStmt->executeQuery());
                int totalUsers = 0;
                if (countRs->next()) totalUsers = countRs->getInt("total");

                if (totalUsers == 0) {
                    cout << "No users found.\n";
                    pause();
                    break;
                }

                PageInfo pageInfo = Paginator::calculatePageInfo(totalUsers, currentPage);

                // Get paginated users - ADD employee_id to SELECT
                auto stmt = db.prepare(
                    "SELECT employee_id, username, full_name, role, phone, address "
                    "FROM users ORDER BY user_id LIMIT ? OFFSET ?"
                );
                stmt->setInt(1, Paginator::DEFAULT_PAGE_SIZE);
                stmt->setInt(2, (currentPage - 1) * Paginator::DEFAULT_PAGE_SIZE);

                unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

                // Display table with employee_id column
                cout << "\n";
                cout << left << setw(10) << "EMP ID"
                    << setw(12) << "Username"
                    << setw(12) << "Role"
                    << setw(15) << "Phone"
                    << setw(25) << "Name"
                    << "Email Address\n";
                cout << string(120, '-') << "\n";  // Increase string length

                int recordCount = 0;
                while (rs->next()) {
                    string address = rs->getString("address");
                    // Truncate address if too long for display
                    if (address.length() > 30) {
                        address = address.substr(0, 27) + "...";
                    }

                    // Handle employee_id display
                    string empId = rs->getString("employee_id");
                    if (empId.empty() || empId == "NULL") {
                        empId = "SYS001";  // Show SYS001 for admin
                    }

                    cout << left << setw(10) << empId
                        << setw(12) << rs->getString("username")
                        << setw(12) << rs->getString("role")
                        << setw(15) << rs->getString("phone")
                        << setw(25) << (rs->getString("full_name").length() > 24 ?
                            rs->getString("full_name").substr(0, 22) + ".." :
                            rs->getString("full_name"))
                        << address << "\n";
                    recordCount++;
                }

                cout << "\nTotal Users: " << totalUsers << "\n";

                // Show page navigation
                Paginator::displayPageNavigation(pageInfo);
                cout << "Choice (P=Previous, N=Next, 0=Main Menu): ";
                cin >> navChoice;
                navChoice = tolower(navChoice);

                if (navChoice == 'n' && pageInfo.hasNext) {
                    currentPage++;
                }
                else if (navChoice == 'p' && pageInfo.hasPrev) {
                    currentPage--;
                }
                else if (navChoice == 'b' || navChoice == '0') {
                    break;
                }
                else if (navChoice != 'n' && navChoice != 'p') {
                    cout << "Invalid choice. Please try again.\n";
                    pause();
                }

            } while (navChoice == 'n' || navChoice == 'p');
        }

        else if (choice == 2) {
            //  Add new user with validation
            string username, password, full_name, address, phone, role;

            // Username validation
            while (true) {
                cout << "Username: ";
                cin >> username;
                if (username == "0") continue;

                if (!InputValidator::isValidUsername(username)) {
                    ErrorHandler::showError("Invalid username. Use only letters, numbers, underscore, and hyphen (max 50 chars).");
                    continue;
                }

                // Check if username exists
                auto checkStmt = db.prepare("SELECT COUNT(*) as count FROM users WHERE username = ?");
                checkStmt->setString(1, username);
                unique_ptr<sql::ResultSet> rs(checkStmt->executeQuery());
                if (rs->next() && rs->getInt("count") > 0) {
                    ErrorHandler::showError("Username already exists. Please choose another.");
                    continue;
                }
                break;
            }

            // Password validation
            while (true) {
                cout << "Password: ";
                password = getHiddenPassword();
                if (password == "0") continue;

                if (!InputValidator::isStrongPassword(password)) {
                    ErrorHandler::showError("Weak password. Must be at least 8 characters with uppercase, lowercase, and numbers.");
                    continue;
                }
                break;
            }

            // Full name validation
            while (true) {
                cout << "Full name: ";
                cin.ignore();
                getline(cin, full_name);
                if (full_name == "0") continue;

                full_name = InputValidator::sanitizeInput(full_name);
                if (!InputValidator::isValidName(full_name)) {
                    ErrorHandler::showError("Invalid name. Use only letters, spaces, and basic punctuation.");
                    continue;
                }
                break;
            }

            // Email Address
            cout << "Email Address: ";
            getline(cin, address);
            if (address == "0") continue;
            address = InputValidator::sanitizeInput(address);

            // Phone validation
            while (true) {
                cout << "Phone: ";
                getline(cin, phone);
                if (phone == "0") continue;

                if (!InputValidator::isValidPhone(phone)) {
                    ErrorHandler::showError("Invalid phone number format.");
                    continue;
                }
                break;
            }

            // Role validation - matches your SQL enum
            while (true) {
                cout << "Role (admin/officer/technical/staff): ";
                cin >> role;
                if (role == "0") continue;

                if (!InputValidator::isValidRole(role)) {
                    ErrorHandler::showError("Invalid role. Choose from: admin, officer, technical, staff.");
                    continue;
                }
                break;
            }

            // Insert with error handling
            try {
                auto stmt = db.prepare("INSERT INTO users(username, password_hash, full_name, role, address, phone) VALUES(?, SHA2(?,256), ?, ?, ?, ?)");
                stmt->setString(1, username);
                stmt->setString(2, password);
                stmt->setString(3, full_name);
                stmt->setString(4, role);
                stmt->setString(5, address);
                stmt->setString(6, phone);

                if (db.executeWithLog(move(stmt), "Add User")) {
                    // Auto-generate employee_id
                    auto last = db.prepare("SELECT LAST_INSERT_ID() AS id");
                    unique_ptr<sql::ResultSet> lr(last->executeQuery());
                    if (lr->next()) {
                        int newId = lr->getInt("id");
                        string emp = formatEmployeeId(newId);
                        auto upd = db.prepare("UPDATE users SET employee_id=? WHERE user_id=?");
                        upd->setString(1, emp);
                        upd->setInt(2, newId);
                        upd->execute();
                    }

                    cout << " User added successfully.\n";
                    logAction(db, 1, "Add User", "Added username: " + username);
                }
            }
            catch (const exception& e) {
                ErrorHandler::showError("Failed to add user: " + string(e.what()));
            }

            pause();
        }

        else if (choice == 3) {
            //  Show users before updating
            cout << "\nExisting Users:\n";
            auto list = db.prepare("SELECT user_id, username, full_name, role FROM users");
            unique_ptr<sql::ResultSet> rs(list->executeQuery());
            while (rs->next()) {
                cout << rs->getInt("user_id") << " - "
                    << rs->getString("username") << " (" << rs->getString("role") << ")\n";
            }

            int id;
            cout << "\nEnter User ID to update (0 = back): ";
            cin >> id;
            if (id == 0) continue;

            string f, addr, phone, r;
            cout << "New Full Name (leave blank to keep): "; cin.ignore(); getline(cin, f);
            cout << "New Email Address (leave blank to keep): "; getline(cin, addr);
            cout << "New Phone (leave blank to keep): "; getline(cin, phone);
            cout << "New Role (admin/officer/technical/staff, blank = keep): "; getline(cin, r);

            string query = "UPDATE users SET ";
            bool first = true;

            if (!f.empty()) { query += "full_name=?"; first = false; }
            if (!addr.empty()) { if (!first) query += ","; query += " address=?"; first = false; }
            if (!phone.empty()) { if (!first) query += ","; query += " phone=?"; first = false; }
            if (!r.empty()) { if (!first) query += ","; query += " role=?"; }

            if (first) { cout << "No changes made.\n"; pause(); continue; }

            query += " WHERE user_id=?";

            auto s = db.prepare(query);
            int idx = 1;
            if (!f.empty()) s->setString(idx++, f);
            if (!addr.empty()) s->setString(idx++, addr);
            if (!phone.empty()) s->setString(idx++, phone);
            if (!r.empty()) s->setString(idx++, r);
            s->setInt(idx, id);
            s->execute();

            cout << " User updated successfully.\n";
            logAction(db, 1, "Update User Info", "Updated user ID: " + to_string(id));
            pause();
        }

        else if (choice == 4) {
            // Show before delete
            cout << "\nCurrent Users:\n";
            auto list = db.prepare("SELECT user_id, username, role FROM users");
            unique_ptr<sql::ResultSet> rs(list->executeQuery());
            while (rs->next()) {
                cout << rs->getInt("user_id") << " - " << rs->getString("username") << " (" << rs->getString("role") << ")\n";
            }

            int id;
            cout << "\nEnter User ID to delete (0 = back): ";
            cin >> id;
            if (id == 0) continue;

            char confirm;
            cout << "Are you sure you want to delete this user? (y/n): ";
            cin >> confirm;
            if (tolower(confirm) != 'y') continue;

            auto s = db.prepare("DELETE FROM users WHERE user_id=?");
            s->setInt(1, id);
            s->execute();
            cout << " User deleted.\n";
            logAction(db, 1, "Delete User", "Deleted user ID: " + to_string(id));
            pause();
        }

        else if (choice == 5) {
            clearScreen();
            cout << "===== ADVANCED USER SEARCH =====\n";
            cout << "Search by:\n";
            cout << "1. Username\n";
            cout << "2. Name\n";
            cout << "3. Role\n";
            cout << "4. Phone\n";
            cout << "5. Inactive Users\n";
            cout << "0. Back\n";
            cout << "Choice: ";

            int searchType;
            cin >> searchType;
            if (searchType == 0) continue;

            // --- OPTION 5: INACTIVE USERS LOGIC ---
            if (searchType == 5) {
                cout << "\nSearching for inactive users...\n";
                try {
                    auto inactiveStmt = db.prepare(
                        "SELECT user_id, username, full_name, role, created_at, employee_id "
                        "FROM users "
                        "WHERE user_id NOT IN ("
                        "    SELECT DISTINCT user_id FROM audit_logs "
                        "    WHERE timestamp >= DATE_SUB(NOW(), INTERVAL 30 DAY)"
                        ") AND created_at <= DATE_SUB(NOW(), INTERVAL 7 DAY) "
                        "ORDER BY created_at DESC"
                    );

                    unique_ptr<sql::ResultSet> rs(inactiveStmt->executeQuery());

                    cout << "\n[i] NOTE: Users that have no Activity in 30 Days.\n";

                    cout << "\n--- Inactive Users in 30 Days ---\n";
                    cout << left << setw(5) << "ID"
                        << setw(12) << "Username"
                        << setw(12) << "Role"
                        << setw(15) << "Employee ID"
                        << setw(20) << "Name"
                        << "Created\n";
                    cout << string(80, '-') << "\n";

                    int count = 0;
                    while (rs->next()) {
                        string createdDate = rs->getString("created_at").substr(0, 10);
                        cout << left << setw(5) << rs->getInt("user_id")
                            << setw(12) << rs->getString("username")
                            << setw(12) << rs->getString("role")
                            << setw(15) << (rs->getString("employee_id").length() == 0 ? "N/A" : rs->getString("employee_id"))
                            << setw(20) << (rs->getString("full_name").length() > 19 ?
                                rs->getString("full_name").substr(0, 17) + ".." :
                                rs->getString("full_name"))
                            << createdDate << "\n";
                        count++;
                    }

                    if (count == 0) {
                        cout << "No inactive users found.\n";
                    }
                    else {
                        cout << "\nTotal inactive users: " << count << "\n";
                        logAction(db, 1, "User Search", "Checked Inactive Users");
                    }
                }
                catch (sql::SQLException& e) {
                    ErrorHandler::handleSQLException(e, "Inactive users query");
                }
            }
            // --- OPTIONS 1-4: STANDARD SEARCH LOGIC ---
            else {
                string keyword, query, field;
                cout << "Enter search term: ";
                cin.ignore();
                getline(cin, keyword);

                if (keyword != "0") {
                    keyword = InputValidator::sanitizeInput(keyword);
                    bool validSearch = true;

                    switch (searchType) {
                    case 1:
                        query = "SELECT user_id, username, role, phone, full_name FROM users WHERE username LIKE ?";
                        field = "username";
                        break;
                    case 2:
                        query = "SELECT user_id, username, role, phone, full_name FROM users WHERE full_name LIKE ?";
                        field = "name";
                        break;
                    case 3:
                        query = "SELECT user_id, username, role, phone, full_name FROM users WHERE role LIKE ?";
                        field = "role";
                        break;
                    case 4:
                        query = "SELECT user_id, username, role, phone, full_name FROM users WHERE phone LIKE ?";
                        field = "phone";
                        break;
                    default:
                        ErrorHandler::showError("Invalid search type");
                        validSearch = false;
                    }

                    if (validSearch) {
                        try {
                            auto stmt = db.prepare(query);
                            stmt->setString(1, "%" + keyword + "%");
                            unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

                            cout << "\n--- Search Results (" << field << " contains: '" << keyword << "') ---\n";
                            cout << left << setw(5) << "ID" << setw(12) << "Username" << setw(12) << "Role"
                                << setw(15) << "Phone" << "Name\n";
                            cout << string(80, '-') << "\n";

                            int resultCount = 0;
                            while (rs->next()) {
                                cout << left << setw(5) << rs->getInt("user_id")
                                    << setw(12) << rs->getString("username")
                                    << setw(12) << rs->getString("role")
                                    << setw(15) << rs->getString("phone")
                                    << rs->getString("full_name") << "\n";
                                resultCount++;
                            }

                            cout << "\nFound " << resultCount << " matching user(s)\n";
                            logAction(db, 1, "User Search", "Searched " + field + " for: " + keyword + " (" + to_string(resultCount) + " results)");
                        }
                        catch (sql::SQLException& e) {
                            ErrorHandler::handleSQLException(e, "User search");
                        }
                    }
                }
            }
            pause();
        }
        
    } while (choice != 0);
}

