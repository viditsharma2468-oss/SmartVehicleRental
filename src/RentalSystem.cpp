#include "RentalSystem.h"
#include "InputHelper.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>

namespace fs = std::filesystem;

namespace {
const std::string DATA_DIR = "Data";
const std::string INVOICES_DIR = "Data/Invoices";
const std::string VEHICLES_FILE = "Data/vehicles.txt";
const std::string CUSTOMERS_FILE = "Data/customers.txt";
const std::string RENTALS_FILE = "Data/rentals.txt";

const std::string ADMIN_USER = "admin";
const std::string ADMIN_PASS = "admin123";
} // namespace

RentalSystem::RentalSystem() {
    ensureDataDirs();
    loadAll();
    seedSampleVehicles();
}

void RentalSystem::ensureDataDirs() const {
    std::error_code ec;
    fs::create_directories(DATA_DIR, ec);
    fs::create_directories(INVOICES_DIR, ec);
}

Vehicle* RentalSystem::findVehicle(int id) {
    for (auto& v : vehicles) {
        if (v->getId() == id) return v.get();
    }
    return nullptr;
}

const Vehicle* RentalSystem::findVehicle(int id) const {
    for (const auto& v : vehicles) {
        if (v->getId() == id) return v.get();
    }
    return nullptr;
}

Customer* RentalSystem::findCustomer(int id) {
    for (auto& c : customers) {
        if (c.getId() == id) return &c;
    }
    return nullptr;
}

const Customer* RentalSystem::findCustomer(int id) const {
    for (const auto& c : customers) {
        if (c.getId() == id) return &c;
    }
    return nullptr;
}

Rental* RentalSystem::findRental(int id) {
    for (auto& r : rentals) {
        if (r.getRentalId() == id) return &r;
    }
    return nullptr;
}

const Rental* RentalSystem::findRental(int id) const {
    for (const auto& r : rentals) {
        if (r.getRentalId() == id) return &r;
    }
    return nullptr;
}

void RentalSystem::saveAll() const {
    ensureDataDirs();

    std::ofstream vf(VEHICLES_FILE);
    for (const auto& v : vehicles) {
        vf << v->toFile() << "\n";
    }

    std::ofstream cf(CUSTOMERS_FILE);
    for (const auto& c : customers) {
        cf << c.toFile() << "\n";
    }

    std::ofstream rf(RENTALS_FILE);
    for (const auto& r : rentals) {
        rf << r.toFile() << "\n";
    }
}

namespace {
std::string stripUtf8Bom(const std::string& line) {
    if (line.size() >= 3 &&
        static_cast<unsigned char>(line[0]) == 0xEF &&
        static_cast<unsigned char>(line[1]) == 0xBB &&
        static_cast<unsigned char>(line[2]) == 0xBF) {
        return line.substr(3);
    }
    return line;
}
} // namespace

void RentalSystem::loadAll() {
    std::string line;

    std::ifstream vf(VEHICLES_FILE);
    while (std::getline(vf, line)) {
        line = InputHelper::trim(stripUtf8Bom(line));
        if (line.empty()) continue;
        auto v = Vehicle::fromFileLine(line);
        if (v) {
            nextVehicleId = std::max(nextVehicleId, v->getId() + 1);
            vehicles.push_back(std::move(v));
        }
    }

    std::ifstream cf(CUSTOMERS_FILE);
    while (std::getline(cf, line)) {
        line = InputHelper::trim(stripUtf8Bom(line));
        if (line.empty()) continue;
        auto c = Customer::fromFileLine(line);
        if (c) {
            nextCustomerId = std::max(nextCustomerId, c->getId() + 1);
            customers.push_back(*c);
        }
    }

    std::ifstream rf(RENTALS_FILE);
    while (std::getline(rf, line)) {
        line = InputHelper::trim(stripUtf8Bom(line));
        if (line.empty()) continue;
        auto r = Rental::fromFileLine(line);
        if (r) {
            nextRentalId = std::max(nextRentalId, r->getRentalId() + 1);
            rentals.push_back(*r);
        }
    }
}

