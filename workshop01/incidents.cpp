#include "incidents.h"

// Main dispatcher - decides which role menu to show
void incidentsMenu(DB& db, const User& u) {
    if (u.role == "admin") {
        adminDashboardMenu(db, u);
    }
    else if (u.role == "officer") {
        officerDashboardMenu(db, u);
    }
    else if (u.role == "technical") {
        technicalDashboardMenu(db, u);
    }
    else if (u.role == "staff") {
        staffDashboardMenu(db, u);
    }
    else {
        cout << "Unknown role. Access denied.\n";
        pause();
    }
}

// Common function: Display available threats
void displayAvailableThreats(DB& db) {
    cout << "\nAvailable Threat Types:\n";
    auto threatList = db.prepare("SELECT threat_id, name, description FROM threats ORDER BY threat_id");
    unique_ptr<sql::ResultSet> t(threatList->executeQuery());
    cout << left << setw(8) << "ID" << setw(25) << "Threat Name" << "Description\n";
    cout << string(60, '-') << "\n";
    while (t->next()) {
        cout << left << setw(8) << t->getInt("threat_id")
            << setw(25) << t->getString("name")
            << t->getString("description") << "\n";
    }
    cout << string(60, '-') << "\n";
}

// Common function: Report new incident
bool reportNewIncident(DB& db, const User& u) {
    clearScreen();
    cout << "===== REPORT NEW INCIDENT =====\n";

    displayAvailableThreats(db);

    int threat_id, severity;
    string title, description;

    // Threat ID validation
    while (true) {
        cout << "Threat ID: ";
        cin >> threat_id;
        if (threat_id == 0) return false;

        auto checkThreat = db.prepare("SELECT COUNT(*) as count FROM threats WHERE threat_id = ?");
        checkThreat->setInt(1, threat_id);
        unique_ptr<sql::ResultSet> ct(checkThreat->executeQuery());
        if (ct->next() && ct->getInt("count") == 0) {
            ErrorHandler::showError("Invalid Threat ID. Please select from the list above.");
            continue;
        }
        break;
    }

    cin.ignore();

    // Title validation
    while (true) {
        cout << "Incident Title: ";
        getline(cin, title);
        if (title == "0") return false;

        title = InputValidator::sanitizeInput(title);
        if (title.empty() || title.length() > 255) {
            ErrorHandler::showError("Title cannot be empty and must be under 255 characters.");
            continue;
        }
        break;
    }

    cout << "Description: ";
    getline(cin, description);
    if (description == "0") return false;
    description = InputValidator::sanitizeInput(description);

    // Severity validation
    while (true) {
        cout << "Severity (1-5, where 5 is most severe): ";
        cin >> severity;
        if (severity == 0) return false;

        if (!InputValidator::isValidSeverity(severity)) {
            ErrorHandler::showError("Severity must be between 1 and 5.");
            continue;
        }
        break;
    }

    try {
        auto stmt = db.prepare("INSERT INTO incidents(staff_id,threat_id,title,description,severity) VALUES(?,?,?,?,?)");
        stmt->setInt(1, u.id);
        stmt->setInt(2, threat_id);
        stmt->setString(3, title);
        stmt->setString(4, description);
        stmt->setInt(5, severity);

        if (db.executeWithLog(move(stmt), "Report Incident")) {
            cout << " Incident reported successfully.\n";

            auto last = db.prepare("SELECT LAST_INSERT_ID() AS id");
            unique_ptr<sql::ResultSet> lr(last->executeQuery());
            int incId = -1;
            if (lr->next()) incId = lr->getInt("id");

            logAction(db, u.id, "Report Incident", u.username + " reported incident #" + to_string(incId));
            return true;
        }
    }
    catch (const exception& e) {
        ErrorHandler::showError("Failed to report incident: " + string(e.what()));
    }

    return false;
}

void displayIncidentList(DB& db, const User& u, bool staffOnly) {
    int currentPage = 1;
    char navChoice;

    do {
        clearScreen();
        cout << "===== INCIDENT LIST (Page " << currentPage << ") =====\n";

        // Get total count
        string countQuery = "SELECT COUNT(*) as total FROM incidents";
        if (staffOnly) countQuery += " WHERE staff_id = ?";

        auto countStmt = db.prepare(countQuery);
        if (staffOnly) countStmt->setInt(1, u.id);
        unique_ptr<sql::ResultSet> countRs(countStmt->executeQuery());
        int totalIncidents = 0;
        if (countRs->next()) totalIncidents = countRs->getInt("total");

        if (totalIncidents == 0) {
            cout << "No incidents found.\n";
            pause();
            break;
        }

        PageInfo pageInfo = Paginator::calculatePageInfo(totalIncidents, currentPage, 15);

        // Get paginated incidents
        string query =
            "SELECT i.incident_id, i.title, u.employee_id, u.username, "
            "t.name as threat_name, i.status, i.severity, i.reported_at, "
            "uc.username as closed_by_user " 
            "FROM incidents i "
            "LEFT JOIN users u ON i.staff_id = u.user_id "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "LEFT JOIN users uc ON i.closed_by = uc.user_id "; 
        if (staffOnly) query += "WHERE i.staff_id = ? ";
        query += "ORDER BY i.incident_id DESC LIMIT ? OFFSET ?";

        auto stmt = db.prepare(query);
        int paramIndex = 1;
        if (staffOnly) stmt->setInt(paramIndex++, u.id);
        stmt->setInt(paramIndex++, 15);
        stmt->setInt(paramIndex++, (currentPage - 1) * 15);

        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        cout << "\n";
        cout << left << setw(8) << "ID" << setw(25) << "Title" << setw(15) << "Reporter"
            << setw(15) << "Threat" << setw(12) << "Status" << setw(10) << "Severity" << setw(12) << "Closed By" << "Reported\n"; 
        cout << string(100, '-') << "\n";

        while (rs->next()) {
            string reporter = rs->getString("employee_id") + ":" + rs->getString("username");
            string threat = rs->isNull("threat_name") ? "N/A" : rs->getString("threat_name");
            string reportedDate = rs->getString("reported_at").substr(0, 10);
            string closedBy = rs->isNull("closed_by_user") ? "-" : rs->getString("closed_by_user"); // New variable

            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(25) << (rs->getString("title").length() > 24 ? rs->getString("title").substr(0, 22) + ".." : rs->getString("title"))
                << setw(15) << (reporter.length() > 14 ? reporter.substr(0, 12) + ".." : reporter)
                << setw(15) << (threat.length() > 14 ? threat.substr(0, 12) + ".." : threat)
                << setw(15) << rs->getString("status")
                << setw(10) << rs->getInt("severity")
                << setw(12) << closedBy 
                << reportedDate << "\n";
        }

        cout << "\nTotal Incidents: " << totalIncidents << " (" << totalIncidents << " total records)\n";

        Paginator::displayPageNavigation(pageInfo);
        cout << "Choice (P=Previous, N=Next, 0=Back): ";
        cin >> navChoice;
        navChoice = tolower(navChoice);

        if (navChoice == 'n' && pageInfo.hasNext) currentPage++;
        else if (navChoice == 'p' && pageInfo.hasPrev) currentPage--;
        else if (navChoice == '0') break;

    } while (navChoice == 'n' || navChoice == 'p');
}
