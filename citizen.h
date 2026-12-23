/*
 * ============================================================================
 *  citizen.h  -  Member 2 (Citizen Module)
 *  EcoLoop - Smart City Waste Management & Recycling Marketplace System
 * ----------------------------------------------------------------------------
 *  Contains: citizen registration, login, submit/view/track reports, profile,
 *  points wallet, marketplace, purchase,
 *  purchase and transaction history, and the Citizen Panel menu.
 *  Depends on: common.h
 * ============================================================================
 */

#pragma once
#include "common.h"


// ----------------------------------------------------------------------------
// CITIZEN: registration and login
// ----------------------------------------------------------------------------
inline void registerCitizen() {
    printHeader("CITIZEN REGISTRATION");
    cout << "Type C at any prompt to cancel.\n\n";
    User u;
    if (!askText("Full Name: ", u.name, 2)) { cout << "Registration cancelled.\n"; return; }

    while (true) {
        if (!askText("Username (3-20 letters, digits or _): ", u.username)) { cout << "Registration cancelled.\n"; return; }
        if (!isValidUsername(u.username)) cout << "  [Error] Username must be 3-20 characters: letters, digits or underscore only.\n";
        else if (findUserByUsername(u.username) >= 0) cout << "  [Error] This username is already taken. Choose another.\n";
        else break;
    }
    while (true) {
        if (!askText("Password (min 4 characters): ", u.password)) { cout << "Registration cancelled.\n"; return; }
        if (u.password.size() < MIN_PASSWORD_LENGTH) { cout << "  [Error] Password must be at least 4 characters.\n"; continue; }
        string again;
        if (!askText("Confirm Password: ", again)) { cout << "Registration cancelled.\n"; return; }
        if (again != u.password) { cout << "  [Error] Passwords do not match.\n"; continue; }
        break;
    }
    while (true) {
        if (!askText("Phone Number: ", u.phone)) { cout << "Registration cancelled.\n"; return; }
        if (isValidPhone(u.phone)) break;
        cout << "  [Error] Invalid phone number (use 7-15 digits, e.g. 01712345678).\n";
    }
    cout << "\nSource Type:\n  1. Home\n  2. Hospital\n  3. Industry\n";
    long long type;
    if (!askNumber("Select account type (1-3): ", type, 1, 3)) { cout << "Registration cancelled.\n"; return; }
    u.sourceType = SOURCE_NAMES[type - 1];
    u.userId = newUserId();
    u.points = 0;  // every new citizen starts with 0 points

    Database backup = db;
    db.users.push_back(u);
    if (!commitChanges(backup)) return;
    cout << "\nRegistration successful!\n";
    cout << "Your User ID : " << u.userId << "\n";
    cout << "Account Type : " << u.sourceType << "\n";
    cout << "Starting Points: 0\n";
}

// Returns the index of the logged-in user, or -1.
inline int citizenLogin() {
    printHeader("CITIZEN LOGIN");
    for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; ++attempt) {
        string username = readLine("Username (or C to cancel): ");
        if (isCancel(username)) { cout << "Login cancelled.\n"; return -1; }
        string password = readLine("Password: ");
        int idx = findUserByUsername(username);
        if (idx >= 0 && db.users[idx].password == password) {
            cout << "Login successful!\n";
            return idx;
        }
        cout << "Incorrect username or password! (" << attempt << "/" << MAX_LOGIN_ATTEMPTS << ")\n";
    }
    cout << "Too many failed attempts. Returning to previous menu.\n";
    return -1;
}

// ----------------------------------------------------------------------------
// CITIZEN: reports
// ----------------------------------------------------------------------------
inline vector<int> reportsOfUser(const string& userId) {
    vector<int> rows;
    for (size_t i = 0; i < db.reports.size(); ++i)
        if (db.reports[i].userId == userId) rows.push_back(static_cast<int>(i));
    return rows;
}

