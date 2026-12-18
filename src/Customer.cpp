#include "Customer.h"
#include "InputHelper.h"

#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

Customer::Customer(int id, std::string name, std::string phone)
    : id(id), name(std::move(name)), phone(std::move(phone)) {}

int Customer::getId() const { return id; }
const std::string& Customer::getName() const { return name; }
const std::string& Customer::getPhone() const { return phone; }

void Customer::display() const {
    std::cout << std::left
              << std::setw(8) << id
              << std::setw(26) << name
              << phone << "\n";
}

std::string Customer::toFile() const {
    return std::to_string(id) + "|" + name + "|" + phone;
}

std::optional<Customer> Customer::fromFileLine(const std::string& line) {
    std::vector<std::string> parts = InputHelper::splitPipe(line);
    if (parts.size() < 3) {
        return std::nullopt;
    }
    try {
        int id = std::stoi(parts[0]);
        if (id <= 0 || parts[1].empty() || parts[2].empty()) {
            return std::nullopt;
        }
        return Customer(id, parts[1], parts[2]);
    } catch (...) {
        return std::nullopt;
    }
}
