#ifndef RENTAL_H
#define RENTAL_H

#include <optional>
#include <string>

/**
 * Represents a vehicle rental transaction, including late-fee calculation
 * and printable invoice formatting.
 */
class Rental {
public:
    static constexpr double LATE_FEE_MULTIPLIER = 1.5;

private:
    int rentalId;
    int customerId;
    int vehicleId;
    int plannedDays;
    int actualDays;
    double rentPerDay;
    double baseTotal;
    double lateFee;
    double finalTotal;
    bool returned;

public:
    Rental(int rentalId, int customerId, int vehicleId,
           int plannedDays, double rentPerDay);

    Rental(int rentalId, int customerId, int vehicleId,
           int plannedDays, int actualDays, double rentPerDay,
           double baseTotal, double lateFee, double finalTotal, bool returned);

    int getRentalId() const;
    int getCustomerId() const;
    int getVehicleId() const;
    int getPlannedDays() const;
    int getActualDays() const;
    double getRentPerDay() const;
    double getBaseTotal() const;
    double getLateFee() const;
    double getFinalTotal() const;
    bool isReturned() const;

    void completeReturn(int usedDays);

    std::string formatBookingReceipt(const std::string& customerName,
                                     const std::string& customerPhone,
                                     const std::string& vehicleType,
                                     const std::string& vehicleModel) const;

    std::string formatFinalInvoice(const std::string& customerName,
                                   const std::string& customerPhone,
                                   const std::string& vehicleType,
                                   const std::string& vehicleModel) const;

    std::string toFile() const;

    static std::optional<Rental> fromFileLine(const std::string& line);
};

#endif // RENTAL_H
