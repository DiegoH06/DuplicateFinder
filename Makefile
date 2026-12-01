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
	$(RM) $(OBJECTS) $(TARGET) DuplicateFinder

test: $(TARGET)
	python tests/test_cli.py ./$(TARGET)
