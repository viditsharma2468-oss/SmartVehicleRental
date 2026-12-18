SMART VEHICLE RENTAL MANAGEMENT SYSTEM
Modular C++17 OOP Console Project

PROJECT STRUCTURE
SmartVehicleRental/
  include/
    Customer.h
    InputHelper.h
    Rental.h
    RentalSystem.h
    Vehicle.h
  src/
    Customer.cpp
    InputHelper.cpp
    Rental.cpp
    RentalSystem.cpp
    Vehicle.cpp
    main.cpp
  Data/
    vehicles.txt
    customers.txt
    rentals.txt
    Invoices/
  Makefile
  build.bat
  rental.exe

HOW TO COMPILE & RUN (Windows + VS Code)
1. Open the SmartVehicleRental folder in VS Code.
2. Make sure MinGW/G++ (C++17 or newer) is installed.
3. Open Terminal > New Terminal and run either:
   .\build.bat
   OR:
   g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/InputHelper.cpp src/Vehicle.cpp src/Customer.cpp src/Rental.cpp src/RentalSystem.cpp -o rental.exe
4. Run the program from the SmartVehicleRental folder:
   .\rental.exe

IMPORTANT:
- Always run .\rental.exe from the SmartVehicleRental root folder so it reads/writes Data/.
- Sample vehicles are added automatically on first run if Data/vehicles.txt is empty.
- Admin demo credentials:
  Username: admin
  Password: admin123

FEATURES
- Multi-file modular C++17 OOP architecture (separate .h and .cpp files)
- Full input validation (safe line-based integer/decimal/phone parsing, multi-word names & models)
- Admin Panel: add/remove vehicles, search vehicles & customers, revenue & fleet summary
- Customer registration with phone validation
- Search & filter vehicles by keyword, type (Car/Bike), availability, and maximum daily rent
- Rent vehicle with automatic booking receipt
- Return vehicle with automatic late-fee calculation (1.5x daily rate per extra day)
- Printable final invoice generation saved to Data/Invoices/invoice_<id>.txt
- Persistent file storage in Data/ (vehicles, customers, rentals)

OOP CONCEPTS
- Encapsulation: private attributes and controlled methods across Vehicle, Customer, Rental, and RentalSystem
- Inheritance: Car and Bike inherit from Vehicle
- Abstraction: Vehicle is an abstract base class with pure virtual methods
- Runtime Polymorphism: virtual getType(), getDetails(), display(), and toFile()
- Modularity & Namespaces: InputHelper namespace and separated header/implementation units
