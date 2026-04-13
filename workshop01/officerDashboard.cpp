#include "incidents.h"

void officerDashboardMenu(DB& db, const User& u) {
    int choice;
    do {
        clearScreen();
        cout << "===== INCIDENT MANAGEMENT - OFFICER =====\n";
        cout << "1. List All Incidents\n";
        cout << "2. Report New Incident\n";
        cout << "3. Update Incident Status\n";
        cout << "4. Add Response/Action\n";
        cout << "5. Search Incidents\n";
        cout << "6. High Severity Incidents\n";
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
            updateIncidentStatusOfficer(db, u);
            break;
        case 4:
            addResponseOfficer(db, u);
            break;
        case 5:
            searchIncidentsOfficer(db, u);
            break;
        case 6:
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

// Helper function to display incidents for selection (without pagination)
void displayIncidentsForSelection(DB& db, const User& u) {
    try {
        auto s = db.prepare(
            "SELECT i.incident_id, i.title, i.status, i.severity, t.name as threat_type, "
            "u.username as reporter, ur.username as resolved_by_name, uc.username as closed_by_name "
            "FROM incidents i "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "LEFT JOIN users u ON i.staff_id = u.user_id "
            "LEFT JOIN users ur ON i.resolved_by = ur.user_id "
            "LEFT JOIN users uc ON i.closed_by = uc.user_id "
            "ORDER BY i.incident_id DESC"
        );
        unique_ptr<sql::ResultSet> rs(s->executeQuery());

        cout << "\nAvailable Incidents:\n";
        cout << left << setw(6) << "ID"
            << setw(25) << "Title"
            << setw(15) << "Status"
            << setw(10) << "Severity"
            << setw(15) << "Threat Type"
            << setw(10) << "Reporter"
            << setw(12) << "Closed By\n";
        cout << string(90, '-') << "\n"; 

        int count = 0;
        while (rs->next()) {
            // Format title to fit in 25 characters
            string title = rs->getString("title");
            if (title.length() > 23) {
                title = title.substr(0, 22) + "...";
            }

            // Format status with proper casing
            string status = rs->getString("status");
            if (!status.empty()) {
                status[0] = toupper(status[0]);
            }

            // Get threat type or default to "N/A"
            string threatType = rs->isNull("threat_type") ? "N/A" : rs->getString("threat_type");
            if (threatType.length() > 16) {
                threatType = threatType.substr(0, 15) + "...";
            }

            // Get closed by information

            string closedBy = rs->isNull("closed_by_name") ? "-" : rs->getString("closed_by_name");
            if (closedBy.length() > 10) closedBy = closedBy.substr(0, 8) + ".."; 

            cout << left << setw(6) << rs->getInt("incident_id")
                << setw(25) << title
                << setw(15) << status
                << setw(10) << rs->getInt("severity")
                << setw(15) << threatType
                << setw(10) << rs->getString("reporter")
                << setw(12) << closedBy << "\n";
            count++;
        }
        

        if (count == 0) {
            cout << "No incidents found.\n";
        }
        else {
            cout << "\nTotal: " << count << " incident(s)\n";
        }
        cout << "\n";
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Display incidents for selection");
    }
}

// Helper function to check if incident exists
bool incidentExists(DB& db, int incident_id) {
    try {
        auto s = db.prepare("SELECT incident_id FROM incidents WHERE incident_id = ?");
        s->setInt(1, incident_id);
        unique_ptr<sql::ResultSet> rs(s->executeQuery());
        return rs->next();
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Check incident existence");
        return false;
    }
}

void updateIncidentStatusOfficer(DB& db, const User& u) {
    clearScreen();
    cout << "===== UPDATE INCIDENT STATUS - OFFICER =====\n";
    displayIncidentsForSelection(db, u);

    cout << "\nEnter Incident ID to update status (0 to cancel): ";
    int id;
    cin >> id;

    if (id == 0) return;

    // Validate if incident exists
    if (!incidentExists(db, id)) {
        cout << "Error: Incident ID " << id << " does not exist.\n";
        pause();
        return;
    }

    cout << "New Status (investigating, resolved, closed): ";
    string st;
    cin >> st;

    for (auto& c : st) c = tolower(c);

    // Officer cannot set status to "reported" - only admin can
    if (st == "reported") {
        cout << "Error: Officers cannot set status to 'reported'.\n";
        pause();
        return;
    }

    // Validate status
    if (st != "investigating" && st != "resolved" && st != "closed") {
        cout << "Error: Invalid status. Please use: investigating, resolved, or closed.\n";
        pause();
        return;
    }

    try {
        if (st == "resolved") {
            // When resolving, set resolved fields but keep closed fields NULL
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=NOW(), resolved_by=?, closed_at=NULL, closed_by=NULL WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, u.id);
            s->setInt(3, id);
            s->execute();
            cout << "? Incident #" << id << " marked as resolved. Resolved by: " << u.username << "\n";
        }
        else if (st == "closed") {
            // When closing, set both resolved AND closed fields
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=COALESCE(resolved_at, NOW()), resolved_by=COALESCE(resolved_by, ?), closed_at=NOW(), closed_by=? WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, u.id);
            s->setInt(3, u.id);
            s->setInt(4, id);
            s->execute();
            cout << "? Incident #" << id << " marked as closed. Closed by: " << u.username << "\n";
        }
        else {
            // For investigating status, clear all resolution and closure fields
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=NULL, resolved_by=NULL, closed_at=NULL, closed_by=NULL WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, id);
            s->execute();
            cout << "? Status updated for incident #" << id << " to " << st << "\n";
        }
        logAction(db, u.id, "Update Incident Status", "Officer updated incident #" + to_string(id) + " to " + st);
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Update incident status");
    }
    pause();
}

void addResponseOfficer(DB& db, const User& u) {
    clearScreen();
    cout << "===== ADD RESPONSE - OFFICER =====\n";
    displayIncidentsForSelection(db, u);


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
        cout << "? Response logged successfully for incident #" << id << "\n";
        logAction(db, u.id, "Add Response", "Officer responded to incident #" + to_string(id));
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Add response");
    }
    pause();
}

void searchIncidentsOfficer(DB& db, const User& u) {
    clearScreen();
    cout << "===== SEARCH INCIDENTS - OFFICER =====\n";
    string keyword;
    cout << "Enter search keyword: ";
    cin.ignore(); getline(cin, keyword);

    try {
        auto s = db.prepare(
            "SELECT i.incident_id, i.title, i.status, u.username as reporter "
            "FROM incidents i "
            "LEFT JOIN users u ON i.staff_id = u.user_id "
            "WHERE i.title LIKE ? OR i.description LIKE ?"
        );
        s->setString(1, "%" + keyword + "%");
        s->setString(2, "%" + keyword + "%");
        unique_ptr<sql::ResultSet> rs(s->executeQuery());

        cout << "\nSearch Results:\n";
        cout << left << setw(8) << "ID" << setw(30) << "Title" << setw(15) << "Status" << setw(15) << "Reporter\n";
        cout << string(70, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(30) << rs->getString("title")
                << setw(15) << rs->getString("status")
                << setw(15) << rs->getString("reporter") << "\n";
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