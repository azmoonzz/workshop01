#include "incidents.h"

void technicalDashboardMenu(DB& db, const User& u) {
    int choice;
    do {
        clearScreen();
        cout << "===== INCIDENT MANAGEMENT - TECHNICAL =====\n";
        cout << "1. List All Incidents\n";  
        cout << "2. Report New Incident\n";
        cout << "3. Update Incident Status\n";
        cout << "4. Add Technical Response\n";
        cout << "5. Search Incidents\n";
        cout << "6. High Severity Incidents\n";
        cout << "7. My Technical Responses\n";
        cout << "0. Back to Main Menu\n";
        cout << "Choice: ";
        cin >> choice;

        switch (choice) {
        case 1:
            displayIncidentListTechnical(db, u);  
            break;
        case 2:
            reportNewIncident(db, u);
            pause();
            break;
        case 3:
            updateIncidentStatusTechnical(db, u);
            break;
        case 4:
            addTechnicalResponse(db, u);
            break;
        case 5:
            searchIncidentsTechnical(db, u);
            break;
        case 6:
            showHighSeverityIncidents(db);
            pause();
            break;
        case 7:
            showMyTechnicalResponses(db, u);
            break;
        case 0:
            return;
        default:
            cout << "Invalid choice.\n";
            pause();
        }
    } while (choice != 0);
}

// Helper function to display ALL incidents for selection (non-paginated, non-interactive)
void displayIncidentListForSelection(DB& db, const User& u) {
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

void updateIncidentStatusTechnical(DB& db, const User& u) {
    clearScreen();
    cout << "===== UPDATE INCIDENT STATUS - TECHNICAL =====\n";

    // Show incident list first so technical can easily select
    displayIncidentListForSelection(db, u);  // Show the list

    cout << "\nEnter Incident ID to update status (0 to cancel): ";
    int incident_id;
    cin >> incident_id;

    if (incident_id == 0) return;

    // Validate if incident exists
    if (!incidentExists(db, incident_id)) {
        cout << "Error: Incident ID " << incident_id << " does not exist.\n";
        pause();
        return;
    }

    updateIncidentStatusTechnicalWithId(db, u, incident_id);
}

void updateIncidentStatusTechnicalWithId(DB& db, const User& u, int incident_id) {
    cout << "New Status (investigating, resolved): ";
    string st;
    cin >> st;

    for (auto& c : st) c = tolower(c);

    // Technical staff can only set to investigating or resolved
    if (st != "investigating" && st != "resolved") {
        cout << "Error: Technical staff can only set status to 'investigating' or 'resolved'.\n";
        pause();
        return;
    }

    try {
        if (st == "resolved") {
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=NOW(), resolved_by=? WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, u.id);
            s->setInt(3, incident_id);
            s->execute();
            cout << "Incident marked as resolved. Resolved by: " << u.username << "\n";
        }
        else {
            auto s = db.prepare("UPDATE incidents SET status=?, resolved_at=NULL WHERE incident_id=?");
            s->setString(1, st);
            s->setInt(2, incident_id);
            s->execute();
            cout << "Status updated to investigating.\n";
        }
        logAction(db, u.id, "Update Incident Status", "Technical updated incident #" + to_string(incident_id) + " to " + st);
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Update incident status");
    }
    pause();
}

void addTechnicalResponse(DB& db, const User& u) {
    clearScreen();
    cout << "===== ADD TECHNICAL RESPONSE =====\n";

    // Show incident list 
    displayIncidentListForSelection(db, u);  // Show the list

    cout << "\nEnter Incident ID to add response (0 to cancel): ";
    int incident_id;
    cin >> incident_id;

    if (incident_id == 0) return;

    addTechnicalResponseWithId(db, u, incident_id);
}

void addTechnicalResponseWithId(DB& db, const User& u, int incident_id) {
    string technicalAction;
    cout << "Technical Action Taken: ";
    cin.ignore();
    getline(cin, technicalAction);

    try {
        // Add technical response
        auto s = db.prepare("INSERT INTO responses(incident_id,officer_id,action_taken) VALUES(?,?,?)");
        s->setInt(1, incident_id);
        s->setInt(2, u.id);
        s->setString(3, "TECHNICAL: " + technicalAction);
        s->execute();

        // Automatically set status to investigating when technical staff responds
        auto up = db.prepare("UPDATE incidents SET status='investigating' WHERE incident_id=?");
        up->setInt(1, incident_id);
        up->execute();

        cout << "Technical response logged and incident set to 'investigating'.\n";
        logAction(db, u.id, "Technical Response", "Technical " + u.username + " responded to incident #" + to_string(incident_id));
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Add technical response");
    }
    pause();
}

