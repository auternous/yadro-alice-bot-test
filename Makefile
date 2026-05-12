CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic

TARGET = build/task

all: $(TARGET)

$(TARGET): main.cpp
	mkdir -p build
	$(CXX) $(CXXFLAGS) main.cpp -o $(TARGET)

run: all
	./$(TARGET) in.txt

clean:
	rm -rf build result.txt