inline void submitReport(int ui) {
    printHeader("SUBMIT WASTE REPORT");
    cout << "Type C at any prompt to cancel.\n";
    const User& u = db.users[ui];
    cout << "Reporting as: " << u.name << " (" << u.sourceType << ", " << u.phone << ")\n";
    showCategoryTable();

    long long cat, ward, grams;
    string location;
    if (!askNumber("Select waste category (1-3): ", cat, 1, NUM_CATEGORIES)) { cout << "Cancelled.\n"; return; }
    if (!askNumber("Ward Number (1-999): ", ward, 1, 999)) { cout << "Cancelled.\n"; return; }
    if (!askText("Detailed location (house, road, area or landmark): ", location)) { cout << "Cancelled.\n"; return; }
    cout << "\nNo weighing machine needed - just enter your best GUESS of the weight.\n";
    cout << "(An estimate is fine - the collector will weigh the real amount.)\n";
    if (!askWeight("Approximate waste weight in KG (e.g. 5 or 2.5): ", grams)) { cout << "Cancelled.\n"; return; }

    int ci = static_cast<int>(cat) - 1;
    Report r;
    r.reportId = newReportId();
    r.userId = u.userId; r.username = u.username; r.citizenName = u.name; r.phone = u.phone;
    r.sourceType = u.sourceType; r.ward = to_string(ward); r.location = location; r.category = CATEGORY_NAMES[ci];
    r.weightGrams = grams; r.dateTime = currentDateTime(); r.status = STATUS_PENDING;
    r.potentialPoints = calcPoints(grams, ci);
    r.pointsAwarded = 0;

    cout << "\nCategory         : " << r.category << " (" << CATEGORY_RATES[ci] << " points/KG)\n";
    cout << "Approx. Weight   : ~" << formatKg(grams) << " KG (the collector will weigh the real amount)\n";
    cout << "Potential Reward : ~" << r.potentialPoints << " points (estimate; final points are awarded after the admin approves the collected weight)\n";
    if (!askYesNo("Submit this report? (y/n): ")) { cout << "Report cancelled. Nothing was saved.\n"; return; }

    Database backup = db;
    db.reports.push_back(r);
    if (!commitChanges(backup)) return;
    cout << "\nReport submitted successfully! Status: Pending\n";
    cout << "Your Tracking ID: " << r.reportId << "\n";
    cout << "Keep this ID to track your report.\n";
}

inline void viewMyReports(int ui) {
    printHeader("MY WASTE REPORTS");
    vector<int> rows = reportsOfUser(db.users[ui].userId);
    if (rows.empty()) { cout << "You have not submitted any reports yet.\n"; return; }
    printReportTableCitizen(rows);
}

inline void trackReport(int ui) {
    printHeader("TRACK REPORT");
    while (true) {
        string id = readLine("Enter Tracking ID (or C to cancel): ");
        if (isCancel(id)) { cout << "Cancelled.\n"; return; }
        if (id.empty()) { cout << "  [Error] Tracking ID cannot be empty.\n"; continue; }
        int idx = findReport(id);
        // A citizen can only see their own reports.
        if (idx < 0 || db.reports[idx].userId != db.users[ui].userId) {
            cout << "  No report with this ID was found in your account.\n";
            continue;
        }
        showReportDetails(db.reports[idx]);
        return;
    }
}

inline void viewProfile(int ui) {
    const User& u = db.users[ui];
    vector<int> mine = reportsOfUser(u.userId);
    int cleaned = 0;
    for (size_t i = 0; i < mine.size(); ++i)
        if (db.reports[mine[i]].status == STATUS_APPROVED) ++cleaned;
    printHeader("MY PROFILE");
    cout << "User ID               : " << u.userId << "\n";
    cout << "Username              : " << u.username << "\n";
    cout << "Full Name             : " << u.name << "\n";
    cout << "Phone Number          : " << u.phone << "\n";
    cout << "Source Type           : " << u.sourceType << "\n";
    cout << "Current Point Balance : " << u.points << "\n";
    cout << "Total Reports         : " << mine.size() << "\n";
    cout << "Total Approved Reports: " << cleaned << "\n";
    cout << "Total Points Earned   : " << sumPoints(u.userId, TYPE_EARNED) << "\n";
    cout << "Total Points Spent    : " << sumPoints(u.userId, TYPE_PURCHASE) << "\n";
    printLine('-');
}

