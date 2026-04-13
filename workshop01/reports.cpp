#include "reports.h"
#include "validation.h"
#include <sstream>
#include <iomanip>

void reportMenu(DB& db) {
    int choice;
    do {
        clearScreen();
        cout << "===== ANALYTICAL REPORT MENU =====\n";
        cout << "1. Incident Summary & Trends (Yearly/Monthly)\n"; 
        cout << "2. Incidents per Threat (Table & Graph)\n";
        cout << "3. Incidents by Severity (Graph)\n";
        cout << "0. Back to Main Menu\n";
        cout << "Choice: ";

        if (!(cin >> choice)) {
            // Handle non-numeric input error
            cout << "Invalid input. Please enter a number.\n";
            cin.clear();
            cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            pause();
            continue;
        }

        if (choice == 0) return;

        clearScreen();

        switch (choice) {

        case 1: { // 1 Summary Section (Trends + Highest Threat Tables)
            try {
                cout << "===== INCIDENT SUMMARY & TRENDS =====\n";

                // --- SECTION A: YEARLY TRENDS ---
                cout << "--- Yearly Trends ---\n";
                auto yearStmt = db.prepare(
                    "SELECT YEAR(reported_at) as y_num, COUNT(*) as cnt "
                    "FROM incidents GROUP BY YEAR(reported_at) ORDER BY YEAR(reported_at) ASC"
                );
                unique_ptr<sql::ResultSet> yearRs(yearStmt->executeQuery());

                if (!yearRs->next()) {
                    cout << "No yearly data available.\n";
                }
                else {
                    yearRs->beforeFirst();
                    int prevYearCount = -1;
                    while (yearRs->next()) {
                        int year = yearRs->getInt("y_num");
                        int curYearCount = yearRs->getInt("cnt");
                        string trendText;

                        if (prevYearCount != -1) {
                            ostringstream ss;
                            if (curYearCount > prevYearCount) {
                                double inc = ((double)(curYearCount - prevYearCount) / prevYearCount) * 100.0;
                                ss << " (+" << (curYearCount - prevYearCount) << " increase "
                                    << fixed << setprecision(1) << inc << "% from previous year)";
                            }
                            else if (curYearCount < prevYearCount) {
                                double dec = ((double)(prevYearCount - curYearCount) / prevYearCount) * 100.0;
                                ss << " (" << (curYearCount - prevYearCount) << " decrease "
                                    << fixed << setprecision(1) << dec << "% from previous year)";
                            }
                            else { ss << " (No change from previous year)"; }
                            trendText = ss.str();
                        }
                        cout << "Year " << year << " : " << curYearCount << " incident(s)" << trendText << "\n";
                        prevYearCount = curYearCount;
                    }
                }
                cout << "\n";

                // --- SECTION B: MONTHLY TRENDS ---
                cout << "--- Monthly Trends ---\n";
                auto trendStmt = db.prepare(
                    "SELECT YEAR(reported_at) AS report_year, MONTH(reported_at) AS report_month_num, "
                    "MONTHNAME(reported_at) AS report_month, COUNT(*) AS total_incidents "
                    "FROM incidents GROUP BY report_year, report_month_num, report_month "
                    "ORDER BY report_year ASC, report_month_num ASC"
                );
                unique_ptr<sql::ResultSet> trendRs(trendStmt->executeQuery());

                if (!trendRs->next()) {
                    cout << "No monthly data available.\n";
                }
                else {
                    trendRs->beforeFirst();
                    int prevMonthCount = -1;
                    while (trendRs->next()) {
                        string month = trendRs->getString("report_month");
                        int year = trendRs->getInt("report_year");
                        int curMonthCount = trendRs->getInt("total_incidents");
                        string trendDetail;

                        if (prevMonthCount != -1) {
                            ostringstream ss;
                            if (curMonthCount > prevMonthCount) {
                                double inc = ((double)(curMonthCount - prevMonthCount) / prevMonthCount) * 100.0;
                                ss << " (+" << (curMonthCount - prevMonthCount) << " increase "
                                    << fixed << setprecision(1) << inc << "% from previous month)";
                            }
                            else if (curMonthCount < prevMonthCount) {
                                double dec = ((double)(prevMonthCount - curMonthCount) / prevMonthCount) * 100.0;
                                ss << " (" << (curMonthCount - prevMonthCount) << " decrease "
                                    << fixed << setprecision(1) << dec << "% from previous month)";
                            }
                            else { ss << " (No change from previous month)"; }
                            trendDetail = ss.str();
                        }
                        cout << left << setw(15) << (month + " " + to_string(year))
                            << ": " << curMonthCount << " incident(s)" << trendDetail << "\n";
                        prevMonthCount = curMonthCount;
                    }
                }
                cout << "\n";

                // --- SECTION C: HIGHEST THREAT IN YEARS ---
                cout << "==== Highest Threat in Years ====\n";
                cout << left << setw(20) << "Year" << setw(20) << "Highest Threat" << "Count\n";
                cout << string(50, '-') << "\n";

                if (yearRs->rowsCount() > 0) {
                    yearRs->beforeFirst();
                    auto topYearThreatStmt = db.prepare(
                        "SELECT t.name, COUNT(*) as cnt FROM incidents i JOIN threats t ON i.threat_id = t.threat_id "
                        "WHERE YEAR(i.reported_at) = ? GROUP BY t.name ORDER BY cnt DESC LIMIT 1"
                    );
                    while (yearRs->next()) {
                        int year = yearRs->getInt("y_num");
                        topYearThreatStmt->setInt(1, year);
                        unique_ptr<sql::ResultSet> tRs(topYearThreatStmt->executeQuery());
                        string topName = "None"; int topCount = 0;
                        if (tRs->next()) { topName = tRs->getString("name"); topCount = tRs->getInt("cnt"); }
                        cout << left << setw(20) << year << setw(20) << topName << topCount << "\n";
                    }
                }
                cout << "\n";

                // --- SECTION D: HIGHEST THREAT IN MONTHS ---
                cout << "==== Highest Threat in Months ====\n";
                cout << left << setw(20) << "Month" << setw(20) << "Highest Threat" << "Count\n";
                cout << string(50, '-') << "\n";

                if (trendRs->rowsCount() > 0) {
                    trendRs->beforeFirst();
                    auto topMonthThreatStmt = db.prepare(
                        "SELECT t.name, COUNT(*) as cnt FROM incidents i JOIN threats t ON i.threat_id = t.threat_id "
                        "WHERE YEAR(i.reported_at) = ? AND MONTH(i.reported_at) = ? GROUP BY t.name ORDER BY cnt DESC LIMIT 1"
                    );
                    while (trendRs->next()) {
                        string month = trendRs->getString("report_month");
                        int year = trendRs->getInt("report_year");
                        int monthNum = trendRs->getInt("report_month_num");
                        topMonthThreatStmt->setInt(1, year); topMonthThreatStmt->setInt(2, monthNum);
                        unique_ptr<sql::ResultSet> threatRs(topMonthThreatStmt->executeQuery());
                        string topName = "None"; int topCount = 0;
                        if (threatRs->next()) { topName = threatRs->getString("name"); topCount = threatRs->getInt("cnt"); }
                        cout << left << setw(20) << (month + " " + to_string(year)) << setw(20) << topName << topCount << "\n";
                    }
                }
                cout << "\n";

                // --- SECTION E: OVERALL STATS (Global Only) ---
                cout << "--- Overall Statistics ---\n";
                auto totalStmt = db.prepare("SELECT COUNT(*) AS total FROM incidents");
                unique_ptr<sql::ResultSet> total(totalStmt->executeQuery());
                if (total->next()) cout << "Total Incidents     : " << total->getInt("total") << "\n";

                auto avgStmt = db.prepare(
                    "SELECT AVG(TIMESTAMPDIFF(HOUR, reported_at, resolved_at)) AS avg_hr FROM incidents WHERE resolved_at IS NOT NULL"
                );
                unique_ptr<sql::ResultSet> avg(avgStmt->executeQuery());
                if (avg->next() && !avg->isNull("avg_hr"))
                    cout << "Global Avg Res Time : " << fixed << setprecision(1) << avg->getDouble("avg_hr") << " hrs\n";
                else
                    cout << "Global Avg Res Time : N/A\n";
            }
            catch (sql::SQLException& e) {
                ErrorHandler::handleSQLException(e, "Incident Summary Report");
            }
            pause();
            break;
        }

        case 2: { // 2 Master Table (Stats) + Monthly Breakdown (With Spacing)
            try {
                // --- SECTION A: MASTER THREAT STATISTICS ---
                cout << "===== THREAT STATISTICS & PERFORMANCE =====\n";
                cout << left << setw(20) << "Threat Type"
                    << setw(10) << "Count"
                    << setw(20) << "Avg Res Time"
                    << "Volume Graph\n";
                cout << string(70, '-') << "\n";

                auto groupStmt = db.prepare(
                    "SELECT t.name AS threat, "
                    "COUNT(i.incident_id) AS cnt, "
                    "AVG(TIMESTAMPDIFF(HOUR, i.reported_at, i.resolved_at)) as avg_hr "
                    "FROM threats t LEFT JOIN incidents i ON t.threat_id = i.threat_id "
                    "GROUP BY t.name ORDER BY cnt DESC"
                );
                unique_ptr<sql::ResultSet> group(groupStmt->executeQuery());

                while (group->next()) {
                    string threat = group->getString("threat");
                    int c = group->getInt("cnt");
                    double avg = 0.0;
                    bool hasAvg = false;

                    if (!group->isNull("avg_hr")) {
                        avg = group->getDouble("avg_hr");
                        hasAvg = true;
                    }

                    cout << left << setw(20) << threat << setw(10) << c;
                    if (hasAvg) {
                        stringstream ss;
                        ss << fixed << setprecision(1) << avg << " hrs";
                        cout << setw(20) << ss.str();
                    }
                    else {
                        cout << setw(20) << "N/A";
                    }
                    cout << string(c, '#') << "\n";
                }
                cout << "\n";

                // --- SECTION B: DETAILED MONTHLY BREAKDOWN (With Visual Spacing) ---
                cout << "===== THREAT BREAKDOWN BY MONTH =====\n";
                cout << left << setw(25) << "Month"
                    << setw(25) << "Threat"
                    << "Count\n";
                cout << string(60, '-') << "\n";

                auto monthThreatStmt = db.prepare(
                    "SELECT YEAR(reported_at) as yr, MONTH(reported_at) as mn, MONTHNAME(reported_at) as mname, "
                    "t.name as threat_name, COUNT(*) as cnt "
                    "FROM incidents i JOIN threats t ON i.threat_id = t.threat_id "
                    "GROUP BY yr, mn, mname, threat_name "
                    "ORDER BY yr DESC, mn DESC, cnt DESC"
                );
                unique_ptr<sql::ResultSet> mtRs(monthThreatStmt->executeQuery());

                if (!mtRs->next()) {
                    cout << "No data available for monthly breakdown.\n";
                }
                else {
                    mtRs->beforeFirst();
                    string lastMonthYear = "";

                    while (mtRs->next()) {
                        string currentMonthYear = mtRs->getString("mname") + " " + to_string(mtRs->getInt("yr"));
                        string displayMonth;

                        if (currentMonthYear != lastMonthYear) {
                            // NEW: Add a blank line separator if this isn't the first group
                            if (!lastMonthYear.empty()) {
                                cout << "\n";
                            }
                            displayMonth = currentMonthYear;
                            lastMonthYear = currentMonthYear;
                        }
                        else {
                            displayMonth = "";
                        }

                        string threat = mtRs->getString("threat_name");
                        int count = mtRs->getInt("cnt");

                        cout << left << setw(25) << displayMonth
                            << setw(25) << threat
                            << count << "\n";
                    }
                }
            }
            catch (sql::SQLException& e) {
                ErrorHandler::handleSQLException(e, "Incidents per Threat Report");
            }
            pause();
            break;
        }

        case 3: { // 3 Visual Chart + Detailed Severity Breakdown
            try {
                // --- SECTION A: VISUAL CHART (Monthly Volume) ---
                cout << "===== INCIDENT VOLUME CHART =====\n";
                auto chartStmt = db.prepare(
                    "SELECT YEAR(reported_at) AS yr, MONTH(reported_at) AS mn, MONTHNAME(reported_at) AS mname, COUNT(*) AS cnt "
                    "FROM incidents "
                    "GROUP BY yr, mn, mname "
                    "ORDER BY yr DESC, mn DESC"
                );
                unique_ptr<sql::ResultSet> chartRs(chartStmt->executeQuery());

                if (!chartRs->next()) {
                    cout << "No data for chart generation.\n";
                }
                else {
                    chartRs->beforeFirst();
                    while (chartRs->next()) {
                        string month = chartRs->getString("mname");
                        int year = chartRs->getInt("yr");
                        int count = chartRs->getInt("cnt");

                        // Create the bar (e.g., #####)
                        string bar = string(count, '#');

                        // Output: October 2025 : #### (4 incidents)
                        cout << left << setw(15) << (month + " " + to_string(year))
                            << ": " << bar << " (" << count << " incidents)\n";
                    }
                }
                cout << "\n"; // Spacing between chart and detail


                // --- SECTION B: DETAILED BREAKDOWN (Year > Month > Severity > Threat) ---
                cout << "===== INCIDENT SEVERITY BREAKDOWN =====\n";

                auto sevStmt = db.prepare(
                    "SELECT YEAR(reported_at) AS yr, MONTH(reported_at) AS mn, MONTHNAME(reported_at) AS mname, "
                    "severity, t.name AS threat_name, COUNT(*) AS cnt "
                    "FROM incidents i JOIN threats t ON i.threat_id = t.threat_id "
                    "GROUP BY yr, mn, mname, severity, threat_name "
                    "ORDER BY yr DESC, mn DESC, severity DESC, cnt DESC"
                );
                unique_ptr<sql::ResultSet> rs(sevStmt->executeQuery());

                if (!rs->next()) {
                    cout << "No data available for breakdown.\n";
                }
                else {
                    rs->beforeFirst();

                    int currentYear = -1;
                    int currentMonth = -1;
                    int currentSev = -1;

                    while (rs->next()) {
                        int rowYear = rs->getInt("yr");
                        int rowMonth = rs->getInt("mn");
                        int rowSev = rs->getInt("severity");
                        string monthName = rs->getString("mname");
                        string threat = rs->getString("threat_name");
                        int count = rs->getInt("cnt");

                        // 1. New Month/Year Header
                        if (rowYear != currentYear || rowMonth != currentMonth) {
                            cout << "\n[" << monthName << " " << rowYear << "]\n";
                            cout << string(40, '-') << "\n";
                            currentYear = rowYear;
                            currentMonth = rowMonth;
                            currentSev = -1;
                        }

                        // 2. New Severity Sub-Header
                        if (rowSev != currentSev) {
                            cout << "  SEVERITY " << rowSev;
                            if (rowSev == 5) cout << " (CRITICAL)";
                            else if (rowSev == 4) cout << " (HIGH)";
                            else if (rowSev == 3) cout << " (MEDIUM)";
                            else if (rowSev <= 2) cout << " (LOW)";
                            cout << ":\n";
                            currentSev = rowSev;
                        }

                        // 3. Threat Detail
                        cout << "    - " << left << setw(20) << threat
                            << ": " << count << " incident(s)\n";
                    }
                }
            }
            catch (sql::SQLException& e) {
                ErrorHandler::handleSQLException(e, "Severity Report");
            }
            pause();
            break;
        }

        default:
            cout << "Invalid choice. Please select a number from the menu.\n";
            pause();
            break;
        }

    } while (choice != 0);
}