void displayIncidentListTechnical(DB& db, const User& u) {
    int currentPage = 1;
    const int pageSize = 15;
    char navChoice;

    do {
        clearScreen();
        cout << "===== INCIDENT LIST - TECHNICAL (Page " << currentPage << ") =====\n";

        try {
            // Get total count
            auto countStmt = db.prepare("SELECT COUNT(*) AS total FROM incidents");
            unique_ptr<sql::ResultSet> countRs(countStmt->executeQuery());
            int totalIncidents = 0;
            if (countRs->next()) totalIncidents = countRs->getInt("total");

            if (totalIncidents == 0) {
                cout << "No incidents found.\n";
                pause();
                break;
            }

            PageInfo pageInfo = Paginator::calculatePageInfo(totalIncidents, currentPage, pageSize);

            // Fetch paginated incidents
            auto stmt = db.prepare(
                "SELECT i.incident_id, i.title, u.employee_id, u.username, "
                "t.name as threat_name, i.status, i.severity, i.reported_at, "
                "uc.username as closed_by_user " // Added closed_by_user
                "FROM incidents i "
                "LEFT JOIN users u ON i.staff_id = u.user_id "
                "LEFT JOIN threats t ON i.threat_id = t.threat_id "
                "LEFT JOIN users uc ON i.closed_by = uc.user_id " // Added join for closed_by
                "ORDER BY i.incident_id DESC LIMIT ? OFFSET ?"
            );
            stmt->setInt(1, pageSize);
            stmt->setInt(2, (currentPage - 1) * pageSize);

            unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

            cout << left << setw(6) << "ID" << setw(35) << "Title" << setw(15) << "Reporter"
                << setw(15) << "Threat" << setw(12) << "Status" << setw(10) << "Severity" << setw(10) << "Closed By" << "Reported\n"; // Updated headers
            cout << string(100, '-') << "\n"; // Increased separator length

            int count = 0;
            while (rs->next()) {
                string reporter = rs->getString("employee_id") + ":" + rs->getString("username");
                if (reporter.length() > 14) reporter = reporter.substr(0, 12) + "..";

                string threat = rs->isNull("threat_name") ? "N/A" : rs->getString("threat_name");
                if (threat.length() > 14) threat = threat.substr(0, 12) + "..";

                string title = rs->getString("title");
                if (title.length() > 34) title = title.substr(0, 32) + "..";

                string status = rs->getString("status");
                if (status.length() > 14) status = status.substr(0, 12) + "..";

                string closedBy = rs->isNull("closed_by_user") ? "-" : rs->getString("closed_by_user");

                cout << left << setw(6) << rs->getInt("incident_id")
                    << setw(35) << title
                    << setw(15) << reporter
                    << setw(15) << threat
                    << setw(15) << status
                    << setw(10) << rs->getInt("severity")
                    << setw(10) << closedBy 
                    << rs->getString("reported_at").substr(0, 10) << "\n";
                count++;
            }

            if (count == 0) {
                cout << "No incidents found.\n";
            }
            else {
                cout << "\nTotal Incidents: " << count << "\n";
            }

            Paginator::displayPageNavigation(pageInfo);
            cout << "Choice (P=Previous, N=Next, 0=Back): ";
            cin >> navChoice;
            navChoice = tolower(navChoice);

            if (navChoice == 'n' && pageInfo.hasNext) currentPage++;
            else if (navChoice == 'p' && pageInfo.hasPrev) currentPage--;
            else if (navChoice == '0') break;

        }
        catch (sql::SQLException& e) {
            ErrorHandler::handleSQLException(e, "View incidents");
            navChoice = '0';
        }

    } while (navChoice != '0');
}

// Add the missing function implementations
void searchIncidentsTechnical(DB& db, const User& u) {
    clearScreen();
    cout << "===== SEARCH INCIDENTS - TECHNICAL =====\n";
    string keyword;
    cout << "Enter search keyword: ";
    cin.ignore(); getline(cin, keyword);

    try {
        auto s = db.prepare(
            "SELECT i.incident_id, i.title, i.status, i.severity, u.username as reporter "
            "FROM incidents i "
            "LEFT JOIN users u ON i.staff_id = u.user_id "
            "WHERE i.title LIKE ? OR i.description LIKE ? "
            "ORDER BY i.severity DESC"
        );
        s->setString(1, "%" + keyword + "%");
        s->setString(2, "%" + keyword + "%");
        unique_ptr<sql::ResultSet> rs(s->executeQuery());

        cout << "\nSearch Results (sorted by severity):\n";
        cout << left << setw(8) << "ID" << setw(25) << "Title" << setw(12) << "Status"
            << setw(10) << "Severity" << "Reporter\n";
        cout << string(70, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(25) << (rs->getString("title").length() > 24 ? rs->getString("title").substr(0, 22) + ".." : rs->getString("title"))
                << setw(15) << rs->getString("status")
                << setw(10) << rs->getInt("severity")
                << rs->getString("reporter") << "\n";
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

void showMyTechnicalResponses(DB& db, const User& u) {
    clearScreen();
    cout << "===== MY TECHNICAL RESPONSES =====\n";

    try {
        // Use timestamp column instead of created_at
        auto stmt = db.prepare(
            "SELECT r.response_id, i.incident_id, i.title, r.action_taken, r.timestamp "
            "FROM responses r "
            "JOIN incidents i ON r.incident_id = i.incident_id "
            "WHERE r.officer_id = ? "
            "ORDER BY r.timestamp DESC"
        );
        stmt->setInt(1, u.id);

        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        cout << left << setw(8) << "Resp ID" << setw(8) << "Inc ID" << setw(25) << "Incident Title"
            << setw(30) << "Action Taken" << "Date\n";
        cout << string(80, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            string action = rs->getString("action_taken");
            if (action.length() > 28) action = action.substr(0, 26) + "..";

            cout << left << setw(8) << rs->getInt("response_id")
                << setw(8) << rs->getInt("incident_id")
                << setw(25) << (rs->getString("title").length() > 24 ? rs->getString("title").substr(0, 22) + ".." : rs->getString("title"))
                << setw(30) << action
                << rs->getString("timestamp").substr(0, 10) << "\n";
            count++;
        }

        if (count == 0) {
            cout << "You haven't provided any technical responses yet.\n";
        }
        else {
            cout << "\nTotal technical responses: " << count << "\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Show technical responses");
    }
    pause();
}