void RentalSystem::seedSampleVehicles() {
    if (!vehicles.empty()) return;
    vehicles.push_back(std::make_unique<Car>(nextVehicleId++, "Maruti Swift", 1500.0, 5));
    vehicles.push_back(std::make_unique<Car>(nextVehicleId++, "Hyundai i20", 1800.0, 5));
    vehicles.push_back(std::make_unique<Bike>(nextVehicleId++, "Honda Activa", 400.0, 110));
    vehicles.push_back(std::make_unique<Bike>(nextVehicleId++, "Royal Enfield 350", 900.0, 350));
    saveAll();
}

bool RentalSystem::saveInvoiceFile(const Rental& rental, const std::string& invoiceText) const {
    ensureDataDirs();
    std::string path = INVOICES_DIR + "/invoice_" + std::to_string(rental.getRentalId()) + ".txt";
    std::ofstream out(path);
    if (!out) return false;
    out << invoiceText;
    return out.good();
}

void RentalSystem::printVehicleTableHeader() const {
    std::cout << "\nID    Type      Model                     Rent/Day   Status      Details\n"
              << "-----------------------------------------------------------------------------\n";
}

void RentalSystem::showVehicles(bool onlyAvailable) const {
    printVehicleTableHeader();
    bool found = false;
    for (const auto& v : vehicles) {
        if (!onlyAvailable || v->isAvailable()) {
            v->display();
            found = true;
        }
    }
    if (!found) {
        std::cout << "No matching vehicles found.\n";
    }
}

void RentalSystem::searchVehicles() const {
    std::cout << "\n--- Search & Filter Vehicles ---\n"
              << "1. Search by Model Keyword\n"
              << "2. Filter by Type (Car / Bike)\n"
              << "3. Filter by Maximum Rent Per Day\n"
              << "4. Back\n";
    int choice = InputHelper::readInt("Choose option: ", 1, 4);
    if (choice == 4) return;

    bool onlyAvail = InputHelper::readYesNo("Show only available vehicles?");
    std::vector<const Vehicle*> matches;

    if (choice == 1) {
        std::string kw = InputHelper::toLower(
            InputHelper::readNonEmptyLine("Enter model keyword: ", 1, 40));
        for (const auto& v : vehicles) {
            if (onlyAvail && !v->isAvailable()) continue;
            if (InputHelper::toLower(v->getModel()).find(kw) != std::string::npos) {
                matches.push_back(v.get());
            }
        }
    } else if (choice == 2) {
        int typeChoice = InputHelper::readInt("Select type (1. Car, 2. Bike): ", 1, 2);
        std::string target = (typeChoice == 1) ? "Car" : "Bike";
        for (const auto& v : vehicles) {
            if (onlyAvail && !v->isAvailable()) continue;
            if (v->getType() == target) {
                matches.push_back(v.get());
            }
        }
    } else if (choice == 3) {
        double maxRent = InputHelper::readDouble("Maximum rent per day (Rs): ", 1.0, 1000000.0);
        for (const auto& v : vehicles) {
            if (onlyAvail && !v->isAvailable()) continue;
            if (v->getRentPerDay() <= maxRent) {
                matches.push_back(v.get());
            }
        }
    }

    printVehicleTableHeader();
    if (matches.empty()) {
        std::cout << "No vehicles matched your search criteria.\n";
        return;
    }
    for (const Vehicle* v : matches) {
        v->display();
    }
}

void RentalSystem::showCustomers() const {
    std::cout << "\nID      Name                      Phone\n"
              << "------------------------------------------------\n";
    if (customers.empty()) {
        std::cout << "No customers registered.\n";
        return;
    }
    for (const auto& c : customers) {
        c.display();
    }
}

void RentalSystem::searchCustomers() const {
    if (customers.empty()) {
        std::cout << "\nNo customers registered yet.\n";
        return;
    }
    std::string kw = InputHelper::toLower(
        InputHelper::readNonEmptyLine("Enter customer ID, name, or phone keyword: ", 1, 40));

    std::cout << "\nID      Name                      Phone\n"
              << "------------------------------------------------\n";
    bool found = false;
    for (const auto& c : customers) {
        std::string idStr = std::to_string(c.getId());
        if (idStr == kw ||
            InputHelper::toLower(c.getName()).find(kw) != std::string::npos ||
            c.getPhone().find(kw) != std::string::npos) {
            c.display();
            found = true;
        }
    }
    if (!found) {
        std::cout << "No customers matched '" << kw << "'.\n";
    }
}

