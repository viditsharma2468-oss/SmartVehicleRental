#ifndef RENTAL_SYSTEM_H
#define RENTAL_SYSTEM_H

#include "Customer.h"
#include "Rental.h"
#include "Vehicle.h"

#include <memory>
#include <string>
#include <vector>

/**
 * Coordinates vehicles, customers, rental operations, search/filtering,
 * invoice generation, admin management, and persistent file storage.
 */
class RentalSystem {
private:
    std::vector<std::unique_ptr<Vehicle>> vehicles;
    std::vector<Customer> customers;
    std::vector<Rental> rentals;

    int nextVehicleId = 1;
    int nextCustomerId = 1;
    int nextRentalId = 1;

    Vehicle* findVehicle(int id);
    const Vehicle* findVehicle(int id) const;
    Customer* findCustomer(int id);
    const Customer* findCustomer(int id) const;
    Rental* findRental(int id);
    const Rental* findRental(int id) const;

    void ensureDataDirs() const;
    void loadAll();
    void saveAll() const;
    void seedSampleVehicles();
    bool saveInvoiceFile(const Rental& rental, const std::string& invoiceText) const;

    void printVehicleTableHeader() const;
    void showVehicles(bool onlyAvailable = false) const;
    void searchVehicles() const;

    void showCustomers() const;
    void searchCustomers() const;
    void registerCustomer();

    void rentVehicle();
    void returnVehicle();
    void showHistory(bool onlyActive = false) const;
    void rentalHistoryMenu() const;
    void viewOrPrintInvoice() const;

    void addVehicle();
    void removeVehicle();
    void showRevenueSummary() const;
    void adminMenu();

public:
    RentalSystem();
    void run();
};

#endif // RENTAL_SYSTEM_H