// ----------------------------------------------------------------------------
// CITIZEN: wallet, marketplace, purchase, histories
// ----------------------------------------------------------------------------
inline void viewWallet(int ui) {
    const User& u = db.users[ui];
    printHeader("POINTS WALLET");
    cout << "Current Balance          : " << u.points << " points\n";
    cout << "Total Points Earned      : " << sumPoints(u.userId, TYPE_EARNED) << "\n";
    cout << "Total Spent on Products  : " << sumPoints(u.userId, TYPE_PURCHASE) << "\n";
    cout << "Total Withdrawn          : " << sumPoints(u.userId, TYPE_WITHDRAW) << " points\n";
    printLine('-');
}

inline void viewMarketplace(int ui) {
    printHeader("MARKETPLACE");
    printProductTable(false);
    cout << "Your Available Points: " << db.users[ui].points << "\n";
}

inline void purchaseProduct(int ui) {
    printHeader("PURCHASE PRODUCTS");
    printProductTable(false);
    cout << "Your Available Points: " << db.users[ui].points << "\n\n";

    int pi = -1;
    while (true) {
        string id = readLine("Enter Product ID (or C to cancel): ");
        if (isCancel(id)) { cout << "Purchase cancelled.\n"; return; }
        pi = findProduct(id);
        if (pi < 0 || !db.products[pi].active) { cout << "  [Error] Product does not exist.\n"; continue; }
        if (db.products[pi].stock <= 0) { cout << "  [Error] This product is out of stock.\n"; continue; }
        break;
    }
    long long qty;
    while (true) {
        if (!askNumber("Enter quantity (or C to cancel): ", qty, 1, MAX_QUANTITY)) { cout << "Purchase cancelled.\n"; return; }
        if (qty > db.products[pi].stock) {
            cout << "  [Error] Insufficient stock. Only " << db.products[pi].stock << " available.\n";
            continue;
        }
        break;
    }
    long long normal = db.products[pi].price;
    long long unit = discountedPrice(db.products[pi]);
    long long total = unit * qty;
    long long previous = db.users[ui].points;
    cout << "\nProduct : " << db.products[pi].name << "\nQuantity: " << qty << "\n";
    if (db.products[pi].discountPercent > 0)
        cout << "Normal price : " << normal << " points (" << db.products[pi].discountPercent << "% discount, you pay " << unit << " each)\n";
    cout << "Total   : " << total << " points\n";
    if (total > previous) {
        cout << "[Error] Insufficient points. You need " << total << " but have only " << previous << ".\n";
        return;
    }
    if (!askYesNo("Confirm purchase? (y/n): ")) { cout << "Purchase cancelled. No points were deducted.\n"; return; }

    Database backup = db;
    User& u = db.users[ui];
    Product& p = db.products[pi];
    u.points -= total;
    p.stock -= qty;
    Order o;
    o.orderId = newOrderId();
    o.userId = u.userId; o.username = u.username; o.customerName = u.name; o.productId = p.productId;
    o.productName = p.name; o.quantity = qty; o.unitPrice = unit; o.totalCost = total;
    o.dateTime = currentDateTime(); o.status = "Purchase Successful";
    db.orders.push_back(o);
    string txnId;
    addTransaction(u.userId, TYPE_PURCHASE, o.orderId, -total, 0, "-", "-", u.points, "Success", txnId);
    if (!commitChanges(backup)) return;

    cout << "\n============== PURCHASE RECEIPT ==============\n\n";
    cout << left << setw(18) << "Order ID" << ": " << o.orderId << "\n";
    cout << setw(18) << "Customer" << ": " << o.customerName << "\n";
    cout << setw(18) << "Product" << ": " << o.productName << "\n";
    cout << setw(18) << "Quantity" << ": " << qty << "\n";
    cout << setw(18) << "Normal Price" << ": " << normal << " Points\n";
    cout << setw(18) << "Discount" << ": " << p.discountPercent << "%\n";
    cout << setw(18) << "Price Per Unit" << ": " << unit << " Points\n";
    cout << setw(18) << "Total Cost" << ": " << total << " Points\n";
    cout << setw(18) << "Previous Balance" << ": " << previous << " Points\n";
    cout << setw(18) << "Remaining Balance" << ": " << db.users[ui].points << " Points\n";
    cout << setw(18) << "Status" << ": " << o.status << "\n\n";
    cout << "==============================================\n";
}