void RentalSystem::registerCustomer() {
    std::cout << "\n--- Register New Customer ---\n";
    std::string name = InputHelper::readNonEmptyLine("Full name: ", 2, 50);
    std::string phone = InputHelper::readPhone("Phone number (10-15 digits): ");

    int newId = nextCustomerId++;
    customers.emplace_back(newId, name, phone);
    saveAll();

    std::cout << "Customer registered successfully! Assigned Customer ID: " << newId << "\n";
}

void RentalSystem::rentVehicle() {
    if (customers.empty()) {
        std::cout << "\nNo customers registered yet. Please register a customer first.\n";
        return;
    }

    bool hasAvailable = false;
    for (const auto& v : vehicles) {
        if (v->isAvailable()) {
            hasAvailable = true;
            break;
        }
    }
    if (!hasAvailable) {
        std::cout << "\nSorry, all vehicles are currently rented out.\n";
        return;
    }

    showCustomers();
    int customerId = InputHelper::readInt("Enter Customer ID (0 to cancel): ", 0, nextCustomerId);
    if (customerId == 0) return;

    Customer* customer = findCustomer(customerId);
    if (!customer) {
        std::cout << "  [Error] Customer ID " << customerId << " not found.\n";
        return;
    }

    showVehicles(true);
    int vehicleId = InputHelper::readInt("Enter Vehicle ID to rent (0 to cancel): ", 0, nextVehicleId);
    if (vehicleId == 0) return;

    Vehicle* vehicle = findVehicle(vehicleId);
    if (!vehicle) {
        std::cout << "  [Error] Vehicle ID " << vehicleId << " not found.\n";
        return;
    }
    if (!vehicle->isAvailable()) {
        std::cout << "  [Error] Vehicle '" << vehicle->getModel() << "' is currently rented.\n";
        return;
    }

    int days = InputHelper::readInt("Planned rental days (1 - 365): ", 1, 365);

    int rentalId = nextRentalId++;
    Rental rental(rentalId, customerId, vehicleId, days, vehicle->getRentPerDay());
    vehicle->setAvailable(false);
    rentals.push_back(rental);
    saveAll();

    std::cout << rental.formatBookingReceipt(
        customer->getName(), customer->getPhone(),
        vehicle->getType(), vehicle->getModel());
}

void RentalSystem::returnVehicle() {
    showHistory(true);

    bool hasActive = false;
    for (const auto& r : rentals) {
        if (!r.isReturned()) {
            hasActive = true;
            break;
        }
    }
    if (!hasActive) {
        return;
    }

    int rentalId = InputHelper::readInt("Enter active Rental ID to return (0 to cancel): ", 0, nextRentalId);
    if (rentalId == 0) return;

    Rental* rental = findRental(rentalId);
    if (!rental || rental->isReturned()) {
        std::cout << "  [Error] Active rental ID " << rentalId << " not found.\n";
        return;
    }

    int actualDays = InputHelper::readInt("Actual days vehicle was used (1 - 730): ", 1, 730);
    rental->completeReturn(actualDays);

    Vehicle* vehicle = findVehicle(rental->getVehicleId());
    if (vehicle) {
        vehicle->setAvailable(true);
    }
    saveAll();

    const Customer* customer = findCustomer(rental->getCustomerId());
    std::string custName = customer ? customer->getName() : "Unknown";
    std::string custPhone = customer ? customer->getPhone() : "N/A";
    std::string vehType = vehicle ? vehicle->getType() : "Vehicle";
    std::string vehModel = vehicle ? vehicle->getModel() : ("ID #" + std::to_string(rental->getVehicleId()));

    std::string invoice = rental->formatFinalInvoice(custName, custPhone, vehType, vehModel);
    std::cout << invoice;

    if (saveInvoiceFile(*rental, invoice)) {
        std::cout << "Printable invoice saved to: " << INVOICES_DIR
                  << "/invoice_" << rental->getRentalId() << ".txt\n";
    }
}

