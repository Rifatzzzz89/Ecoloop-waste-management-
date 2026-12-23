/*
 * ============================================================================
 *  common.h  -  Member 1 (Common part)
 *  EcoLoop - Smart City Waste Management & Recycling Marketplace System
 * ----------------------------------------------------------------------------
 *  Contains: constants, data structures (User, Collector, Report, Product, Order,
 *  Transaction, Recycling), string/input helpers, validation, prompt helpers, file handling
 *  (load/save of all .txt files), admin password file, ID generation, lookup and
 *  calculation helpers, and table display functions.
 *  SECURITY NOTE: plain-text passwords are for an academic prototype only.
 *  Depends on: standard library only
 * ============================================================================
 */

#pragma once

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// ----------------------------------------------------------------------------
// Constants
// ----------------------------------------------------------------------------
const string ADMIN_FILE = "admin.txt";
const string USERS_FILE = "users.txt";
const string REPORTS_FILE = "reports.txt";
const string PRODUCTS_FILE = "products.txt";
const string ORDERS_FILE = "orders.txt";
const string TRANSACTIONS_FILE = "transactions.txt";
const string RECYCLING_FILE = "recycling.txt";
const string COLLECTORS_FILE = "collectors.txt";

const char DELIM = '|';
const size_t MIN_PASSWORD_LENGTH = 4;
const int MAX_LOGIN_ATTEMPTS = 3;
const long long MAX_WEIGHT_GRAMS = 100000LL * 1000;   // 100,000 kg per entry
const long long MAX_PRICE = 1000000;                  // max product price (points)
const long long MAX_QUANTITY = 1000000;

const string STATUS_PENDING = "Pending";
const string STATUS_ASSIGNED = "Assigned";  // admin gave the pickup to a collector
const string STATUS_COLLECTED = "Collected";  // collector weighed the waste, waits for admin approval
const string STATUS_APPROVED = "Approved";    // admin approved: points given (old files used "Cleaned")
const string STATUS_REJECTED = "Rejected";

const string TYPE_EARNED = "Earned Points";
const string TYPE_PURCHASE = "Product Purchase";
const string TYPE_WITHDRAW = "Money Withdrawal";

// Withdraw rate: 5 points = 10 BDT (change these two numbers to change the rate).
const long long WITHDRAW_POINTS_UNIT = 5;
const long long WITHDRAW_BDT_UNIT = 10;
const int MAX_DISCOUNT_PERCENT = 90;

// Waste categories and reward rates (points per KG). Index = position.
// Plastic > Paper > Organic. (Solid / Medical / Industrial categories were removed.)
const int NUM_CATEGORIES = 3;
const string CATEGORY_NAMES[NUM_CATEGORIES] = {"Paper Waste", "Organic Waste", "Plastic Waste"};
const int CATEGORY_RATES[NUM_CATEGORIES] = {8, 5, 15};


const string SOURCE_NAMES[3] = {"Home", "Hospital", "Industry"};

// ----------------------------------------------------------------------------
// Data structures
// ----------------------------------------------------------------------------
// Weights are stored in GRAMS (whole numbers) so there are no decimal
// rounding errors. 1 KG = 1000 grams. Files show them in KG (e.g. 20.000).
struct User {
    string userId, username, password, name, phone, sourceType;
    long long points = 0;  // the single point wallet balance
};

struct Collector {
    string collectorId, username, password, name, phone;
};

struct Report {
    string collectorId = "-";       // collector assigned to pick up this waste ("-" = none yet)
    string reportId, userId, username, citizenName, phone, sourceType;
    string ward, location, category;
    long long weightGrams = 0;      // weight reported by the citizen
    string dateTime, status;
    long long potentialPoints = 0;  // estimate shown before verification
    int pointsAwarded = 0;          // flag: 1 = reward already given (never twice)
    long long confirmedGrams = 0;   // weight confirmed by admin
    long long awardedPoints = 0;    // points actually given
    int specialized = 0;            // 1 = needs specialized treatment (not recyclable)
};

struct Product {
    string productId, name, category;
    long long price = 0, stock = 0;
    int active = 1;  // 1 = on sale, 0 = deactivated
    int discountPercent = 0;  // marketplace discount for citizens (0 = no discount)
};

struct Order {
    string orderId, userId, username, customerName, productId, productName;
    long long quantity = 0, unitPrice = 0, totalCost = 0;
    string dateTime, status;
};

struct Transaction {
    string txnId, userId, type, refId;
    long long points = 0;  // positive = added, negative = deducted
    long long bdt = 0;     // equivalent money (withdrawals only)
    string method, mobile, dateTime;
    long long balanceAfter = 0;
    string status;
};

struct Recycling {
    string recId, category;
    long long usedGrams = 0;
    string productId, productName;
    long long quantity = 0, price = 0;
    string dateTime;
};

