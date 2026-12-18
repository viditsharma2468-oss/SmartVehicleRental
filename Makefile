CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
TARGET = rental.exe
SRCS = src/main.cpp src/InputHelper.cpp src/Vehicle.cpp src/Customer.cpp src/Rental.cpp src/RentalSystem.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean
