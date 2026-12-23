/*
 * ============================================================================
 *  collector.h  -  Collector Module (NEW)
 *  EcoLoop - Smart City Waste Management & Recycling Marketplace System
 * ----------------------------------------------------------------------------
 *  A collector is a field worker created by the admin. The collector goes to
 *  the citizen, weighs the waste, and confirms the REAL weight in the system.
 *  The collector only weighs and marks the waste as Collected.
 *  The ADMIN then compares both weights and approves; points are given at approval.
 *  Contains: collector login, my tasks, confirm collection, Collector Panel menu.
 *  Depends on: common.h
 * ============================================================================
 */

#pragma once
#include "common.h"


// Returns the index of the logged-in collector, or -1.
inline int collectorLogin() {
    printHeader("COLLECTOR LOGIN");
    for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; ++attempt) {
        string username = readLine("Username (or C to cancel): ");
        if (isCancel(username)) { cout << "Login cancelled.\n"; return -1; }
        string password = readLine("Password: ");
        int idx = findCollectorByUsername(username);
        if (idx >= 0 && db.collectors[idx].password == password) {
            cout << "Login successful!\n";
            return idx;
        }
        cout << "Incorrect username or password! (" << attempt << "/" << MAX_LOGIN_ATTEMPTS << ")\n";
    }
    cout << "Too many failed attempts. Returning to main menu.\n";
    return -1;
}

// Reports that are assigned to this collector and not finished yet.
inline vector<int> myTasks(const string& collectorId) {
    vector<int> rows;
    for (size_t i = 0; i < db.reports.size(); ++i)
        if (db.reports[i].collectorId == collectorId && db.reports[i].status == STATUS_ASSIGNED)
            rows.push_back(static_cast<int>(i));
    return rows;
}

inline void viewMyTasks(int ci) {
    printHeader("MY PICKUP TASKS");
    vector<int> rows = myTasks(db.collectors[ci].collectorId);
    if (rows.empty()) { cout << "No pickup tasks assigned to you.\n"; return; }
    for (size_t i = 0; i < rows.size(); ++i) {
        const Report& r = db.reports[rows[i]];
        cout << r.reportId << " | " << r.citizenName << " (" << r.sourceType << ", " << r.phone << ")\n"
             << "    Ward " << r.ward << ", " << r.location << "\n"
             << "    " << r.category << ", reported weight " << formatKg(r.weightGrams) << " KG\n";
    }
    cout << rows.size() << " task(s).\n";
}

// The collector weighs the waste and enters the real weight (status -> Collected).
// No points are given here: the admin approves the report later.
inline void confirmCollection(int ci) {
    printHeader("MARK AS COLLECTED");
    viewMyTasks(ci);
    if (myTasks(db.collectors[ci].collectorId).empty()) return;
    string id;
    if (!askText("\nEnter Report ID you collected (or C to cancel): ", id)) { cout << "Cancelled.\n"; return; }
    int ri = findReport(id);
    if (ri < 0 || db.reports[ri].collectorId != db.collectors[ci].collectorId || db.reports[ri].status != STATUS_ASSIGNED) {
        cout << "[Error] This report is not one of your assigned tasks.\n";
        return;
    }
    Report& r = db.reports[ri];
    long long grams;
    if (!askWeight("Real weight in KG [Enter = " + formatKg(r.weightGrams) + "]: ", grams, r.weightGrams)) { cout << "Cancelled.\n"; return; }

    int cat = categoryIndex(r.category);
    cout << "\nApprox. weight   : " << formatKg(r.weightGrams) << " KG (citizen estimate)\n";
    cout << "Collected weight : " << formatKg(grams) << " KG (you)\n";
    cout << "Treatment        : " << (isSpecializedCategory(cat) ? "Specialized treatment (no points)" : "Recyclable") << "\n";
    if (!askYesNo("Mark as Collected and send to admin for approval? (y/n): ")) { cout << "Cancelled. Nothing was changed.\n"; return; }

    Database backup = db;
    Report& rr = db.reports[ri];
    rr.status = STATUS_COLLECTED;
    rr.confirmedGrams = grams;
    rr.specialized = isSpecializedCategory(cat) ? 1 : 0;
    if (!commitChanges(backup)) return;
    cout << "\nReport " << rr.reportId << " marked as Collected. Waiting for admin approval.\n";
}

inline void collectorPanel(int ci) {
    while (true) {
        printHeader("COLLECTOR PANEL");
        cout << "Welcome, " << db.collectors[ci].name << "\n\n1. My Pickup Tasks\n2. Mark as Collected (enter real weight)\n0. Logout\n\n";
        int choice = readChoice("Enter your choice: ");
        switch (choice) {
            case 1: viewMyTasks(ci); waitForEnter(); break;
            case 2: confirmCollection(ci); waitForEnter(); break;
            case 0: cout << "Logged out successfully.\n"; return;
            default: cout << "Invalid choice. Please enter a number from the menu.\n"; waitForEnter(); break;
        }
    }
}