// All data lives in one object so we can copy it as a "backup" before an
// operation and restore it if saving to the files fails.
struct Database {
    vector<User> users;
    vector<Collector> collectors;
    vector<Report> reports;
    vector<Product> products;
    vector<Order> orders;
    vector<Transaction> transactions;
    vector<Recycling> recycling;
};

inline Database db;

// ----------------------------------------------------------------------------
// Generic helpers
// ----------------------------------------------------------------------------
inline string trim(const string& s) {
    size_t start = 0, end = s.size();
    while (start < end && isspace(static_cast<unsigned char>(s[start]))) ++start;
    while (end > start && isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

inline string toLower(string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    return s;
}

inline string toUpper(string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = static_cast<char>(toupper(static_cast<unsigned char>(s[i])));
    return s;
}

// Cuts text that is too long for a table column.
inline string fit(const string& s, size_t width) {
    if (s.size() <= width) return s;
    return s.substr(0, width - 2) + "..";
}

inline string currentDateTime() {
    time_t now = time(nullptr);
    tm* t = localtime(&now);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", t);
    return string(buf);
}

// Reads one line. If input ends (closed stdin) the program exits cleanly,
// so invalid input can never cause an infinite loop. Data is already saved.
inline string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << "\n\n[Input closed] Exiting program. Goodbye!\n";
        exit(0);
    }
    return trim(line);
}

inline void waitForEnter() { readLine("\nPress Enter to continue..."); }

inline bool isCancel(const string& s) { return s == "c" || s == "C"; }

inline void printLine(char ch = '=') { cout << string(42, ch) << "\n"; }

inline void printHeader(const string& title) {
    cout << "\n";
    printLine('=');
    size_t pad = title.size() < 42 ? (42 - title.size()) / 2 : 0;
    cout << string(pad, ' ') << title << "\n";
    printLine('=');
}

// ----------------------------------------------------------------------------
// Number / weight parsing (no exceptions, no crashes on bad input)
// ----------------------------------------------------------------------------
// Accepts an optional '-' followed by digits only.
inline bool parseInteger(const string& s, long long& value) {
    if (s.empty() || s.size() > 15) return false;
    size_t i = (s[0] == '-') ? 1 : 0;
    if (i >= s.size()) return false;
    for (size_t k = i; k < s.size(); ++k)
        if (!isdigit(static_cast<unsigned char>(s[k]))) return false;
    value = atoll(s.c_str());
    return true;
}

// "12.5" -> 12500 grams. Allows up to 3 decimal places. Zero is accepted here;
// callers decide whether zero is valid.
inline bool parseKg(const string& s, long long& grams) {
    size_t dot = s.find('.');
    string whole = (dot == string::npos) ? s : s.substr(0, dot);
    string frac = (dot == string::npos) ? "" : s.substr(dot + 1);
    if (whole.empty() || whole.size() > 7) return false;
    if (dot != string::npos && (frac.empty() || frac.size() > 3)) return false;
    for (size_t i = 0; i < whole.size(); ++i)
        if (!isdigit(static_cast<unsigned char>(whole[i]))) return false;
    for (size_t i = 0; i < frac.size(); ++i)
        if (!isdigit(static_cast<unsigned char>(frac[i]))) return false;
    while (frac.size() < 3) frac += '0';
    grams = atoll(whole.c_str()) * 1000 + atoll(frac.c_str());
    return true;
}

inline string formatKg(long long grams) {
    string frac = to_string(grams % 1000);
    while (frac.size() < 3) frac = "0" + frac;
    return to_string(grams / 1000) + "." + frac;
}

inline string formatBdt(long long bdt) { return to_string(bdt) + ".00"; }


// ----------------------------------------------------------------------------
// Input validation
// ----------------------------------------------------------------------------
inline bool hasDelimiter(const string& s) { return s.find(DELIM) != string::npos; }

// Phone: digits plus optional leading '+', spaces and '-'; 7 to 15 digits.
inline bool isValidPhone(const string& s) {
    int digits = 0;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (isdigit(c)) ++digits;
        else if (!((c == '+' && i == 0) || c == '-' || c == ' ')) return false;
    }
    return digits >= 7 && digits <= 15;
}

// Mobile wallet number: exactly 11 digits and starts with "01".
inline bool isValidMobile(const string& s) {
    if (s.size() != 11 || s.substr(0, 2) != "01") return false;
    for (size_t i = 0; i < s.size(); ++i)
        if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

inline bool isValidUsername(const string& s) {
    if (s.size() < 3 || s.size() > 20) return false;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (!isalnum(c) && c != '_') return false;
    }
    return true;
}

// ----------------------------------------------------------------------------
// Prompt helpers. Each returns false when the user types C (cancel).
// They keep asking until the input is valid, so bad input never crashes.
// ----------------------------------------------------------------------------
inline int readChoice(const string& prompt) {
    string line = readLine(prompt);
    long long v;
    if (!parseInteger(line, v) || v < 0 || v > 1000) return -1;
    return static_cast<int>(v);
}