void RentalSystem::showHistory(bool onlyActive) const {
    std::cout << "\nRentID  CustID  VehID  PlanDays  UsedDays  Base(Rs)    LateFee     Total(Rs)   Status\n"
              << "----------------------------------------------------------------------------------------\n";
    bool found = false;
    for (const auto& r : rentals) {
        if (onlyActive && r.isReturned()) continue;
        std::cout << std::left
                  << std::setw(8) << r.getRentalId()
                  << std::setw(8) << r.getCustomerId()
                  << std::setw(7) << r.getVehicleId()
                  << std::setw(10) << r.getPlannedDays()
                  << std::setw(10) << (r.isReturned() ? std::to_string(r.getActualDays()) : "-")
                  << std::right << std::fixed << std::setprecision(2)
                  << std::setw(10) << r.getBaseTotal() << "  "
                  << std::setw(10) << r.getLateFee() << "  "
                  << std::setw(10) << r.getFinalTotal() << "  "
                  << std::left << (r.isReturned() ? "Returned" : "Active") << "\n";
        found = true;
    }
    if (!found) {
        std::cout << (onlyActive ? "No active rentals found.\n" : "No rental records yet.\n");
    }
}

void RentalSystem::viewOrPrintInvoice() const {
    if (rentals.empty()) {
        std::cout << "\nNo rental records available.\n";
        return;
    }
    int rentalId = InputHelper::readInt("Enter Rental ID to view invoice (0 to cancel): ", 0, nextRentalId);
    if (rentalId == 0) return;

    const Rental* rental = findRental(rentalId);
    if (!rental) {
        std::cout << "  [Error] Rental ID " << rentalId << " not found.\n";
        return;
    }

    const Customer* customer = findCustomer(rental->getCustomerId());
    const Vehicle* vehicle = findVehicle(rental->getVehicleId());

    std::string custName = customer ? customer->getName() : "Unknown";
    std::string custPhone = customer ? customer->getPhone() : "N/A";
    std::string vehType = vehicle ? vehicle->getType() : "Vehicle";
    std::string vehModel = vehicle ? vehicle->getModel() : ("ID #" + std::to_string(rental->getVehicleId()));

    if (rental->isReturned()) {
        std::string invoice = rental->formatFinalInvoice(custName, custPhone, vehType, vehModel);
        std::cout << invoice;
        if (InputHelper::readYesNo("Save/overwrite printable invoice file?")) {
            if (saveInvoiceFile(*rental, invoice)) {
                std::cout << "Saved to " << INVOICES_DIR << "/invoice_"
                          << rental->getRentalId() << ".txt\n";
            }
        }
    } else {
        std::cout << rental->formatBookingReceipt(custName, custPhone, vehType, vehModel);
    }
}

void RentalSystem::rentalHistoryMenu() const {
    while (true) {
        std::cout << "\n--- Rental History & Invoices ---\n"
                  << "1. View All Rentals\n"
                  << "2. View Active Rentals Only\n"
                  << "3. View / Export Invoice by Rental ID\n"
                  << "4. Back\n";
        int choice = InputHelper::readInt("Choose option: ", 1, 4);
        switch (choice) {
            case 1: showHistory(false); break;
            case 2: showHistory(true); break;
            case 3: viewOrPrintInvoice(); break;
            case 4: return;
        }
    }
}

void RentalSystem::addVehicle() {
    std::cout << "\n--- Add New Vehicle ---\n"
              << "1. Car\n2. Bike\n3. Cancel\n";
    int type = InputHelper::readInt("Choose type: ", 1, 3);
    if (type == 3) return;

    std::string model = InputHelper::readNonEmptyLine("Enter vehicle model name: ", 2, 40);
    double rent = InputHelper::readDouble("Rent per day (Rs): ", 1.0, 500000.0);

    int newId = nextVehicleId++;
    if (type == 1) {
        int seats = InputHelper::readInt("Number of seats (1 - 60): ", 1, 60);
        vehicles.push_back(std::make_unique<Car>(newId, model, rent, seats));
    } else {
        int cc = InputHelper::readInt("Engine capacity in CC (50 - 2500): ", 50, 2500);
        vehicles.push_back(std::make_unique<Bike>(newId, model, rent, cc));
    }
    saveAll();
    std::cout << "Vehicle added successfully! Assigned Vehicle ID: " << newId << "\n";
}

