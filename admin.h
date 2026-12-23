/*
 * ============================================================================
 *  admin.h  -  Member 3 (Admin Module)
 *  EcoLoop - Smart City Waste Management & Recycling Marketplace System
 * ----------------------------------------------------------------------------
 *  Contains: admin login (admin.txt), view/search reports, assign collectors,
 *  collector accounts, citizens list, inventory, recycling, marketplace management,
 *  orders, transactions, dashboard, and the Admin Panel menu.
 *  Depends on: common.h
 * ============================================================================
 */

#pragma once
#include "common.h"


// ----------------------------------------------------------------------------
// ADMIN: login (preserved from the original project; separate from citizens)
// ----------------------------------------------------------------------------
inline bool firstTimeSetup() {
    printHeader("ADMIN FIRST-TIME SETUP");
    cout << "No admin password found. Create one (min " << MIN_PASSWORD_LENGTH << " characters, or 0 to cancel).\n";
    while (true) {
        string p1 = readLine("Set new password: ");
        if (p1 == "0") { cout << "Setup cancelled.\n"; return false; }
        if (p1.size() < MIN_PASSWORD_LENGTH) { cout << "  [Error] Password must be at least " << MIN_PASSWORD_LENGTH << " characters.\n"; continue; }
        string p2 = readLine("Confirm password: ");
        if (p1 != p2) { cout << "  [Error] Passwords do not match. Try again.\n"; continue; }
        if (!savePassword(p1)) { cout << "  [Error] Could not save " << ADMIN_FILE << ".\n"; return false; }
        cout << "Password saved successfully!\n";
        return true;
    }
}

inline bool adminLogin() {
    string stored;
    if (!loadPassword(stored)) {
        if (!firstTimeSetup()) return false;
        if (!loadPassword(stored)) return false;
    }
    printHeader("ADMIN LOGIN");
    for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; ++attempt) {
        string entered = readLine("Enter admin password (or 0 to cancel): ");
        if (entered == "0") { cout << "Login cancelled.\n"; return false; }
        if (entered == stored) { cout << "Login successful!\n"; return true; }
        cout << "Incorrect password! (" << attempt << "/" << MAX_LOGIN_ATTEMPTS << ")\n";
    }
    cout << "Too many failed attempts. Returning to main menu.\n";
    return false;
}

// ----------------------------------------------------------------------------
// ADMIN: reports
// ----------------------------------------------------------------------------
inline void viewAllReports() {
    printHeader("ALL WASTE REPORTS");
    if (db.reports.empty()) { cout << "No reports have been submitted yet.\n"; return; }
    vector<int> rows;
    for (size_t i = 0; i < db.reports.size(); ++i) rows.push_back(static_cast<int>(i));
    printReportTableAdmin(rows);
}

inline void viewPendingReports() {
    printHeader("PENDING REPORTS");
    vector<int> rows;
    for (size_t i = 0; i < db.reports.size(); ++i)
        if (db.reports[i].status == STATUS_PENDING) rows.push_back(static_cast<int>(i));
    if (rows.empty()) { cout << "No pending reports.\n"; return; }
    printReportTableAdmin(rows);
}

inline void searchReports() {
    printHeader("SEARCH WASTE REPORTS");
    cout << "1. By Ward\n2. By Report ID\n3. By Citizen Username\n4. By Waste Category\n5. By Status\n0. Back\n\n";
    int mode = readChoice("Search by: ");
    if (mode == 0) return;
    if (mode < 1 || mode > 5) { cout << "Invalid choice.\n"; return; }
    string key;
    if (!askText("Enter search text (or C to cancel): ", key)) { cout << "Cancelled.\n"; return; }
    string k = toLower(key);

    vector<int> rows;
    for (size_t i = 0; i < db.reports.size(); ++i) {
        const Report& r = db.reports[i];
        bool match = false;
        if (mode == 1) match = toLower(r.ward) == k;
        else if (mode == 2) match = toLower(r.reportId) == k;
        else if (mode == 3) match = toLower(r.username) == k;
        else if (mode == 4) match = toLower(r.category).find(k) != string::npos;
        else match = toLower(r.status) == k;
        if (match) rows.push_back(static_cast<int>(i));
    }
    if (rows.empty()) { cout << "No reports found for '" << key << "'.\n"; return; }
    printReportTableAdmin(rows);
}


