#include "incidents.h"

void adminDashboardMenu(DB& db, const User& u) {
    int choice;
    do {
        clearScreen();
        cout << "===== INCIDENT MANAGEMENT - ADMIN =====\n";
        cout << "1. List All Incidents\n";
        cout << "2. Report New Incident\n";
        cout << "3. Update Incident Status\n";
        cout << "4. Delete Incident\n";
        cout << "5. Add Response/Action\n";
        cout << "6. Search Incidents\n";
        cout << "7. High Severity Incidents\n";
        cout << "0. Back to Main Menu\n";
        cout << "Choice: ";
        cin >> choice;

        switch (choice) {
        case 1:
            displayIncidentList(db, u, false);
            break;
        case 2:
            reportNewIncident(db, u);
            pause();
            break;
        case 3:
            updateIncidentStatusAdmin(db, u);
            break;
        case 4:
            deleteIncidentAdmin(db, u);
            break;
        case 5:
            addResponseAdmin(db, u);
            break;
        case 6:
            searchIncidentsAdmin(db, u);
            break;
        case 7:
            showHighSeverityIncidents(db);
            pause();
            break;
        case 0:
            return;
        default:
            cout << "Invalid choice.\n";
            pause();
        }
    } while (choice != 0);
}

void displayIncidentListForSelections(DB& db, const User& u) {
    clearScreen();
    cout << "===== AVAILABLE INCIDENTS FOR SELECTION =====\n";

    try {
        auto stmt = db.prepare(
            "SELECT i.incident_id, i.title, u.username as reporter, "
            "t.name as threat_name, i.status, i.severity "
            "FROM incidents i "
            "LEFT JOIN users u ON i.staff_id = u.user_id "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "ORDER BY i.incident_id DESC"
        );
        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        cout << left << setw(6) << "ID" << setw(35) << "Title" << setw(12) << "Reporter"
            << setw(15) << "Threat" << setw(12) << "Status" << setw(10) << "Severity\n";
        cout << string(90, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            string title = rs->getString("title");
            if (title.length() > 34) title = title.substr(0, 32) + "..";

            string threat = rs->isNull("threat_name") ? "N/A" : rs->getString("threat_name");

            cout << left << setw(6) << rs->getInt("incident_id")
                << setw(35) << title
                << setw(12) << rs->getString("reporter")
                << setw(15) << threat
                << setw(15) << rs->getString("status")
                << setw(10) << rs->getInt("severity") << "\n";
            count++;
        }

        if (count == 0) {
            cout << "No incidents found.\n";
            pause();
        }
        else {
            cout << "\nTotal Incidents: " << count << "\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Display selection list");
        pause();
    }
}

void updateIncidentStatusAdmin(DB& db, const User& u) {
    clearScreen();
    cout << "===== UPDATE INCIDENT STATUS - ADMIN =====\n";
    displayIncidentListForSelections(db, u);

    cout << "\nEnter Incident ID to update status (0 to cancel): ";
    int id;

    // 1. Validate Numeric Input for ID
    if (!(cin >> id)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return;
    }

    if (id == 0) return;

    // 2. Validate if Incident Exists (Original Check)
    if (!incidentExists(db, id)) {
        cout << "\n[!] Error: Incident ID " << id << " does not exist.\n";
        pause();
        return;
    }

    // 3. Input New Status
    cout << "New Status (reported, investigating, resolved, closed): ";
    string st;
    cin >> st;

    // 4. Validate Status String (New Error Handling)
    // Convert to lowercase
    for (auto& c : st) c = tolower(c);

    // Define allowed statuses
    const vector<string> VALID_STATUSES = { "reported", "investigating", "resolved", "closed" };

    // Check validity
    bool isValid = false;
    for (const auto& s : VALID_STATUSES) {
        if (st == s) {
            isValid = true;
            break;
        }
    }

    if (!isValid) {
        cout << "\n[!] Error: Invalid status '" << st << "'.\n";
        cout << "Allowed values: reported, investigating, resolved, closed.\n";
        pause();
        return;
    }

    // 5. Execute Update Logic
    try {
        if (st == "resolved" || st == "closed") {
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=NOW(), resolved_by=? WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, u.id); // Assuming u.id maps to user_id
            s->setInt(3, id);
            s->execute();
            cout << "\n[SUCCESS] Incident marked as " << st << ". Resolved by: " << u.username << "\n";
        }
        else {
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=NULL WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, id);
            s->execute();
            cout << "\n[SUCCESS] Status updated to '" << st << "'.\n";
        }
        logAction(db, u.id, "Update Incident Status", "Admin updated incident #" + to_string(id) + " to " + st);
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Update incident status");
    }
    pause();
}

