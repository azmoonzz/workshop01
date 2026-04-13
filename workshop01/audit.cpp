#include "audit.h"
#include "pagination.h"
#include "validation.h"


void viewAuditLogs(DB& db) {
    int currentPage = 1;
    char navChoice;

    do {
        clearScreen();
        cout << "===== ACTIVITY LOGS (Page " << currentPage << ") =====\n";
        cout << "Enter '0' to go back to main menu\n\n";

        try {
            // Get total count of audit logs
            auto countStmt = db.prepare("SELECT COUNT(*) as total FROM audit_logs");
            unique_ptr<sql::ResultSet> countRs(countStmt->executeQuery());
            int totalLogs = 0;
            if (countRs->next()) totalLogs = countRs->getInt("total");

            if (totalLogs == 0) {
                cout << "No audit logs found.\n";
                pause();
                break;
            }

            PageInfo pageInfo = Paginator::calculatePageInfo(totalLogs, currentPage, 15);

            // Get paginated audit logs
            auto stmt = db.prepare(
                "SELECT a.audit_id, u.username, a.action, a.detail, a.timestamp "
                "FROM audit_logs a LEFT JOIN users u ON a.user_id = u.user_id "
                "ORDER BY a.timestamp DESC LIMIT ? OFFSET ?"
            );
            stmt->setInt(1, Paginator::DEFAULT_PAGE_SIZE);
            stmt->setInt(2, (currentPage - 1) * Paginator::DEFAULT_PAGE_SIZE);

            unique_ptr<sql::ResultSet> rs(stmt->executeQuery());

            cout << left << setw(11) << "Event ID"
                << setw(10) << "User"
                << setw(25) << "Action"
                << setw(45) << "Detail"
                << "Timestamp\n";
            cout << string(110, '-') << "\n";

            int recordCount = 0;
            while (rs->next()) {
                string detail = rs->getString("detail");
                if (detail.length() > 40) {
                    detail = detail.substr(0, 37) + "...";
                }

                string timestamp = rs->getString("timestamp");
                // Format timestamp to show only date and time (remove microseconds if present)
                if (timestamp.length() > 19) {
                    timestamp = timestamp.substr(0, 19);
                }

                cout << left << setw(10) << rs->getInt("audit_id")
                    << setw(10) << (rs->isNull("username") ? "SYSTEM" : rs->getString("username"))
                    << setw(25) << (rs->getString("action").length() > 24 ?
                        rs->getString("action").substr(0, 22) + ".." :
                        rs->getString("action"))
                    << setw(45) << detail
                    << timestamp << "\n";
                recordCount++;
            }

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
            else if (navChoice == '0') {
                break;
            }
            else if (navChoice != 'n' && navChoice != 'p') {
                cout << "Invalid choice. Please try again.\n";
                pause();
            }

        }
        catch (sql::SQLException& e) {
            ErrorHandler::handleSQLException(e, "View audit logs");
            pause();
            break;
        }

    } while (navChoice == 'n' || navChoice == 'p');
}