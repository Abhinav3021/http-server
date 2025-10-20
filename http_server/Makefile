# C++ Compiler
CXX = g++

# Compiler flags
# -std=c++17: Use C++17 standard
# -pthread: Link with the pthreads library for threading
# -O2: Optimization level 2 for performance
# -Wall: Enable all warnings
CXXFLAGS = -std=c++17 -pthread -O2 -Wall

# Source file
SRCS = main.cpp

# Executable name
TARGET = http_server

# Default target
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS)

# Clean target to remove generated files
clean:
	rm -f $(TARGET)

.PHONY: all clean
