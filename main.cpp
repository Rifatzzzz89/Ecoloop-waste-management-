/*
 * ============================================================================
 *  main.cpp  -  Main module (Member 3)
 *  EcoLoop - Smart City Waste Management & Recycling Marketplace System
 *  Tagline : Turn Waste into Wealth.
 * ----------------------------------------------------------------------------
 *  Project files
 *    common.h   - Member 1 : structs, helpers, validation, file handling
 *    citizen.h  - Member 2 : Citizen Module
 *    admin.h    - Member 3 : Admin Module
 *    collector.h- Collector Module (field worker who weighs and collects waste)
 *    main.cpp   - main menu, loads data, joins all parts together
 *
 *  Build : g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o ecoloop
 *          (all .h files must be in the same folder as main.cpp)
 *  Run   : ./ecoloop      (Windows: ecoloop.exe)
 * ============================================================================
 */

#include "common.h"
#include "citizen.h"
#include "admin.h"
#include "collector.h"


// ----------------------------------------------------------------------------
// About and main
// ----------------------------------------------------------------------------
void aboutSystem() {
    printHeader("ABOUT ECOLOOP");
    cout << "EcoLoop turns waste into wealth.\n\n"
            "1. Citizens (home, hospital, industry) register and request a pickup,\n"
            "   giving an approximate (guessed) weight - no weighing machine needed.\n"
            "2. The admin assigns a collector to the request.\n"
            "3. The collector goes there, weighs the waste and marks it Collected.\n"
            "4. The admin compares the citizen weight and the collector weight, then\n"
            "   approves. Only then are points added to the citizen wallet.\n"
            "5. Approved waste goes into the inventory; the admin recycles it into\n"
            "   products for the marketplace.\n"
            "6. Citizens buy recycled products with points (with discounts), or\n"
            "   withdraw points as simulated money (5 Points = 10 BDT).\n\n"
            "Reward rates (points per KG):\n";
    for (int i = 0; i < NUM_CATEGORIES; ++i)
        cout << "  " << left << setw(24) << CATEGORY_NAMES[i] << CATEGORY_RATES[i] << "\n";
    cout << "\nCitizens only give an approximate (guessed) weight; the collector weighs the\n"
            "real waste and the admin approves the final points.\n";
}

int main() {
    // Create missing files, then load everything.
    const string files[8] = {ADMIN_FILE, USERS_FILE, REPORTS_FILE, PRODUCTS_FILE, ORDERS_FILE, TRANSACTIONS_FILE, RECYCLING_FILE, COLLECTORS_FILE};
    for (int i = 0; i < 8; ++i) ensureFileExists(files[i]);

    loadUsers();
    loadCollectors();
    loadReports();
    loadProducts();
    loadOrders();
    loadTransactions();
    loadRecycling();

    while (true) {
        cout << "\n";
        printLine('=');
        cout << "         WELCOME TO ECOLOOP\n       Turn Waste into Wealth\n";
        printLine('=');
        cout << "\n1. Citizen Panel\n2. Admin Panel\n3. Collector Panel\n4. About the System\n0. Exit\n\n";
        int choice = readChoice("Enter your choice: ");
        if (choice == 1) {
            citizenMenu();
        } else if (choice == 2) {
            if (adminLogin()) adminPanel();
            else waitForEnter();
        } else if (choice == 3) {
            int ci = collectorLogin();
            if (ci >= 0) collectorPanel(ci);
            else waitForEnter();
        } else if (choice == 4) {
            aboutSystem();
            waitForEnter();
        } else if (choice == 0) {
            break;
        } else {
            cout << "Invalid choice. Please enter 0, 1, 2, 3 or 4.\n";
            waitForEnter();
        }
    }
    cout << "\nThank you for using EcoLoop. Turn Waste into Wealth. Goodbye!\n";
    return 0;
}