inline bool askText(const string& prompt, string& out, size_t minLen = 1) {
    while (true) {
        string v = readLine(prompt);
        if (isCancel(v)) return false;
        if (v.empty()) cout << "  [Error] This field cannot be empty.\n";
        else if (v.size() < minLen) cout << "  [Error] Please enter at least " << minLen << " characters.\n";
        else if (hasDelimiter(v)) cout << "  [Error] The character '|' is not allowed.\n";
        else { out = v; return true; }
    }
}

inline bool askNumber(const string& prompt, long long& out, long long minV, long long maxV) {
    while (true) {
        string v = readLine(prompt);
        if (isCancel(v)) return false;
        long long n;
        if (parseInteger(v, n) && n >= minV && n <= maxV) { out = n; return true; }
        cout << "  [Error] Please enter a whole number between " << minV << " and " << maxV << ".\n";
    }
}

// Weight in KG (decimals allowed). If defaultGrams > 0, pressing Enter accepts it.
inline bool askWeight(const string& prompt, long long& grams, long long defaultGrams = 0) {
    while (true) {
        string v = readLine(prompt);
        if (isCancel(v)) return false;
        if (v.empty() && defaultGrams > 0) { grams = defaultGrams; return true; }
        long long g;
        if (!parseKg(v, g)) cout << "  [Error] Invalid weight. Use digits only, e.g. 12 or 12.5 (max 3 decimals).\n";
        else if (g <= 0) cout << "  [Error] Weight must be greater than zero.\n";
        else if (g > MAX_WEIGHT_GRAMS) cout << "  [Error] Weight is too large (max 100000 KG).\n";
        else { grams = g; return true; }
    }
}

inline bool askYesNo(const string& prompt) {
    while (true) {
        string v = toLower(readLine(prompt));
        if (v == "y" || v == "yes") return true;
        if (v == "n" || v == "no") return false;
        cout << "  [Error] Please type y or n.\n";
    }
}

// ----------------------------------------------------------------------------
// File handling
// ----------------------------------------------------------------------------
inline void ensureFileExists(const string& filename) {
    ifstream in(filename.c_str());
    if (in.good()) return;
    ofstream out(filename.c_str());
    if (!out) cout << "[Warning] Could not create '" << filename << "'. Check folder permissions.\n";
}

inline void backupFile(const string& filename, const string& backupName) {
    ifstream in(filename.c_str(), ios::binary);
    if (!in) return;
    ofstream out(backupName.c_str(), ios::binary | ios::trunc);
    if (out) out << in.rdbuf();
}

