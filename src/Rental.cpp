#include "Rental.h"
#include "InputHelper.h"

#include <iomanip>
#include <sstream>
#include <vector>

Rental::Rental(int rentalId, int customerId, int vehicleId,
               int plannedDays, double rentPerDay)
    : rentalId(rentalId),
      customerId(customerId),
      vehicleId(vehicleId),
      plannedDays(plannedDays),
      actualDays(0),
      rentPerDay(rentPerDay),
      baseTotal(plannedDays * rentPerDay),
      lateFee(0.0),
      finalTotal(plannedDays * rentPerDay),
      returned(false) {}

Rental::Rental(int rentalId, int customerId, int vehicleId,
               int plannedDays, int actualDays, double rentPerDay,
               double baseTotal, double lateFee, double finalTotal, bool returned)
    : rentalId(rentalId),
      customerId(customerId),
      vehicleId(vehicleId),
      plannedDays(plannedDays),
      actualDays(actualDays),
      rentPerDay(rentPerDay),
      baseTotal(baseTotal),
      lateFee(lateFee),
      finalTotal(finalTotal),
      returned(returned) {}

int Rental::getRentalId() const { return rentalId; }
int Rental::getCustomerId() const { return customerId; }
int Rental::getVehicleId() const { return vehicleId; }
int Rental::getPlannedDays() const { return plannedDays; }
int Rental::getActualDays() const { return actualDays; }
double Rental::getRentPerDay() const { return rentPerDay; }
double Rental::getBaseTotal() const { return baseTotal; }
double Rental::getLateFee() const { return lateFee; }
double Rental::getFinalTotal() const { return finalTotal; }
bool Rental::isReturned() const { return returned; }

void Rental::completeReturn(int usedDays) {
    actualDays = usedDays;
    if (actualDays > plannedDays) {
        int extraDays = actualDays - plannedDays;
        lateFee = extraDays * rentPerDay * LATE_FEE_MULTIPLIER;
    } else {
        lateFee = 0.0;
    }
    finalTotal = baseTotal + lateFee;
    returned = true;
}

std::string Rental::formatBookingReceipt(const std::string& customerName,
                                         const std::string& customerPhone,
                                         const std::string& vehicleType,
                                         const std::string& vehicleModel) const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    out << "\n============ RENTAL BOOKING RECEIPT ============\n"
        << "Rental ID      : #" << rentalId << "\n"
        << "Status         : Active\n"
        << "------------------------------------------------\n"
        << "Customer       : " << customerName << " (ID: " << customerId << ")\n"
        << "Phone          : " << customerPhone << "\n"
        << "Vehicle        : [" << vehicleType << "] " << vehicleModel
        << " (ID: " << vehicleId << ")\n"
        << "------------------------------------------------\n"
        << "Planned Days   : " << plannedDays << "\n"
        << "Rent Per Day   : Rs. " << rentPerDay << "\n"
        << "Estimated Total: Rs. " << baseTotal << "\n"
        << "Late Fee Policy: 1.5x daily rent per extra day\n"
        << "================================================\n";
    return out.str();
}

std::string Rental::formatFinalInvoice(const std::string& customerName,
                                       const std::string& customerPhone,
                                       const std::string& vehicleType,
                                       const std::string& vehicleModel) const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2);
    int extraDays = (actualDays > plannedDays) ? (actualDays - plannedDays) : 0;

    out << "\n================ FINAL INVOICE =================\n"
        << "Invoice / Rental ID : #" << rentalId << "\n"
        << "Status              : " << (returned ? "Returned (Paid)" : "Active") << "\n"
        << "------------------------------------------------\n"
        << "Customer            : " << customerName << " (ID: " << customerId << ")\n"
        << "Phone               : " << customerPhone << "\n"
        << "Vehicle             : [" << vehicleType << "] " << vehicleModel
        << " (ID: " << vehicleId << ")\n"
        << "------------------------------------------------\n"
        << "Planned Days        : " << plannedDays << "\n"
        << "Actual Days Used    : " << actualDays << "\n"
        << "Extra / Late Days   : " << extraDays << "\n"
        << "Rate Per Day        : Rs. " << rentPerDay << "\n"
        << "Base Rental Charge  : Rs. " << baseTotal << "\n"
        << "Late Fee (1.5x/day) : Rs. " << lateFee << "\n"
        << "------------------------------------------------\n"
        << "GRAND TOTAL         : Rs. " << finalTotal << "\n"
        << "================================================\n";
    return out.str();
}

std::string Rental::toFile() const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2)
        << rentalId << "|" << customerId << "|" << vehicleId << "|"
        << plannedDays << "|" << actualDays << "|" << rentPerDay << "|"
        << baseTotal << "|" << lateFee << "|" << finalTotal << "|"
        << (returned ? 1 : 0);
    return out.str();
}

std::optional<Rental> Rental::fromFileLine(const std::string& line) {
    std::vector<std::string> parts = InputHelper::splitPipe(line);
    try {
        if (parts.size() == 10) {
            int rId = std::stoi(parts[0]);
            int cId = std::stoi(parts[1]);
            int vId = std::stoi(parts[2]);
            int planned = std::stoi(parts[3]);
            int actual = std::stoi(parts[4]);
            double rate = std::stod(parts[5]);
            double base = std::stod(parts[6]);
            double late = std::stod(parts[7]);
            double total = std::stod(parts[8]);
            bool isRet = (parts[9] == "1");
            if (rId <= 0 || cId <= 0 || vId <= 0 || planned <= 0 || rate <= 0.0) {
                return std::nullopt;
            }
            return Rental(rId, cId, vId, planned, actual, rate, base, late, total, isRet);
        }

        // Backward-compatible support for legacy 6-field format
        if (parts.size() == 6) {
            int rId = std::stoi(parts[0]);
            int cId = std::stoi(parts[1]);
            int vId = std::stoi(parts[2]);
            int planned = std::stoi(parts[3]);
            double total = std::stod(parts[4]);
            bool isRet = (parts[5] == "1");
            if (rId <= 0 || cId <= 0 || vId <= 0 || planned <= 0 || total <= 0.0) {
                return std::nullopt;
            }
            double rate = total / planned;
            return Rental(rId, cId, vId, planned, isRet ? planned : 0, rate,
                          total, 0.0, total, isRet);
        }
    } catch (...) {
        return std::nullopt;
    }
    return std::nullopt;
}