// Any other change is invalid, so points can never be rewarded twice.
// ----------------------------------------------------------------------------
// ADMIN: collector accounts (collectors cannot register themselves)
// ----------------------------------------------------------------------------
inline void viewCollectors() {
    printHeader("COLLECTORS");
    if (db.collectors.empty()) { cout << "No collectors yet.\n"; return; }
    cout << left << setw(9) << "ID" << setw(16) << "Username" << setw(20) << "Name" << setw(16) << "Phone" << "\n"
         << string(61, '-') << "\n";
    for (size_t i = 0; i < db.collectors.size(); ++i) {
        const Collector& c = db.collectors[i];
        cout << left << setw(9) << c.collectorId << setw(16) << fit(c.username, 15) << setw(20) << fit(c.name, 19)
             << setw(16) << fit(c.phone, 15) << "\n";
    }
    cout << string(61, '-') << "\n" << db.collectors.size() << " collector(s).\n";
}

inline void addCollector() {
    printHeader("ADD NEW COLLECTOR");
    cout << "Type C at any prompt to cancel.\n\n";
    Collector c;
    if (!askText("Full Name: ", c.name, 2)) { cout << "Cancelled.\n"; return; }
    while (true) {
        if (!askText("Username (3-20 letters, digits or _): ", c.username)) { cout << "Cancelled.\n"; return; }
        if (!isValidUsername(c.username)) cout << "  [Error] Username must be 3-20 characters: letters, digits or underscore only.\n";
        else if (findCollectorByUsername(c.username) >= 0) cout << "  [Error] This username is already taken.\n";
        else break;
    }
    while (true) {
        if (!askText("Password (min 4 characters): ", c.password)) { cout << "Cancelled.\n"; return; }
        if (c.password.size() >= MIN_PASSWORD_LENGTH) break;
        cout << "  [Error] Password must be at least 4 characters.\n";
    }
    while (true) {
        if (!askText("Phone Number: ", c.phone)) { cout << "Cancelled.\n"; return; }
        if (isValidPhone(c.phone)) break;
        cout << "  [Error] Invalid phone number (use 7-15 digits).\n";
    }
    c.collectorId = newCollectorId();
    Database backup = db;
    db.collectors.push_back(c);
    if (!commitChanges(backup)) return;
    cout << "\nCollector created. ID: " << c.collectorId << "\n";
}

// The admin does NOT weigh waste or give points. The admin only hands a pending
// report to a collector (or rejects it). The collector weighs it, then the admin approves it.
inline void assignOrRejectReport() {
    printHeader("ASSIGN COLLECTOR / REJECT REPORT");
    string id;
    if (!askText("Enter Report ID (or C to cancel): ", id)) { cout << "Cancelled.\n"; return; }
    int ri = findReport(id);
    if (ri < 0) { cout << "[Error] Report not found.\n"; return; }
    showReportDetails(db.reports[ri]);
    if (db.reports[ri].status != STATUS_PENDING) {
        cout << "[Error] Only Pending reports can be assigned or rejected. This one is '" << db.reports[ri].status << "'.\n";
        return;
    }
    cout << "\n1. Assign a collector\n2. Reject report (no points)\n0. Cancel\n\n";
    int choice = readChoice("Enter your choice: ");
    if (choice == 1) {
        if (db.collectors.empty()) { cout << "[Error] No collectors yet. Add one from the Admin Panel first.\n"; return; }
        viewCollectors();
        string cid;
        if (!askText("Collector ID (or C to cancel): ", cid)) { cout << "Cancelled.\n"; return; }
        int ci = findCollectorById(cid);
        if (ci < 0) { cout << "[Error] Collector not found.\n"; return; }
        Database backup = db;
        db.reports[ri].collectorId = db.collectors[ci].collectorId;
        db.reports[ri].status = STATUS_ASSIGNED;
        if (!commitChanges(backup)) return;
        cout << "Report " << db.reports[ri].reportId << " assigned to " << db.collectors[ci].name << ".\n";
    } else if (choice == 2) {
        if (!askYesNo("Reject this report? (y/n): ")) { cout << "Cancelled. Nothing was changed.\n"; return; }
        Database backup = db;
        db.reports[ri].status = STATUS_REJECTED;
        if (!commitChanges(backup)) return;
        cout << "Report " << db.reports[ri].reportId << " rejected. No points awarded.\n";
    } else {
        cout << "Cancelled. Nothing was changed.\n";
    }
}