void deleteIncidentAdmin(DB& db, const User& u) {
    clearScreen();
    cout << "===== DELETE INCIDENT - ADMIN =====\n";
    displayIncidentListForSelections(db, u);

    cout << "\nEnter Incident ID to delete (0 to cancel): ";

    int id; 
    cin >> id;

    if (id == 0) return;

    // Validate if incident exists
    if (!incidentExists(db, id)) {
        cout << "Error: Incident ID " << id << " does not exist.\n";
        pause();
        return;
    }

    char confirm;
    cout << "CONFIRM: Delete incident #" << id << "? (y/n): ";
    cin >> confirm;

    if (tolower(confirm) == 'y') {
        try {
            auto s = db.prepare("DELETE FROM incidents WHERE incident_id=?");
            s->setInt(1, id);
            s->execute();
            cout << "Incident #" << id << " deleted successfully.\n";
            logAction(db, u.id, "Delete Incident", "Admin deleted incident #" + to_string(id));
        }
        catch (sql::SQLException& e) {
            ErrorHandler::handleSQLException(e, "Delete incident");
        }
    }
    else {
        cout << "Deletion cancelled.\n";
    }
    pause();
}

void addResponseAdmin(DB& db, const User& u) {
    clearScreen();
    cout << "===== ADD RESPONSE - ADMIN =====\n";
    displayIncidentListForSelections(db, u);

    cout << "\nEnter Incident ID to add response (0 to cancel): ";
    int id;
    cin >> id;

    if (id == 0) return;

    // Validate if incident exists
    if (!incidentExists(db, id)) {
        cout << "Error: Incident ID " << id << " does not exist.\n";
        pause();
        return;
    }

    string act;
    cout << "Action taken: ";
    cin.ignore();
    getline(cin, act);

    // Validate action is not empty
    if (act.empty()) {
        cout << "Error: Action description cannot be empty.\n";
        pause();
        return;
    }

    try {
        auto s = db.prepare("INSERT INTO responses(incident_id,officer_id,action_taken) VALUES(?,?,?)");
        s->setInt(1, id);
        s->setInt(2, u.id);
        s->setString(3, act);
        s->execute();
        cout << "Response logged successfully.\n";
        logAction(db, u.id, "Add Response", "Admin responded to incident #" + to_string(id));
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Add response");
    }
    pause();
}

void searchIncidentsAdmin(DB& db, const User& u) {
    clearScreen();
    cout << "===== SEARCH INCIDENTS - ADMIN =====\n";
    string keyword;
    cout << "Enter search keyword: ";
    cin.ignore(); getline(cin, keyword);

    try {
        auto s = db.prepare("SELECT incident_id, title, status FROM incidents WHERE title LIKE ? OR description LIKE ?");
        s->setString(1, "%" + keyword + "%");
        s->setString(2, "%" + keyword + "%");
        unique_ptr<sql::ResultSet> rs(s->executeQuery());

        cout << "\nSearch Results:\n";
        cout << left << setw(8) << "ID" << setw(30) << "Title" << setw(15) << "Status\n";
        cout << string(60, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(30) << rs->getString("title")
                << setw(15) << rs->getString("status") << "\n";
            count++;
        }

        if (count == 0) {
            cout << "No incidents found.\n";
        }
        else {
            cout << "\nFound " << count << " incident(s)\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Search incidents");
    }
    pause();
}

void showHighSeverityIncidents(DB& db) {
    clearScreen();
    cout << "===== HIGH SEVERITY INCIDENTS (Above Average) =====\n";

    try {
        auto highSevStmt = db.prepare(
            "SELECT i.incident_id, i.title, i.severity, i.status, i.reported_at, "
            "u.username as reporter, t.name as threat_type "
            "FROM incidents i "
            "LEFT JOIN users u ON i.staff_id = u.user_id "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "WHERE i.severity > (SELECT AVG(severity) FROM incidents) "
            "ORDER BY i.severity DESC, i.reported_at DESC"
        );

        unique_ptr<sql::ResultSet> rs(highSevStmt->executeQuery());

        cout << left << setw(8) << "ID" << setw(25) << "Title" << setw(10) << "Severity"
            << setw(15) << "Status" << setw(15) << "Threat Type" << "Reporter\n";
        cout << string(80, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(25) << (rs->getString("title").length() > 24 ? rs->getString("title").substr(0, 22) + ".." : rs->getString("title"))
                << setw(10) << rs->getInt("severity")
                << setw(15) << rs->getString("status")
                << setw(15) << (rs->isNull("threat_type") ? "N/A" : rs->getString("threat_type"))
                << rs->getString("reporter") << "\n";
            count++;
        }

        if (count == 0) {
            cout << "No high severity incidents found.\n";
        }
        else {
            cout << "\nTotal high severity incidents: " << count << "\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "High severity incidents query");
    }
}