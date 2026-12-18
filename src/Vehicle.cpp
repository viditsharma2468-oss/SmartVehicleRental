#include "Vehicle.h"
#include "InputHelper.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <utility>
#include <vector>

Vehicle::Vehicle(int id, std::string model, double rentPerDay, bool available)
    : id(id), model(std::move(model)), rentPerDay(rentPerDay), available(available) {}

int Vehicle::getId() const { return id; }
const std::string& Vehicle::getModel() const { return model; }
double Vehicle::getRentPerDay() const { return rentPerDay; }
bool Vehicle::isAvailable() const { return available; }
void Vehicle::setAvailable(bool status) { available = status; }

std::string Vehicle::toFile() const {
    std::ostringstream out;
    out << getType() << "|" << id << "|" << model << "|"
        << std::fixed << std::setprecision(2) << rentPerDay << "|"
        << (available ? 1 : 0);
    return out.str();
}

std::unique_ptr<Vehicle> Vehicle::fromFileLine(const std::string& line) {
    std::vector<std::string> parts = InputHelper::splitPipe(line);
    if (parts.size() < 6) {
        return nullptr;
    }

    try {
        const std::string& type = parts[0];
        int id = std::stoi(parts[1]);
        const std::string& model = parts[2];
        double rent = std::stod(parts[3]);
        bool available = (parts[4] == "1");
        int extra = std::stoi(parts[5]);

        if (id <= 0 || model.empty() || rent <= 0.0 || extra <= 0) {
            return nullptr;
        }
        if (type == "Car") {
            return std::make_unique<Car>(id, model, rent, extra, available);
        }
        if (type == "Bike") {
            return std::make_unique<Bike>(id, model, rent, extra, available);
        }
    } catch (...) {
        return nullptr;
    }
    return nullptr;
}

Car::Car(int id, std::string model, double rentPerDay, int seats, bool available)
    : Vehicle(id, std::move(model), rentPerDay, available), seats(seats) {}

int Car::getSeats() const { return seats; }
std::string Car::getType() const { return "Car"; }
std::string Car::getDetails() const { return std::to_string(seats) + " seats"; }

void Car::display() const {
    std::cout << std::left
              << std::setw(6) << id
              << std::setw(10) << getType()
              << std::setw(24) << model
              << std::right << std::setw(10) << std::fixed << std::setprecision(2) << rentPerDay
              << "   "
              << std::left << std::setw(12) << (available ? "Available" : "Rented")
              << getDetails() << "\n";
}

std::string Car::toFile() const {
    return Vehicle::toFile() + "|" + std::to_string(seats);
}

Bike::Bike(int id, std::string model, double rentPerDay, int engineCC, bool available)
    : Vehicle(id, std::move(model), rentPerDay, available), engineCC(engineCC) {}

int Bike::getEngineCC() const { return engineCC; }
std::string Bike::getType() const { return "Bike"; }
std::string Bike::getDetails() const { return std::to_string(engineCC) + " CC"; }

void Bike::display() const {
    std::cout << std::left
              << std::setw(6) << id
              << std::setw(10) << getType()
              << std::setw(24) << model
              << std::right << std::setw(10) << std::fixed << std::setprecision(2) << rentPerDay
              << "   "
              << std::left << std::setw(12) << (available ? "Available" : "Rented")
              << getDetails() << "\n";
}

std::string Bike::toFile() const {
    return Vehicle::toFile() + "|" + std::to_string(engineCC);
}