// ----------------------------------------------------------------------------
// ADMIN: approve collected reports (the admin compares both weights)
// ----------------------------------------------------------------------------
inline void viewCollectedReports() {
    printHeader("COLLECTED REPORTS (WAITING FOR APPROVAL)");
    vector<int> rows;
    for (size_t i = 0; i < db.reports.size(); ++i)
        if (db.reports[i].status == STATUS_COLLECTED) rows.push_back(static_cast<int>(i));
    if (rows.empty()) { cout << "No collected reports are waiting for approval.\n"; return; }
    printReportTableAdmin(rows);
}

// Collected -> Approved (points are given, only once) or Collected -> Rejected (no points).
inline void approveReport() {
    printHeader("APPROVE COLLECTED REPORT");
    string id;
    if (!askText("Enter Report ID (or C to cancel): ", id)) { cout << "Cancelled.\n"; return; }
    int ri = findReport(id);
    if (ri < 0) { cout << "[Error] Report not found.\n"; return; }
    showReportDetails(db.reports[ri]);
    if (db.reports[ri].status != STATUS_COLLECTED) {
        cout << "[Error] Only Collected reports can be approved. This one is '" << db.reports[ri].status << "'.\n";
        return;
    }
    if (db.reports[ri].pointsAwarded == 1) {
        cout << "[Error] Points were already awarded for this report. No further change allowed.\n";
        return;
    }
    cout << "\nApprox. weight   : " << formatKg(db.reports[ri].weightGrams) << " KG (citizen estimate)\n";
    cout << "Collected weight : " << formatKg(db.reports[ri].confirmedGrams) << " KG (collector)\n";
    cout << "\n1. Approve (give points)\n2. Reject (no points)\n0. Cancel\n\n";
    int choice = readChoice("Enter your choice: ");
    if (choice == 0) { cout << "Cancelled. Nothing was changed.\n"; return; }
    if (choice != 1 && choice != 2) { cout << "Invalid choice.\n"; return; }

    if (choice == 2) {
        if (!askYesNo("Reject this report? (y/n): ")) { cout << "Cancelled. Nothing was changed.\n"; return; }
        Database backup = db;
        db.reports[ri].status = STATUS_REJECTED;
        if (!commitChanges(backup)) return;
        cout << "Report " << db.reports[ri].reportId << " rejected. No points awarded.\n";
        return;
    }

    int cat = categoryIndex(db.reports[ri].category);
    long long grams = db.reports[ri].confirmedGrams;
    long long points = calcPoints(grams, cat);  // 0 for medical / industrial waste
    int ui = findUserById(db.reports[ri].userId);
    if (ui < 0) {
        points = 0;
        cout << "Note: this report has no citizen account, so no points can be awarded.\n";
    }
    cout << "\nPoints to award  : " << points << " (" << CATEGORY_RATES[cat] << " x " << formatKg(grams) << " KG, rounded down)\n";
    if (!askYesNo("Approve this report? (y/n): ")) { cout << "Cancelled. Nothing was changed.\n"; return; }

    Database backup = db;
    Report& r = db.reports[ri];
    r.status = STATUS_APPROVED;
    r.awardedPoints = points;
    r.pointsAwarded = 1;  // set together with the reward, so it can never be rewarded twice
    if (ui >= 0 && points > 0) {
        db.users[ui].points += points;
        string txnId;
        addTransaction(r.userId, TYPE_EARNED, r.reportId, points, 0, "-", "-", db.users[ui].points, "Success", txnId);
    }
    if (!commitChanges(backup)) return;
    cout << "\nReport " << db.reports[ri].reportId << " approved.\n";
    if (ui >= 0 && points > 0)
        cout << points << " points added to " << db.users[ui].name << ". New balance: " << db.users[ui].points << "\n";
    else cout << "No points for this category.\n";
}