void RentalSystem::removeVehicle() {
    showVehicles(false);
    if (vehicles.empty()) return;

    int id = InputHelper::readInt("Enter Vehicle ID to remove (0 to cancel): ", 0, nextVehicleId);
    if (id == 0) return;

    for (auto it = vehicles.begin(); it != vehicles.end(); ++it) {
        if ((*it)->getId() == id) {
            if (!(*it)->isAvailable()) {
                std::cout << "  [Error] Cannot remove a vehicle that is currently rented.\n";
                return;
            }
            if (InputHelper::readYesNo("Confirm removal of " + (*it)->getModel() + "?")) {
                vehicles.erase(it);
                saveAll();
                std::cout << "Vehicle removed successfully.\n";
            }
            return;
        }
    }
    std::cout << "  [Error] Vehicle ID " << id << " not found.\n";
}

void RentalSystem::showRevenueSummary() const {
    int totalCount = static_cast<int>(rentals.size());
    int activeCount = 0;
    int returnedCount = 0;
    double baseSum = 0.0;
    double lateSum = 0.0;
    double totalSum = 0.0;

    for (const auto& r : rentals) {
        if (r.isReturned()) {
            ++returnedCount;
            baseSum += r.getBaseTotal();
            lateSum += r.getLateFee();
            totalSum += r.getFinalTotal();
        } else {
            ++activeCount;
        }
    }

    std::cout << std::fixed << std::setprecision(2)
              << "\n========== REVENUE & FLEET SUMMARY ==========\n"
              << "Total Fleet Vehicles : " << vehicles.size() << "\n"
              << "Registered Customers : " << customers.size() << "\n"
              << "Total Rentals        : " << totalCount << "\n"
              << "  - Active Rentals   : " << activeCount << "\n"
              << "  - Returned Rentals : " << returnedCount << "\n"
              << "Completed Base Rent  : Rs. " << baseSum << "\n"
              << "Collected Late Fees  : Rs. " << lateSum << "\n"
              << "Total Realized Rev.  : Rs. " << totalSum << "\n"
              << "=============================================\n";
}

void RentalSystem::adminMenu() {
    std::cout << "\n--- Admin Authentication ---\n";
    std::string username = InputHelper::readNonEmptyLine("Admin username: ", 1, 30);
    std::string password = InputHelper::readNonEmptyLine("Admin password: ", 1, 30);

    if (username != ADMIN_USER || password != ADMIN_PASS) {
        std::cout << "  [Error] Incorrect username or password.\n";
        return;
    }

    while (true) {
        std::cout << "\n============= ADMIN PANEL =============\n"
                  << "1. Add Vehicle\n"
                  << "2. Remove Vehicle\n"
                  << "3. View All Vehicles\n"
                  << "4. Search Vehicles\n"
                  << "5. View All Customers\n"
                  << "6. Search Customers\n"
                  << "7. View Rental History & Invoices\n"
                  << "8. Revenue & Fleet Summary\n"
                  << "9. Back to Main Menu\n";
        int choice = InputHelper::readInt("Enter choice: ", 1, 9);

        switch (choice) {
            case 1: addVehicle(); break;
            case 2: removeVehicle(); break;
            case 3: showVehicles(false); break;
            case 4: searchVehicles(); break;
            case 5: showCustomers(); break;
            case 6: searchCustomers(); break;
            case 7: rentalHistoryMenu(); break;
            case 8: showRevenueSummary(); break;
            case 9: return;
        }
    }
}

void RentalSystem::run() {
    while (true) {
        std::cout << "\n================================================\n"
                  << "     SMART VEHICLE RENTAL MANAGEMENT SYSTEM\n"
                  << "================================================\n"
                  << "1. Register Customer\n"
                  << "2. View Available Vehicles\n"
                  << "3. Search & Filter Vehicles\n"
                  << "4. Rent a Vehicle\n"
                  << "5. Return a Vehicle & Generate Invoice\n"
                  << "6. View Rental History & Invoices\n"
                  << "7. Admin Panel\n"
                  << "8. Exit\n";
        int choice = InputHelper::readInt("Enter your choice: ", 1, 8);

        switch (choice) {
            case 1: registerCustomer(); break;
            case 2: showVehicles(true); break;
            case 3: searchVehicles(); break;
            case 4: rentVehicle(); break;
            case 5: returnVehicle(); break;
            case 6: rentalHistoryMenu(); break;
            case 7: adminMenu(); break;
            case 8:
                saveAll();
                std::cout << "Thank you for using Smart Vehicle Rental Management System.\n";
                return;
        }
    }
}
