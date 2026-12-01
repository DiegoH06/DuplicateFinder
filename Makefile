CXX ?= g++
CXXFLAGS ?= -std=c++20 -O2 -DNDEBUG -Wall -Wextra -Wpedantic
LDFLAGS ?= -static
TARGET := DuplicateFinder.exe
SOURCES := src/main.cpp src/scanner/Scanner.cpp src/hashing/Sha256.cpp src/reporting/Reporter.cpp
OBJECTS := $(SOURCES:.cpp=.o)

.PHONY: all clean test
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) $(LDFLAGS) -o $@

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJECTS) $(TARGET) DuplicateFinder scanner_tests.exe

test: $(TARGET)
	$(CXX) $(CXXFLAGS) tests/scanner_tests.cpp src/scanner/Scanner.cpp src/hashing/Sha256.cpp -o scanner_tests.exe
	./scanner_tests.exe
	powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_cli.ps1 -ExePath "$(TARGET)"