inline void viewCitizens() {
    printHeader("REGISTERED CITIZENS");
    if (db.users.empty()) { cout << "No citizens registered yet.\n"; return; }
    cout << left << setw(9) << "User ID" << setw(16) << "Username" << setw(20) << "Name" << setw(16) << "Phone"
         << setw(10) << "Type" << right << setw(8) << "Points" << "\n" << string(79, '-') << "\n";
    for (size_t i = 0; i < db.users.size(); ++i) {
        const User& u = db.users[i];  // passwords are never displayed
        cout << left << setw(9) << u.userId << setw(16) << fit(u.username, 15) << setw(20) << fit(u.name, 19)
             << setw(16) << fit(u.phone, 15) << setw(10) << u.sourceType << right << setw(8) << u.points << "\n";
    }
    cout << string(79, '-') << "\n" << db.users.size() << " citizen(s).\n";
}

inline void viewInventory() {
    printHeader("COLLECTED WASTE INVENTORY");
    showInventoryTable();
}

// ----------------------------------------------------------------------------
// ADMIN: recycling
// ----------------------------------------------------------------------------
inline void showRecyclingSuggestions(int ci) {
    cout << "Suggested product: ";
    if (ci == 0) cout << "Recycled Notebook (paper)\n";
    else if (ci == 1) cout << "Organic Fertilizer\n";
    else cout << "Plastic Flower Pot\n";
}

inline void recycleWaste() {
    printHeader("RECYCLE WASTE & CREATE PRODUCTS");
    showInventoryTable();
    cout << "\nType C at any prompt to cancel.\n";
    long long cat;
    cout << "Categories: 1 Paper, 2 Organic, 3 Plastic\n";
    if (!askNumber("Select category to recycle (1-3): ", cat, 1, NUM_CATEGORIES)) {
        cout << "Cancelled.\n";
        return;
    }
    int ci = static_cast<int>(cat) - 1;
    if (isSpecializedCategory(ci)) {
        cout << "[Error] Medical and industrial waste need specialized treatment and cannot be converted into consumer products.\n";
        return;
    }
    long long available = availableGrams(ci);
    if (available <= 0) { cout << "[Error] No recyclable " << CATEGORY_NAMES[ci] << " is available.\n"; return; }
    cout << "Available " << CATEGORY_NAMES[ci] << ": " << formatKg(available) << " KG\n";
    showRecyclingSuggestions(ci);

    long long used;
    while (true) {
        if (!askWeight("Amount of waste to use for recycling (KG): ", used)) { cout << "Cancelled.\n"; return; }
        if (used > available) {
            cout << "  [Error] Not enough waste. Only " << formatKg(available) << " KG is available.\n";
            continue;
        }
        break;
    }
    string name;
    long long qty, price, disc;
    if (!askText("Resulting product name: ", name, 2)) { cout << "Cancelled.\n"; return; }
    if (!askNumber("Quantity of products produced: ", qty, 1, MAX_QUANTITY)) { cout << "Cancelled.\n"; return; }
    if (!askNumber("Product price in points (1-1000000): ", price, 1, MAX_PRICE)) { cout << "Cancelled.\n"; return; }
    if (!askNumber("Discount for citizens in % (0-" + to_string(MAX_DISCOUNT_PERCENT) + ", e.g. 10 or 20): ", disc, 0, MAX_DISCOUNT_PERCENT)) { cout << "Cancelled.\n"; return; }

    cout << "\nWaste used : " << formatKg(used) << " KG of " << CATEGORY_NAMES[ci] << "\n";
    cout << "Product    : " << name << " x " << qty << " at " << price << " points each, " << disc << "% discount\n";
    if (!askYesNo("Confirm recycling? (y/n): ")) { cout << "Cancelled. Nothing was changed.\n"; return; }

    Database backup = db;
    // If the same product (same name and source material) exists, add to its stock.
    int pi = -1;
    for (size_t i = 0; i < db.products.size(); ++i)
        if (toLower(db.products[i].name) == toLower(name) && db.products[i].category == CATEGORY_NAMES[ci]) pi = static_cast<int>(i);
    if (pi >= 0) {
        db.products[pi].stock += qty;
        db.products[pi].price = price;
        db.products[pi].discountPercent = static_cast<int>(disc);
        db.products[pi].active = 1;
    } else {
        Product p;
        p.productId = newProductId();
        p.name = name; p.category = CATEGORY_NAMES[ci]; p.price = price; p.stock = qty; p.active = 1; p.discountPercent = static_cast<int>(disc);
        db.products.push_back(p);
        pi = static_cast<int>(db.products.size()) - 1;
    }
    Recycling rec;
    rec.recId = newRecyclingId();
    rec.category = CATEGORY_NAMES[ci]; rec.usedGrams = used; rec.productId = db.products[pi].productId;
    rec.productName = db.products[pi].name; rec.quantity = qty; rec.price = price; rec.dateTime = currentDateTime();
    db.recycling.push_back(rec);
    if (!commitChanges(backup)) return;

    cout << "\nRecycling saved (" << rec.recId << "). Product " << db.products[pi].productId << " '"
         << db.products[pi].name << "' now has " << db.products[pi].stock << " in stock in the marketplace.\n";
    cout << "Remaining unprocessed " << CATEGORY_NAMES[ci] << ": " << formatKg(availableGrams(ci)) << " KG\n";
}

