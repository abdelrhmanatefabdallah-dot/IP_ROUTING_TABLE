# Simple build without CMake:  make        -> builds ./routing_table
#                               make test   -> builds and runs the automatic tests
#                               make clean
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
INCLUDES  = -Iinclude
SOURCES   = $(wildcard src/*.cpp)
TARGET    = routing_table

$(TARGET): $(SOURCES) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SOURCES) -o $(TARGET)

test: $(TARGET)
	./$(TARGET) --test

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: test clean
