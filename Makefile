CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++17

all: toolkit hello_program

toolkit: main.cpp
	$(CXX) $(CXXFLAGS) -o toolkit main.cpp

hello_program: hello_program.cpp
	$(CXX) $(CXXFLAGS) -o hello_program hello_program.cpp

run: all
	./toolkit

clean:
	rm -f toolkit hello_program

.PHONY: all run clean