inline void viewRecyclingHistory() {
    printHeader("RECYCLING HISTORY");
    if (db.recycling.empty()) { cout << "No recycling has been done yet.\n"; return; }
    cout << left << setw(8) << "ID" << setw(20) << "Date & Time" << setw(22) << "Waste Category" << right
         << setw(11) << "Used (KG)" << "  " << left << setw(7) << "Prod" << setw(22) << "Product" << right << setw(6) << "Qty"
         << setw(8) << "Price" << "\n" << string(104, '-') << "\n";
    long long totalUsed = 0;
    for (size_t i = 0; i < db.recycling.size(); ++i) {
        const Recycling& r = db.recycling[i];
        cout << left << setw(8) << r.recId << setw(20) << r.dateTime << setw(22) << fit(r.category, 21) << right
             << setw(11) << formatKg(r.usedGrams) << "  " << left << setw(7) << r.productId << setw(22)
             << fit(r.productName, 21) << right << setw(6) << r.quantity << setw(8) << r.price << "\n";
        totalUsed += r.usedGrams;
    }
    cout << string(104, '-') << "\nTotal waste recycled: " << formatKg(totalUsed) << " KG\n";
    cout << "\nRemaining unprocessed waste by category:\n";
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        if (!isSpecializedCategory(i)) cout << "  " << left << setw(24) << CATEGORY_NAMES[i] << formatKg(availableGrams(i)) << " KG\n";
}

// ----------------------------------------------------------------------------
// ADMIN: marketplace management
// ----------------------------------------------------------------------------
inline void addProductManually() {
    printHeader("ADD NEW PRODUCT");
    cout << "New products start with 0 stock. Stock is added through 'Recycle Waste'.\n";
    cout << "Type C at any prompt to cancel.\n";
    string name;
    long long cat, price;
    if (!askText("Product name: ", name, 2)) { cout << "Cancelled.\n"; return; }
    showCategoryTable();
    if (!askNumber("Source material (1-3): ", cat, 1, NUM_CATEGORIES)) { cout << "Cancelled.\n"; return; }
    if (isSpecializedCategory(static_cast<int>(cat) - 1)) {
        cout << "[Error] Medical and industrial waste cannot be used for consumer products.\n";
        return;
    }
    if (!askNumber("Price in points (1-1000000): ", price, 1, MAX_PRICE)) { cout << "Cancelled.\n"; return; }
    long long disc;
    if (!askNumber("Discount for citizens in % (0-" + to_string(MAX_DISCOUNT_PERCENT) + ", e.g. 10 or 20): ", disc, 0, MAX_DISCOUNT_PERCENT)) { cout << "Cancelled.\n"; return; }

    Database backup = db;
    Product p;
    p.productId = newProductId();
    p.name = name; p.category = CATEGORY_NAMES[cat - 1]; p.price = price; p.stock = 0; p.active = 1; p.discountPercent = static_cast<int>(disc);
    db.products.push_back(p);
    if (!commitChanges(backup)) return;
    cout << "Product " << p.productId << " '" << p.name << "' added with 0 stock.\n";
}

