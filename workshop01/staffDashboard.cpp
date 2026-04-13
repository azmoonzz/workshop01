#include "incidents.h"
#include <iomanip>
#include <iostream>
#include <algorithm> // For transform (uppercase)

using namespace std;

void staffDashboardMenu(DB& db, const User& u) {
    int choice;
    do {
        clearScreen();
        cout << "===== INCIDENT MANAGEMENT - STAFF =====\n";
        cout << "Welcome, " << u.username << " (EMP: " << u.employee_id << ")\n";
        cout << "=================================\n";
        cout << "1. Report New Incident\n";
        cout << "2. Check Incident Status\n";
        cout << "0. Back to Main Menu\n";
        cout << "Choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            choice = -1;
        }

        switch (choice) {
        case 1:
            reportNewIncident(db, u);
            pause();
            break;
        case 2:
            checkIncidentStatus(db, u);
            break; // internal pause handled inside
        case 0:
            cout << "Returning to main menu...\n";
            return;
        default:
            cout << "Invalid choice. Please try again.\n";
            pause();
        }
    } while (choice != 0);
}

void viewMyIncidents(DB& db, const User& u) {
    clearScreen();
    cout << "===== MY REPORTED INCIDENTS =====\n";

    try {
        auto stmt = db.prepare(
            "SELECT i.incident_id, i.title, t.name as threat_type, "
            "i.status, i.severity, i.reported_at "
            "FROM incidents i "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "WHERE i.staff_id = ? "
            "ORDER BY i.reported_at DESC"
        );
        stmt->setInt(1, u.id);

        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        cout << left << setw(8) << "ID" << setw(25) << "Title" << setw(15) << "Threat Type"
            << setw(12) << "Status" << setw(8) << "Severity" << "Reported Date\n";
        cout << string(80, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            string title = rs->getString("title");
            if (title.length() > 22) title = title.substr(0, 22) + "..";

            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(25) << title
                << setw(15) << rs->getString("threat_type")
                << setw(14) << rs->getString("status")
                << setw(12) << rs->getInt("severity")
                << rs->getString("reported_at").substr(0, 10) << "\n";
            count++;
        }

        if (count == 0) {
            cout << "You haven't reported any incidents yet.\n";
        }
        else {
            cout << "\nTotal: " << count << " incident(s)\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "View my incidents");
    }

    pause();
}

void checkIncidentStatus(DB& db, const User& u) {
    clearScreen();
    cout << "===== CHECK INCIDENT STATUS =====\n";

    // 1. Show List of User's Incidents
    try {
        auto stmt = db.prepare(
            "SELECT i.incident_id, i.title, t.name as threat_type, "
            "i.status, i.severity, i.reported_at "
            "FROM incidents i "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "WHERE i.staff_id = ? "
            "ORDER BY i.reported_at DESC"
        );
        stmt->setInt(1, u.id);

        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        cout << left << setw(8) << "ID" << setw(25) << "Title" << setw(15) << "Threat Type"
            << setw(14) << "Status" << setw(10) << "Severity" << "Reported Date\n";
        cout << string(82, '-') << "\n";

        int count = 0;
        while (rs->next()) {
            string title = rs->getString("title");
            if (title.length() > 22) title = title.substr(0, 22) + "..";

            cout << left << setw(8) << rs->getInt("incident_id")
                << setw(25) << title
                << setw(15) << rs->getString("threat_type")
                << setw(16) << rs->getString("status")
                << setw(10) << rs->getInt("severity")
                << rs->getString("reported_at").substr(0, 10) << "\n";
            count++;
        }

        if (count == 0) {
            cout << "You haven't reported any incidents yet.\n";
            pause();
            return;
        }
        else {
            cout << "\nTotal: " << count << " incident(s)\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "View my incidents list");
        pause();
        return;
    }

    // 2. Select Incident ID
    cout << "\nEnter Incident ID to check status (0 = back): ";
    int incident_id;
    if (!(cin >> incident_id)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return;
    }

    if (incident_id == 0) return;

    // 3. Show Detailed Status
    try {
        // Main Incident Query
        auto stmt = db.prepare(
            "SELECT i.incident_id, i.title, i.status, i.severity, "
            "i.reported_at, i.resolved_at, t.name as threat_type, "
            "u.username as resolved_by "
            "FROM incidents i "
            "LEFT JOIN threats t ON i.threat_id = t.threat_id "
            "LEFT JOIN users u ON i.resolved_by = u.user_id "
            "WHERE i.incident_id = ? AND i.staff_id = ?"
        );
        stmt->setInt(1, incident_id);
        stmt->setInt(2, u.id);

        unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

        if (rs->next()) {
            cout << "\n=== INCIDENT DETAILS ===\n";
            cout << "ID: " << rs->getInt("incident_id") << "\n";
            cout << "Title: " << rs->getString("title") << "\n";
            cout << "Threat Type: " << rs->getString("threat_type") << "\n";
            cout << "Status: " << rs->getString("status") << "\n";
            cout << "Severity: " << rs->getInt("severity") << "/5\n";
            cout << "Reported: " << rs->getString("reported_at") << "\n";

            if (!rs->isNull("resolved_at")) {
                cout << "Resolved: " << rs->getString("resolved_at") << "\n";
                cout << "Resolved By: " << rs->getString("resolved_by") << "\n";
            }

            // --- CHANGED SECTION: FETCH LATEST RESPONSE (Use 'responses' table) ---
            auto respStmt = db.prepare(
                "SELECT r.action_taken, u.username, u.role "
                "FROM responses r "
                "LEFT JOIN users u ON r.officer_id = u.user_id "
                "WHERE r.incident_id = ? "
                "ORDER BY r.timestamp DESC LIMIT 1"
            );
            respStmt->setInt(1, incident_id);
            unique_ptr<sql::ResultSet> respRs(respStmt->executeQuery());

            if (respRs->next()) {
                string role = respRs->getString("role");
                string name = respRs->getString("username");
                string action = respRs->getString("action_taken");

                // Convert role to Uppercase
                for (auto& c : role) c = toupper(c);

                // --- NEW CLEANUP CODE START ---
                string prefix = role + ": "; // Creates "TECHNICAL: "

                // If the database text starts with "TECHNICAL: ", remove it
                if (action.find(prefix) == 0) {
                    action = action.substr(prefix.length());
                }
                // Fallback: Remove if it starts with "OFFICER: "
                else if (action.find("OFFICER: ") == 0) {
                    action = action.substr(9);
                }
                // --- NEW CLEANUP CODE END ---

                // RESULT: "Latest Action: TECHNICAL (kamarul): Will solve ASAP!"
                cout << "Latest Action: " << role << " (" << name << "): " << action << "\n";
            }
            else {
                cout << "Latest Action: None yet.\n";
            }
            // --------------------------------------------------------------------

            // Show progress text
            cout << "\nProgress: ";
            string status = rs->getString("status");
            if (status == "reported") {
                cout << " Reported - Waiting for technical team\n";
            }
            else if (status == "investigating") {
                cout << " Investigating - Technical team working on it\n";
            }
            else if (status == "resolved") {
                cout << " Resolved - Issue has been fixed\n";
            }
            else if (status == "closed") {
                cout << " Closed - Case closed\n";
            }
        }
        else {
            cout << "Incident not found or you don't have permission to view it.\n";
        }
    }
    catch (sql::SQLException& e) {
        ErrorHandler::handleSQLException(e, "Check incident status");
    }

    pause();
}