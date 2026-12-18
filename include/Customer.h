#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <optional>
#include <string>

/**
 * Represents a registered rental customer.
 */
class Customer {
private:
    int id;
    std::string name;
    std::string phone;

public:
    Customer(int id, std::string name, std::string phone);

    int getId() const;
    const std::string& getName() const;
    const std::string& getPhone() const;

    void display() const;
    std::string toFile() const;

    static std::optional<Customer> fromFileLine(const std::string& line);
};

#endif // CUSTOMER_H