inline void updateProduct() {
    printHeader("UPDATE PRODUCT");
    printProductTable(true);
    string id;
    if (!askText("Enter Product ID (or C to cancel): ", id)) { cout << "Cancelled.\n"; return; }
    int pi = findProduct(id);
    if (pi < 0) { cout << "[Error] Invalid Product ID.\n"; return; }

    string newName = db.products[pi].name;
    long long newPrice = db.products[pi].price;
    while (true) {
        string v = readLine("New name [Enter = keep '" + db.products[pi].name + "']: ");
        if (v.empty()) break;
        if (hasDelimiter(v)) { cout << "  [Error] The character '|' is not allowed.\n"; continue; }
        if (v.size() < 2) { cout << "  [Error] Name is too short.\n"; continue; }
        newName = v;
        break;
    }
    while (true) {
        string v = readLine("New price in points [Enter = keep " + to_string(db.products[pi].price) + "]: ");
        if (v.empty()) break;
        long long n;
        if (parseInteger(v, n) && n >= 1 && n <= MAX_PRICE) { newPrice = n; break; }
        cout << "  [Error] Price must be a whole number between 1 and " << MAX_PRICE << " (no negatives).\n";
    }
    long long newDisc = db.products[pi].discountPercent;
    while (true) {
        string v = readLine("New discount % (0-" + to_string(MAX_DISCOUNT_PERCENT) + ") [Enter = keep " + to_string(db.products[pi].discountPercent) + "%]: ");
        if (v.empty()) break;
        long long n;
        if (parseInteger(v, n) && n >= 0 && n <= MAX_DISCOUNT_PERCENT) { newDisc = n; break; }
        cout << "  [Error] Discount must be a whole number between 0 and " << MAX_DISCOUNT_PERCENT << ".\n";
    }
    Database backup = db;
    db.products[pi].name = newName;
    db.products[pi].price = newPrice;
    db.products[pi].discountPercent = static_cast<int>(newDisc);
    if (!commitChanges(backup)) return;
    cout << "Product updated: " << newName << " - " << newPrice << " points, discount " << newDisc << "%.\n";
}

inline void toggleProduct() {
    printHeader("DEACTIVATE / REACTIVATE PRODUCT");
    printProductTable(true);
    string id;
    if (!askText("Enter Product ID (or C to cancel): ", id)) { cout << "Cancelled.\n"; return; }
    int pi = findProduct(id);
    if (pi < 0) { cout << "[Error] Invalid Product ID.\n"; return; }
    bool turnOff = db.products[pi].active == 1;
    if (!askYesNo(string(turnOff ? "Deactivate " : "Reactivate ") + db.products[pi].name + "? (y/n): ")) {
        cout << "Cancelled. Nothing was changed.\n";
        return;
    }
    Database backup = db;
    db.products[pi].active = turnOff ? 0 : 1;
    if (!commitChanges(backup)) return;
    cout << "Product is now " << (turnOff ? "inactive (hidden from the marketplace)." : "active.") << "\n";
}

inline void manageMarketplace() {
    while (true) {
        printHeader("MANAGE MARKETPLACE");
        cout << "1. View All Products\n2. Add New Product\n3. Update Product Name / Price / Discount\n"
                "4. Deactivate / Reactivate Product\n0. Back\n\n";
        int choice = readChoice("Enter your choice: ");
        switch (choice) {
            case 1: printProductTable(true); waitForEnter(); break;
            case 2: addProductManually(); waitForEnter(); break;
            case 3: updateProduct(); waitForEnter(); break;
            case 4: toggleProduct(); waitForEnter(); break;
            case 0: return;
            default: cout << "Invalid choice.\n"; waitForEnter(); break;
        }
    }
}

