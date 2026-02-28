# Variables
CXX = g++
CXXFLAGS = -Wall -Wextra -g -std=c++20
TARGET = server
SRC = main.cpp

# Default rule
all: $(TARGET)

# Link the object files to create the executable
$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

# Clean rule to remove the binary
clean:
	rm -f $(TARGET)

# Phony targets (not actual files)
.PHONY: all clean