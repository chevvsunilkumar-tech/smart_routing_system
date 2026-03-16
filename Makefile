# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -Wall -std=c++20 -pthread

# Target executable name
TARGET = warehouse_router

# Source files
SRCS = main.cpp predicted_weight.cpp

# Object files
OBJS = $(SRCS:.cpp=.o)

# Header files
HEADERS = warehouse_shortest_path.h header.h

# Default rule
all: $(TARGET)

# Link object files to create executable
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

# Compile .cpp to .o
%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean rule
clean:
	rm -f $(OBJS) $(TARGET)

run: all
	./warehouse_router