// ----------------------------------------------------------------------------
// ADMIN: orders, withdrawals, transactions
// ----------------------------------------------------------------------------
inline void viewAllOrders() {
    printHeader("CUSTOMER ORDERS");
    vector<int> rows;
    for (size_t i = 0; i < db.orders.size(); ++i) rows.push_back(static_cast<int>(i));
    printOrderTable(rows, true);
}

inline void viewWithdrawals() {
    printHeader("MONEY WITHDRAWALS (SIMULATION)");
    vector<int> rows;
    for (size_t i = 0; i < db.transactions.size(); ++i)
        if (db.transactions[i].type == TYPE_WITHDRAW) rows.push_back(static_cast<int>(i));
    printTransactionTable(rows, true);
}

inline void viewAllTransactions() {
    printHeader("ALL POINT TRANSACTIONS");
    vector<int> rows;
    for (size_t i = 0; i < db.transactions.size(); ++i) rows.push_back(static_cast<int>(i));
    printTransactionTable(rows, true);
}

// ----------------------------------------------------------------------------
// ADMIN: dashboard (every number is calculated from the saved records)
// ----------------------------------------------------------------------------
inline void viewDashboard() {
    printHeader("SYSTEM DASHBOARD");

    // ---- waste management ----
    int accounts[3] = {0, 0, 0};
    for (size_t i = 0; i < db.users.size(); ++i)
        for (int s = 0; s < 3; ++s)
            if (db.users[i].sourceType == SOURCE_NAMES[s]) ++accounts[s];

    size_t pending = 0, assigned = 0, collected = 0, cleaned = 0, rejected = 0;
    long long sourceGrams[3] = {0, 0, 0};
    long long totalCollected = 0;
    for (size_t i = 0; i < db.reports.size(); ++i) {
        const Report& r = db.reports[i];
        if (r.status == STATUS_PENDING) ++pending;
        else if (r.status == STATUS_ASSIGNED) ++assigned;
        else if (r.status == STATUS_COLLECTED) ++collected;
        else if (r.status == STATUS_REJECTED) ++rejected;
        else {
            ++cleaned;
            totalCollected += r.confirmedGrams;
            for (int s = 0; s < 3; ++s)
                if (r.sourceType == SOURCE_NAMES[s]) sourceGrams[s] += r.confirmedGrams;
        }
    }
    size_t total = db.reports.size();
    double percent = (total == 0) ? 0.0 : 100.0 * static_cast<double>(cleaned) / static_cast<double>(total);

    cout << "\n--- WASTE MANAGEMENT STATISTICS ---\n";
    cout << "Total registered citizens : " << db.users.size() << "\n";
    cout << "Total collectors          : " << db.collectors.size() << "\n";
    cout << "  Home accounts           : " << accounts[0] << "\n";
    cout << "  Hospital accounts       : " << accounts[1] << "\n";
    cout << "  Industry accounts       : " << accounts[2] << "\n";
    cout << "Total submitted reports   : " << total << "\n";
    cout << "  Pending                 : " << pending << "\n";
    cout << "  Assigned to collector   : " << assigned << "\n";
    cout << "  Collected (to approve)  : " << collected << "\n";
    cout << "  Approved                : " << cleaned << "\n";
    cout << "  Rejected                : " << rejected << "\n";
    cout << "Report resolution rate    : " << fixed << setprecision(2) << percent << "% (Approved / Total)\n";
    cout.unsetf(ios::floatfield);
    cout << "Total waste collected     : " << formatKg(totalCollected) << " KG\n";
    cout << "Category-wise collected waste:\n";
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        cout << "  " << left << setw(24) << CATEGORY_NAMES[i] << right << setw(12)
             << formatKg(collectedGrams(i, false) + collectedGrams(i, true)) << " KG\n";
    cout << "Source-wise collected waste:\n";
    for (int s = 0; s < 3; ++s)
        cout << "  " << left << setw(24) << SOURCE_NAMES[s] << right << setw(12) << formatKg(sourceGrams[s]) << " KG\n";

    // ---- recycling ----
    long long recycled = 0, remaining = 0, special = 0, produced = 0, sold = 0, stock = 0;
    for (int i = 0; i < NUM_CATEGORIES; ++i) {
        recycled += recycledGrams(i);
        remaining += availableGrams(i);
        special += collectedGrams(i, true);
    }
    for (size_t i = 0; i < db.recycling.size(); ++i) produced += db.recycling[i].quantity;
    for (size_t i = 0; i < db.orders.size(); ++i) sold += db.orders[i].quantity;
    int availableProducts = 0;
    for (size_t i = 0; i < db.products.size(); ++i) {
        stock += db.products[i].stock;
        if (db.products[i].active && db.products[i].stock > 0) ++availableProducts;
    }
    cout << "\n--- RECYCLING STATISTICS ---\n";
    cout << "Total waste recycled            : " << formatKg(recycled) << " KG\n";
    cout << "Remaining recyclable waste      : " << formatKg(remaining) << " KG\n";
    cout << "Waste needing special treatment : " << formatKg(special) << " KG\n";
    cout << "Total recycled products produced: " << produced << "\n";
    cout << "Products available (in stock)   : " << availableProducts << "\n";
    cout << "Total products sold             : " << sold << "\n";
    cout << "Total remaining product stock   : " << stock << "\n";

    // ---- points ----
    long long distributed = sumPoints("", TYPE_EARNED), spent = sumPoints("", TYPE_PURCHASE), citizenPoints = 0;
    for (size_t i = 0; i < db.users.size(); ++i) citizenPoints += db.users[i].points;
    cout << "\n--- POINTS STATISTICS ---\n";
    cout << "Total points distributed        : " << distributed << "\n";
    cout << "Total points spent on products  : " << spent << "\n";
    cout << "Total remaining citizen points  : " << citizenPoints << "\n";
    cout << "Total customer orders           : " << db.orders.size() << "\n";
}