inline void withdrawMoney(int ui) {
    printHeader("WITHDRAW MONEY (SIMULATION)");
    cout << "Exchange rate: " << WITHDRAW_POINTS_UNIT << " Points = " << WITHDRAW_BDT_UNIT << " BDT\n";
    cout << "Your balance : " << db.users[ui].points << " points\n";
    cout << "NOTE: This is only a simulation. No real money is transferred.\n\n";
    if (db.users[ui].points < WITHDRAW_POINTS_UNIT) {
        cout << "[Error] You need at least " << WITHDRAW_POINTS_UNIT << " points to withdraw.\n";
        return;
    }
    cout << "Payment Method:\n  1. bKash\n  2. Nagad\n";
    long long m;
    if (!askNumber("Select method (1-2, C to cancel): ", m, 1, 2)) { cout << "Withdrawal cancelled.\n"; return; }
    string method = (m == 1) ? "bKash" : "Nagad";

    string mobile;
    while (true) {
        mobile = readLine("Mobile wallet number (11 digits, starts with 01, C to cancel): ");
        if (isCancel(mobile)) { cout << "Withdrawal cancelled.\n"; return; }
        if (isValidMobile(mobile)) break;
        cout << "  [Error] Invalid number. It must be 11 digits and start with 01.\n";
    }
    long long points;
    while (true) {
        if (!askNumber("Points to withdraw (multiple of " + to_string(WITHDRAW_POINTS_UNIT) + ", C to cancel): ", points, 1, 1000000000)) {
            cout << "Withdrawal cancelled.\n";
            return;
        }
        if (points % WITHDRAW_POINTS_UNIT != 0) { cout << "  [Error] Points must be a multiple of " << WITHDRAW_POINTS_UNIT << ".\n"; continue; }
        if (points > db.users[ui].points) { cout << "  [Error] Insufficient points. Your balance is " << db.users[ui].points << ".\n"; continue; }
        break;
    }
    long long bdt = points / WITHDRAW_POINTS_UNIT * WITHDRAW_BDT_UNIT;
    long long previous = db.users[ui].points;
    cout << "\nYou will receive " << formatBdt(bdt) << " BDT on " << method << " " << mobile << " (simulated).\n";
    if (!askYesNo("Confirm withdrawal? (y/n): ")) { cout << "Withdrawal cancelled. No points were deducted.\n"; return; }

    Database backup = db;
    User& u = db.users[ui];
    u.points -= points;
    string txnId;
    addTransaction(u.userId, TYPE_WITHDRAW, "-", -points, bdt, method, mobile, u.points, "Simulated Success", txnId);
    if (!commitChanges(backup)) return;

    cout << "\n============= WITHDRAWAL RECEIPT =============\n\n";
    cout << left << setw(18) << "Transaction ID" << ": " << txnId << "\n";
    cout << setw(18) << "Customer Name" << ": " << db.users[ui].name << "\n";
    cout << setw(18) << "Payment Method" << ": " << method << "\n";
    cout << setw(18) << "Mobile Number" << ": " << mobile << "\n";
    cout << setw(18) << "Points Deducted" << ": " << points << "\n";
    cout << setw(18) << "Amount" << ": " << formatBdt(bdt) << " BDT\n";
    cout << setw(18) << "Previous Balance" << ": " << previous << " Points\n";
    cout << setw(18) << "Remaining Balance" << ": " << db.users[ui].points << " Points\n";
    cout << setw(18) << "Status" << ": Simulated Success\n\n";
    cout << "==============================================\n";
}