inline vector<string> splitLine(const string& line) {
    vector<string> parts;
    size_t start = 0;
    while (true) {
        size_t pos = line.find(DELIM, start);
        if (pos == string::npos) { parts.push_back(line.substr(start)); break; }
        parts.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return parts;
}

// Reads all non-blank lines of a file as lists of fields.
inline vector<vector<string> > readRows(const string& filename) {
    vector<vector<string> > rows;
    ifstream in(filename.c_str());
    if (!in) return rows;
    string line;
    while (getline(in, line)) {
        line = trim(line);  // also removes a stray '\r' from Windows files
        if (!line.empty()) rows.push_back(splitLine(line));
    }
    return rows;
}

inline void warnDamaged(const string& filename, int skipped) {
    if (skipped <= 0) return;
    cout << "[Warning] " << skipped << " damaged line(s) in " << filename
         << " were ignored. A copy of the original was saved as " << filename << ".bak\n";
    backupFile(filename, filename + ".bak");
}

inline int categoryIndex(const string& name) {
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        if (CATEGORY_NAMES[i] == name) return i;
    return -1;
}

inline bool validSource(const string& s) { return s == SOURCE_NAMES[0] || s == SOURCE_NAMES[1] || s == SOURCE_NAMES[2]; }
inline bool validStatus(const string& s) {
    return s == STATUS_PENDING || s == STATUS_ASSIGNED || s == STATUS_COLLECTED || s == STATUS_APPROVED ||
           s == STATUS_REJECTED || s == "Cleaned";
}

// No specialized (non-recyclable) categories exist any more; kept so old file columns still work.
inline bool isSpecializedCategory(int) { return false; }

// Reads a number field; must be >= minV.
inline bool numField(const string& s, long long& v, long long minV = 0) { return parseInteger(s, v) && v >= minV; }

// ---- loaders ----
inline void loadUsers() {
    db.users.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(USERS_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        User u;
        if (p.size() != 7 || p[0].empty() || p[1].empty() || !validSource(p[5]) || !numField(p[6], u.points)) { ++skipped; continue; }
        u.userId = p[0]; u.username = p[1]; u.password = p[2]; u.name = p[3]; u.phone = p[4]; u.sourceType = p[5];
        db.users.push_back(u);
    }
    warnDamaged(USERS_FILE, skipped);
}

// Loads reports. Lines have 18 fields (older 17-field files have no collector).
inline void loadReports() {
    db.reports.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(REPORTS_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        Report r;
        if ((p.size() != 17 && p.size() != 18) || p[0].empty() || categoryIndex(p[8]) < 0 || !validStatus(p[11]) ||
            !parseKg(p[9], r.weightGrams) || !parseKg(p[14], r.confirmedGrams) ||
            !numField(p[12], r.potentialPoints) || !numField(p[15], r.awardedPoints)) { ++skipped; continue; }
        long long flag = 0, spec = 0;
        if (!numField(p[13], flag) || !numField(p[16], spec)) { ++skipped; continue; }
        r.pointsAwarded = flag ? 1 : 0;
        r.specialized = spec ? 1 : 0;
        if (p.size() == 18 && !p[17].empty()) r.collectorId = p[17];
        r.reportId = p[0]; r.userId = p[1]; r.username = p[2]; r.citizenName = p[3]; r.phone = p[4];
        r.sourceType = p[5]; r.ward = p[6]; r.location = p[7]; r.category = p[8]; r.dateTime = p[10]; r.status = (p[11] == "Cleaned") ? STATUS_APPROVED : p[11];
        db.reports.push_back(r);
    }
    warnDamaged(REPORTS_FILE, skipped);
}

inline void loadCollectors() {
    db.collectors.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(COLLECTORS_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        if (p.size() != 5 || p[0].empty() || p[1].empty()) { ++skipped; continue; }
        Collector c;
        c.collectorId = p[0]; c.username = p[1]; c.password = p[2]; c.name = p[3]; c.phone = p[4];
        db.collectors.push_back(c);
    }
    warnDamaged(COLLECTORS_FILE, skipped);
}

inline void loadProducts() {
    db.products.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(PRODUCTS_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        Product x;
        long long act = 0;
        long long disc = 0;
        if ((p.size() != 6 && p.size() != 7) || p[0].empty() || !numField(p[3], x.price) || !numField(p[4], x.stock) || !numField(p[5], act)) { ++skipped; continue; }
        if (p.size() == 7 && (!numField(p[6], disc) || disc > MAX_DISCOUNT_PERCENT)) { ++skipped; continue; }
        x.productId = p[0]; x.name = p[1]; x.category = p[2]; x.active = act ? 1 : 0; x.discountPercent = static_cast<int>(disc);
        db.products.push_back(x);
    }
    warnDamaged(PRODUCTS_FILE, skipped);
}

inline void loadOrders() {
    db.orders.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(ORDERS_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        Order o;
        if (p.size() != 11 || p[0].empty() || !numField(p[6], o.quantity) || !numField(p[7], o.unitPrice) || !numField(p[8], o.totalCost)) { ++skipped; continue; }
        o.orderId = p[0]; o.userId = p[1]; o.username = p[2]; o.customerName = p[3]; o.productId = p[4];
        o.productName = p[5]; o.dateTime = p[9]; o.status = p[10];
        db.orders.push_back(o);
    }
    warnDamaged(ORDERS_FILE, skipped);
}

inline void loadTransactions() {
    db.transactions.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(TRANSACTIONS_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        Transaction t;
        if (p.size() != 11 || p[0].empty() || !numField(p[4], t.points, -1000000000000LL) || !numField(p[5], t.bdt) || !numField(p[9], t.balanceAfter)) { ++skipped; continue; }
        t.txnId = p[0]; t.userId = p[1]; t.type = p[2]; t.refId = p[3]; t.method = p[6]; t.mobile = p[7];
        t.dateTime = p[8]; t.status = p[10];
        db.transactions.push_back(t);
    }
    warnDamaged(TRANSACTIONS_FILE, skipped);
}

inline void loadRecycling() {
    db.recycling.clear();
    int skipped = 0;
    vector<vector<string> > rows = readRows(RECYCLING_FILE);
    for (size_t i = 0; i < rows.size(); ++i) {
        const vector<string>& p = rows[i];
        Recycling r;
        if (p.size() != 8 || p[0].empty() || categoryIndex(p[1]) < 0 || !parseKg(p[2], r.usedGrams) || !numField(p[5], r.quantity) || !numField(p[6], r.price)) { ++skipped; continue; }
        r.recId = p[0]; r.category = p[1]; r.productId = p[3]; r.productName = p[4]; r.dateTime = p[7];
        db.recycling.push_back(r);
    }
    warnDamaged(RECYCLING_FILE, skipped);
}

// ---- savers (each rewrites its whole file so file == memory) ----
inline bool saveUsers() {
    ofstream out(USERS_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.users.size(); ++i) {
        const User& u = db.users[i];
        out << u.userId << DELIM << u.username << DELIM << u.password << DELIM << u.name << DELIM
            << u.phone << DELIM << u.sourceType << DELIM << u.points << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveReports() {
    ofstream out(REPORTS_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.reports.size(); ++i) {
        const Report& r = db.reports[i];
        out << r.reportId << DELIM << r.userId << DELIM << r.username << DELIM << r.citizenName << DELIM
            << r.phone << DELIM << r.sourceType << DELIM << r.ward << DELIM << r.location << DELIM
            << r.category << DELIM << formatKg(r.weightGrams) << DELIM << r.dateTime << DELIM << r.status << DELIM
            << r.potentialPoints << DELIM << r.pointsAwarded << DELIM << formatKg(r.confirmedGrams) << DELIM
            << r.awardedPoints << DELIM << r.specialized << DELIM << r.collectorId << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveProducts() {
    ofstream out(PRODUCTS_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.products.size(); ++i) {
        const Product& p = db.products[i];
        out << p.productId << DELIM << p.name << DELIM << p.category << DELIM << p.price << DELIM
            << p.stock << DELIM << p.active << DELIM << p.discountPercent << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveOrders() {
    ofstream out(ORDERS_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.orders.size(); ++i) {
        const Order& o = db.orders[i];
        out << o.orderId << DELIM << o.userId << DELIM << o.username << DELIM << o.customerName << DELIM
            << o.productId << DELIM << o.productName << DELIM << o.quantity << DELIM << o.unitPrice << DELIM
            << o.totalCost << DELIM << o.dateTime << DELIM << o.status << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveTransactions() {
    ofstream out(TRANSACTIONS_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.transactions.size(); ++i) {
        const Transaction& t = db.transactions[i];
        out << t.txnId << DELIM << t.userId << DELIM << t.type << DELIM << t.refId << DELIM << t.points << DELIM
            << t.bdt << DELIM << t.method << DELIM << t.mobile << DELIM << t.dateTime << DELIM
            << t.balanceAfter << DELIM << t.status << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveRecycling() {
    ofstream out(RECYCLING_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.recycling.size(); ++i) {
        const Recycling& r = db.recycling[i];
        out << r.recId << DELIM << r.category << DELIM << formatKg(r.usedGrams) << DELIM << r.productId << DELIM
            << r.productName << DELIM << r.quantity << DELIM << r.price << DELIM << r.dateTime << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveCollectors() {
    ofstream out(COLLECTORS_FILE.c_str(), ios::trunc);
    if (!out) return false;
    for (size_t i = 0; i < db.collectors.size(); ++i) {
        const Collector& c = db.collectors[i];
        out << c.collectorId << DELIM << c.username << DELIM << c.password << DELIM << c.name << DELIM << c.phone << '\n';
    }
    out.flush();
    return out.good();
}

inline bool saveAll() {
    bool ok = saveUsers();
    ok = saveCollectors() && ok;
    ok = saveReports() && ok;
    ok = saveProducts() && ok;
    ok = saveOrders() && ok;
    ok = saveTransactions() && ok;
    ok = saveRecycling() && ok;
    return ok;
}

// Every operation works like this: copy the data (backup), change it, then
// call commitChanges(backup). If saving fails, the backup is restored so the
// memory and ALL files stay consistent with each other.
inline bool commitChanges(const Database& backup) {
    if (saveAll()) return true;
    db = backup;
    saveAll();
    cout << "\n[Error] Could not save to the data files. The operation was cancelled and nothing was changed.\n";
    return false;
}

// ----------------------------------------------------------------------------
// Admin password file (preserved from the original project)
// ----------------------------------------------------------------------------
inline bool loadPassword(string& password) {
    ifstream in(ADMIN_FILE.c_str());
    if (!in) return false;
    string line;
    getline(in, line);
    line = trim(line);
    if (line.empty()) return false;
    password = line;
    return true;
}

inline bool savePassword(const string& password) {
    ofstream out(ADMIN_FILE.c_str(), ios::trunc);
    if (!out) return false;
    out << password << '\n';
    out.flush();
    return out.good();
}

// ----------------------------------------------------------------------------
// Unique ID generation: highest existing number + 1 (survives restarts).
// ----------------------------------------------------------------------------
inline int idNumber(const string& id, const string& prefix) {
    if (id.size() <= prefix.size() || id.substr(0, prefix.size()) != prefix) return 0;
    long long n;
    if (!parseInteger(id.substr(prefix.size()), n) || n < 0) return 0;
    return static_cast<int>(n);
}

inline string newUserId() {
    int m = 1000;
    for (size_t i = 0; i < db.users.size(); ++i) m = max(m, idNumber(db.users[i].userId, "USR"));
    return "USR" + to_string(m + 1);
}
inline string newCollectorId() {
    int m = 100;
    for (size_t i = 0; i < db.collectors.size(); ++i) m = max(m, idNumber(db.collectors[i].collectorId, "COL"));
    return "COL" + to_string(m + 1);
}
inline string newReportId() {
    int m = 100;
    for (size_t i = 0; i < db.reports.size(); ++i) m = max(m, idNumber(toUpper(db.reports[i].reportId), "REP"));
    return "REP" + to_string(m + 1);
}
inline string newProductId() {
    int m = 100;
    for (size_t i = 0; i < db.products.size(); ++i) m = max(m, idNumber(db.products[i].productId, "P"));
    return "P" + to_string(m + 1);
}
inline string newOrderId() {
    int m = 1000;
    for (size_t i = 0; i < db.orders.size(); ++i) m = max(m, idNumber(db.orders[i].orderId, "ORD"));
    return "ORD" + to_string(m + 1);
}
inline string newTransactionId() {
    int m = 1000;
    for (size_t i = 0; i < db.transactions.size(); ++i) m = max(m, idNumber(db.transactions[i].txnId, "TXN"));
    return "TXN" + to_string(m + 1);
}
inline string newRecyclingId() {
    int m = 100;
    for (size_t i = 0; i < db.recycling.size(); ++i) m = max(m, idNumber(db.recycling[i].recId, "RCY"));
    return "RCY" + to_string(m + 1);
}

// ----------------------------------------------------------------------------
// Lookup and calculation helpers
// ----------------------------------------------------------------------------
inline int findCollectorByUsername(const string& username) {
    string wanted = toLower(username);
    for (size_t i = 0; i < db.collectors.size(); ++i)
        if (toLower(db.collectors[i].username) == wanted) return static_cast<int>(i);
    return -1;
}

inline int findCollectorById(const string& id) {
    for (size_t i = 0; i < db.collectors.size(); ++i)
        if (toUpper(db.collectors[i].collectorId) == toUpper(id)) return static_cast<int>(i);
    return -1;
}

inline int findUserByUsername(const string& username) {
    string wanted = toLower(username);
    for (size_t i = 0; i < db.users.size(); ++i)
        if (toLower(db.users[i].username) == wanted) return static_cast<int>(i);
    return -1;
}

inline int findUserById(const string& id) {
    for (size_t i = 0; i < db.users.size(); ++i)
        if (db.users[i].userId == id) return static_cast<int>(i);
    return -1;
}

inline int findReport(const string& id) {
    string wanted = toUpper(trim(id));
    for (size_t i = 0; i < db.reports.size(); ++i)
        if (toUpper(db.reports[i].reportId) == wanted) return static_cast<int>(i);
    return -1;
}

inline int findProduct(const string& id) {
    string wanted = toUpper(trim(id));
    for (size_t i = 0; i < db.products.size(); ++i)
        if (toUpper(db.products[i].productId) == wanted) return static_cast<int>(i);
    return -1;
}

// Points = weight(KG) x rate. Integer division rounds DOWN to whole points.
inline long long calcPoints(long long grams, int catIdx) { return grams * CATEGORY_RATES[catIdx] / 1000; }

// Price after the marketplace discount (never below 1 point).
inline long long discountedPrice(const Product& p) {
    long long cut = p.price * p.discountPercent / 100;
    long long result = p.price - cut;
    return result < 1 ? 1 : result;
}

// Approved waste of a category. specialized=false -> recyclable waste,
// specialized=true -> waste that needs specialized treatment.
inline long long collectedGrams(int catIdx, bool specialized) {
    long long total = 0;
    for (size_t i = 0; i < db.reports.size(); ++i) {
        const Report& r = db.reports[i];
        if (r.status == STATUS_APPROVED && r.category == CATEGORY_NAMES[catIdx] && (r.specialized == 1) == specialized)
            total += r.confirmedGrams;
    }
    return total;
}

inline long long recycledGrams(int catIdx) {
    long long total = 0;
    for (size_t i = 0; i < db.recycling.size(); ++i)
        if (db.recycling[i].category == CATEGORY_NAMES[catIdx]) total += db.recycling[i].usedGrams;
    return total;
}

// Inventory is calculated from saved records, so it can never contain duplicates.
inline long long availableGrams(int catIdx) { return collectedGrams(catIdx, false) - recycledGrams(catIdx); }

// Sum of points (absolute value) of one transaction type; empty userId = all users.
inline long long sumPoints(const string& userId, const string& type) {
    long long total = 0;
    for (size_t i = 0; i < db.transactions.size(); ++i) {
        const Transaction& t = db.transactions[i];
        if (t.type == type && (userId.empty() || t.userId == userId)) total += (t.points < 0 ? -t.points : t.points);
    }
    return total;
}

inline void addTransaction(const string& userId, const string& type, const string& refId, long long points,
                    long long bdt, const string& method, const string& mobile, long long balanceAfter,
                    const string& status, string& txnIdOut) {
    Transaction t;
    t.txnId = newTransactionId();
    t.userId = userId; t.type = type; t.refId = refId; t.points = points; t.bdt = bdt;
    t.method = method; t.mobile = mobile; t.dateTime = currentDateTime();
    t.balanceAfter = balanceAfter; t.status = status;
    db.transactions.push_back(t);
    txnIdOut = t.txnId;
}

// ----------------------------------------------------------------------------
// Tables and display helpers
// ----------------------------------------------------------------------------
inline void showCategoryTable() {
    cout << "\n  No  Waste Category          Points/KG\n";
    cout << "  --------------------------------------\n";
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        cout << "  " << left << setw(4) << (i + 1) << setw(24) << CATEGORY_NAMES[i] << CATEGORY_RATES[i] << "\n";
    cout << "  --------------------------------------\n";
}

inline string reportPointsText(const Report& r) {
    if (r.status == STATUS_APPROVED) return to_string(r.awardedPoints);
    if (r.status == STATUS_REJECTED) return "0";
    if (r.status == STATUS_COLLECTED) return to_string(calcPoints(r.confirmedGrams, categoryIndex(r.category))) + "*";
    return to_string(r.potentialPoints) + "*";
}

inline void printReportTableCitizen(const vector<int>& rows) {
    string sep = "+" + string(9, '-') + "+" + string(12, '-') + "+" + string(6, '-') + "+" + string(22, '-') +
                 "+" + string(12, '-') + "+" + string(11, '-') + "+" + string(9, '-') + "+";
    cout << sep << "\n";
    cout << "| " << left << setw(7) << "Report" << " | " << setw(10) << "Date" << " | " << setw(4) << "Ward"
         << " | " << setw(20) << "Category" << " | " << setw(10) << "Weight(KG)" << " | " << setw(9) << "Status"
         << " | " << setw(7) << "Points" << " |\n" << sep << "\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        const Report& r = db.reports[rows[i]];
        cout << "| " << left << setw(7) << fit(r.reportId, 7) << " | " << setw(10) << fit(r.dateTime.substr(0, 10), 10)
             << " | " << setw(4) << fit(r.ward, 4) << " | " << setw(20) << fit(r.category, 20)
             << " | " << right << setw(10) << formatKg(r.weightGrams) << left << " | " << setw(9) << fit(r.status, 9)
             << " | " << setw(7) << reportPointsText(r) << " |\n";
    }
    cout << sep << "\n" << rows.size() << " report(s) shown.\n";
    cout << "(* = not final: points are awarded only after the admin approves the collected weight)\n";
}

inline void printReportTableAdmin(const vector<int>& rows) {
    string sep = "+" + string(9, '-') + "+" + string(11, '-') + "+" + string(16, '-') + "+" + string(10, '-') +
                 "+" + string(6, '-') + "+" + string(22, '-') + "+" + string(12, '-') + "+" + string(11, '-') +
                 "+" + string(8, '-') + "+";
    cout << sep << "\n";
    cout << "| " << left << setw(7) << "Report" << " | " << setw(9) << "Username" << " | " << setw(14) << "Citizen"
         << " | " << setw(8) << "Source" << " | " << setw(4) << "Ward" << " | " << setw(20) << "Category"
         << " | " << setw(10) << "Weight(KG)" << " | " << setw(9) << "Status" << " | " << setw(6) << "Points" << " |\n"
         << sep << "\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        const Report& r = db.reports[rows[i]];
        cout << "| " << left << setw(7) << fit(r.reportId, 7) << " | " << setw(9) << fit(r.username, 9)
             << " | " << setw(14) << fit(r.citizenName, 14) << " | " << setw(8) << fit(r.sourceType, 8)
             << " | " << setw(4) << fit(r.ward, 4) << " | " << setw(20) << fit(r.category, 20)
             << " | " << right << setw(10) << formatKg(r.weightGrams) << left << " | " << setw(9) << fit(r.status, 9)
             << " | " << setw(6) << fit(reportPointsText(r), 6) << " |\n";
    }
    cout << sep << "\n" << rows.size() << " report(s) shown.\n";
}

inline void showReportDetails(const Report& r) {
    cout << "\n----------- Report Details -----------\n";
    cout << "Report ID        : " << r.reportId << "\n";
    cout << "User ID          : " << r.userId << "\n";
    cout << "Username         : " << r.username << "\n";
    cout << "Citizen Name     : " << r.citizenName << "\n";
    cout << "Phone            : " << r.phone << "\n";
    cout << "Source Type      : " << r.sourceType << "\n";
    cout << "Ward             : " << r.ward << "\n";
    cout << "Location         : " << r.location << "\n";
    cout << "Waste Category   : " << r.category << "\n";
    cout << "Approx. Weight   : " << formatKg(r.weightGrams) << " KG\n";
    cout << "Submitted On     : " << r.dateTime << "\n";
    cout << "Status           : " << r.status << "\n";
    if (r.status == STATUS_APPROVED) {
        cout << "Collected Weight : " << formatKg(r.confirmedGrams) << " KG (weighed by collector)\n";
        cout << "Points Awarded   : " << r.awardedPoints << "\n";
        cout << "Treatment        : " << (r.specialized ? "Specialized treatment required (no points)" : "Recyclable") << "\n";
    } else if (r.status == STATUS_COLLECTED) {
        int cix = findCollectorById(r.collectorId);
        long long diff = r.confirmedGrams - r.weightGrams;
        cout << "Collector        : " << (cix >= 0 ? db.collectors[cix].name + " (" + r.collectorId + ")" : r.collectorId) << "\n";
        cout << "Collected Weight : " << formatKg(r.confirmedGrams) << " KG (weighed by collector)\n";
        cout << "Difference       : " << (diff < 0 ? "-" : "+") << formatKg(diff < 0 ? -diff : diff) << " KG (collected - reported)\n";
        cout << "Points if approved: " << calcPoints(r.confirmedGrams, categoryIndex(r.category)) << " (waiting for admin approval)\n";
    } else if (r.status == STATUS_PENDING || r.status == STATUS_ASSIGNED) {
        cout << "Potential Points : " << r.potentialPoints << " (not yet awarded)\n";
        if (r.status == STATUS_ASSIGNED) {
            int cix = findCollectorById(r.collectorId);
            cout << "Collector        : " << (cix >= 0 ? db.collectors[cix].name + " (" + r.collectorId + ")" : r.collectorId) << "\n";
        }
    } else {
        cout << "Points Awarded   : 0 (report rejected)\n";
    }
    cout << "--------------------------------------\n";
}

// Marketplace table (active products only unless showAll is true).
// Shows the normal price, the discount and the price the citizen really pays.
inline void printProductTable(bool showAll) {
    string sep = string(80, '-');
    cout << sep << "\n";
    cout << left << setw(7) << "ID" << setw(22) << "Product Name" << setw(18) << "Source Material"
         << right << setw(8) << "Price" << setw(7) << "Disc." << setw(9) << "You Pay" << setw(7) << "Stock";
    if (showAll) cout << "  State";
    cout << "\n" << sep << "\n";
    int shown = 0;
    for (size_t i = 0; i < db.products.size(); ++i) {
        const Product& p = db.products[i];
        if (!showAll && !p.active) continue;
        string disc = p.discountPercent > 0 ? to_string(p.discountPercent) + "%" : "-";
        cout << left << setw(7) << p.productId << setw(22) << fit(p.name, 20) << setw(18) << fit(p.category, 16)
             << right << setw(8) << p.price << setw(7) << disc << setw(9) << discountedPrice(p) << setw(7) << p.stock;
        if (showAll) cout << "  " << (p.active ? "Active" : "Inactive");
        cout << "\n";
        ++shown;
    }
    if (shown == 0) cout << "  (no products available)\n";
    cout << sep << "\n";
    cout << "Prices are in points. 'You Pay' is the price after the discount.\n";
}

inline void printTransactionTable(const vector<int>& rows, bool showUser) {
    if (rows.empty()) { cout << "No transactions found.\n"; return; }
    cout << left << setw(9) << "TXN ID";
    if (showUser) cout << setw(9) << "User";
    cout << setw(20) << "Date & Time" << setw(18) << "Type" << setw(8) << "Ref"
         << right << setw(9) << "Points" << setw(11) << "BDT" << setw(10) << "Balance" << "  " << left << "Status\n";
    cout << string(showUser ? 106 : 97, '-') << "\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        const Transaction& t = db.transactions[rows[i]];
        string pts = (t.points > 0 ? "+" : "") + to_string(t.points);
        cout << left << setw(9) << t.txnId;
        if (showUser) cout << setw(9) << t.userId;
        cout << setw(20) << t.dateTime << setw(18) << t.type << setw(8) << t.refId << right << setw(9) << pts
             << setw(11) << (t.bdt > 0 ? formatBdt(t.bdt) : "-") << setw(10) << t.balanceAfter << "  " << left
             << t.status << "\n";
        if (t.type == TYPE_WITHDRAW) cout << "         -> Paid via " << t.method << ", mobile " << t.mobile << "\n";
    }
    cout << string(showUser ? 106 : 97, '-') << "\n" << rows.size() << " transaction(s) shown.\n";
}

// Inventory table: collected / recycled / available for every category.
inline void showInventoryTable() {
    cout << left << setw(24) << "Waste Category" << right << setw(12) << "Collected" << setw(12) << "Recycled"
         << setw(12) << "Available" << setw(14) << "Specialized" << "\n";
    cout << string(74, '-') << "\n";
    for (int i = 0; i < NUM_CATEGORIES; ++i) {
        long long recyclable = collectedGrams(i, false);
        long long special = collectedGrams(i, true);
        cout << left << setw(24) << CATEGORY_NAMES[i] << right << setw(12) << formatKg(recyclable)
             << setw(12) << formatKg(recycledGrams(i)) << setw(12) << formatKg(availableGrams(i))
             << setw(14) << formatKg(special) << "\n";
    }
    cout << string(74, '-') << "\n";
    cout << "All weights in KG.\n";
}