inline void adminPanel() {
    while (true) {
        printHeader("ADMIN PANEL");
        cout << "1. View All Waste Reports\n2. View Pending Reports\n3. Search Waste Reports\n"
                "4. Assign Collector / Reject Report\n5. View Registered Citizens\n"
                "6. View Collected Waste Inventory\n7. Recycle Waste and Create Products\n"
                "8. Manage Marketplace Products\n9. View Recycling History\n10. View Customer Orders\n"
                "11. View All Point Transactions\n12. View System Dashboard\n"
                "13. Add Collector\n14. View Collectors\n15. Approve Collected Reports\n16. View Money Withdrawals\n0. Logout\n\n";
        int choice = readChoice("Enter your choice: ");
        switch (choice) {
            case 1: viewAllReports(); waitForEnter(); break;
            case 2: viewPendingReports(); waitForEnter(); break;
            case 3: searchReports(); waitForEnter(); break;
            case 4: assignOrRejectReport(); waitForEnter(); break;
            case 5: viewCitizens(); waitForEnter(); break;
            case 6: viewInventory(); waitForEnter(); break;
            case 7: recycleWaste(); waitForEnter(); break;
            case 8: manageMarketplace(); break;
            case 9: viewRecyclingHistory(); waitForEnter(); break;
            case 10: viewAllOrders(); waitForEnter(); break;
            case 11: viewAllTransactions(); waitForEnter(); break;
            case 12: viewDashboard(); waitForEnter(); break;
            case 13: addCollector(); waitForEnter(); break;
            case 14: viewCollectors(); waitForEnter(); break;
            case 15: viewCollectedReports(); approveReport(); waitForEnter(); break;
            case 16: viewWithdrawals(); waitForEnter(); break;
            case 0: cout << "Logged out successfully.\n"; return;
            default: cout << "Invalid choice. Please enter a number from the menu.\n"; waitForEnter(); break;
        }
    }
}
