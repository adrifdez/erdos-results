CXX := g++
CXXFLAGS := -std=c++20 -O3 -march=native -Wall -Wextra -Wno-interference-size
BIN := ../bin
PROGRAMS := $(patsubst %.cpp,$(BIN)/%,$(wildcard *.cpp))

all: $(PROGRAMS)

$(BIN)/%: %.cpp $(wildcard *.hpp)
	@mkdir -p $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: all
