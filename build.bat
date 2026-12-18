@echo off
echo Compiling Smart Vehicle Rental Management System...
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/InputHelper.cpp src/Vehicle.cpp src/Customer.cpp src/Rental.cpp src/RentalSystem.cpp -o rental.exe
if %errorlevel% neq 0 (
    echo Build FAILED!
    exit /b %errorlevel%
)
echo Build succeeded! Run .\rental.exe to start.