inline void printOrderTable(const vector<int>& rows, bool showUser) {
    if (rows.empty()) { cout << "No purchase records found.\n"; return; }
    int w = showUser ? 118 : 100;
    cout << left << setw(9) << "Order";
    if (showUser) cout << setw(9) << "User" << setw(14) << "Customer";
    cout << setw(20) << "Date & Time" << setw(7) << "Prod" << setw(22) << "Product" << right << setw(5) << "Qty"
         << setw(8) << "Unit" << setw(9) << "Total" << "  " << left << "Status\n" << string(w, '-') << "\n";
    long long sum = 0;
    for (size_t i = 0; i < rows.size(); ++i) {
        const Order& o = db.orders[rows[i]];
        cout << left << setw(9) << o.orderId;
        if (showUser) cout << setw(9) << fit(o.username, 8) << setw(14) << fit(o.customerName, 13);
        cout << setw(20) << o.dateTime << setw(7) << o.productId << setw(22) << fit(o.productName, 21) << right
             << setw(5) << o.quantity << setw(8) << o.unitPrice << setw(9) << o.totalCost << "  " << left << o.status << "\n";
        sum += o.totalCost;
    }
    cout << string(w, '-') << "\n" << rows.size() << " order(s). Total points spent: " << sum << "\n";
}

inline void viewMyPurchases(int ui) {
    printHeader("MY PURCHASE HISTORY");
    vector<int> rows;
    for (size_t i = 0; i < db.orders.size(); ++i)
        if (db.orders[i].userId == db.users[ui].userId) rows.push_back(static_cast<int>(i));
    printOrderTable(rows, false);
}

inline void viewMyTransactions(int ui) {
    printHeader("MY TRANSACTION HISTORY");
    vector<int> rows;
    for (size_t i = 0; i < db.transactions.size(); ++i)
        if (db.transactions[i].userId == db.users[ui].userId) rows.push_back(static_cast<int>(i));
    printTransactionTable(rows, false);
}

// ----------------------------------------------------------------------------
// CITIZEN PANEL
// ----------------------------------------------------------------------------
inline void citizenPanel(int ui) {
    while (true) {
        const User& u = db.users[ui];
        printHeader("CITIZEN PANEL");
        cout << "Welcome, " << u.name << "\nAccount Type: " << u.sourceType << "\nAvailable Points: " << u.points << "\n\n";
        cout << "1. Submit Waste Report\n2. View My Reports\n3. Track Report\n4. View My Profile\n"
                "5. View Points Wallet\n6. Recycling Marketplace\n7. Purchase Products Using Points\n"
                "8. My Purchase History\n9. Transaction History\n10. Withdraw Money (Points to BDT)\n0. Logout\n\n";
        int choice = readChoice("Enter your choice: ");
        switch (choice) {
            case 1: submitReport(ui); waitForEnter(); break;
            case 2: viewMyReports(ui); waitForEnter(); break;
            case 3: trackReport(ui); waitForEnter(); break;
            case 4: viewProfile(ui); waitForEnter(); break;
            case 5: viewWallet(ui); waitForEnter(); break;
            case 6: viewMarketplace(ui); waitForEnter(); break;
            case 7: purchaseProduct(ui); waitForEnter(); break;
            case 8: viewMyPurchases(ui); waitForEnter(); break;
            case 9: viewMyTransactions(ui); waitForEnter(); break;
            case 10: withdrawMoney(ui); waitForEnter(); break;
            case 0: cout << "Logged out successfully.\n"; return;
            default: cout << "Invalid choice. Please enter a number from the menu.\n"; waitForEnter(); break;
        }
    }
}

inline void citizenMenu() {
    while (true) {
        printHeader("CITIZEN ACCESS");
        cout << "1. Login\n2. Register New Account\n0. Back to Main Menu\n\n";
        int choice = readChoice("Enter your choice: ");
        if (choice == 1) {
            int ui = citizenLogin();
            if (ui >= 0) citizenPanel(ui);
            else waitForEnter();
        } else if (choice == 2) {
            registerCitizen();
            waitForEnter();
        } else if (choice == 0) {
            return;
        } else {
            cout << "Invalid choice.\n";
            waitForEnter();
        }
    }
}
