#ifndef VEHICLE_H
#define VEHICLE_H

#include <memory>
#include <string>

/**
 * Abstract base class representing any rentable vehicle.
 * Demonstrates abstraction, encapsulation, inheritance, and runtime polymorphism.
 */
class Vehicle {
protected:
    int id;
    std::string model;
    double rentPerDay;
    bool available;

public:
    Vehicle(int id, std::string model, double rentPerDay, bool available = true);
    virtual ~Vehicle() = default;

    int getId() const;
    const std::string& getModel() const;
    double getRentPerDay() const;
    bool isAvailable() const;
    void setAvailable(bool status);

    virtual std::string getType() const = 0;
    virtual std::string getDetails() const = 0;
    virtual void display() const = 0;
    virtual std::string toFile() const;

    static std::unique_ptr<Vehicle> fromFileLine(const std::string& line);
};

class Car : public Vehicle {
private:
    int seats;

public:
    Car(int id, std::string model, double rentPerDay, int seats, bool available = true);

    int getSeats() const;
    std::string getType() const override;
    std::string getDetails() const override;
    void display() const override;
    std::string toFile() const override;
};

class Bike : public Vehicle {
private:
    int engineCC;

public:
    Bike(int id, std::string model, double rentPerDay, int engineCC, bool available = true);

    int getEngineCC() const;
    std::string getType() const override;
    std::string getDetails() const override;
    void display() const override;
    std::string toFile() const override;
};

#endif // VEHICLE_H
