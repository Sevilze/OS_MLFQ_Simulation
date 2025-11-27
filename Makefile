# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -pedantic -std=c11 -g
LDFLAGS = -lrt

# Directories
SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj
BIN_DIR = .

# Target executable
TARGET = $(BIN_DIR)/webserver_sim

# Source files
SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/queue.c \
       $(SRC_DIR)/request.c \
       $(SRC_DIR)/mlfq.c \
       $(SRC_DIR)/signals.c

# Object files
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

# Header files
HDRS = $(INC_DIR)/config.h \
       $(INC_DIR)/queue.h \
       $(INC_DIR)/request.h \
       $(INC_DIR)/mlfq.h \
       $(INC_DIR)/signals.h

# Default target
all: $(OBJ_DIR) $(TARGET)

# Create object directory
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Link object files to create executable
$(TARGET): $(OBJS)
	@echo "Linking $@..."
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete: $@"

# Compile source files to object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(HDRS)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -I$(INC_DIR) -c -o $@ $<

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(OBJ_DIR)
	rm -f $(TARGET)
	@echo "Clean complete"

# Deep clean (includes any generated files)
distclean: clean
	rm -f *.log

# Run the simulation with default settings
run: $(TARGET)
	@echo "Running simulation..."
	./$(TARGET)

# Run with verbose output
run-verbose: $(TARGET)
	@echo "Running simulation (verbose)..."
	./$(TARGET) -v

# Run with custom parameters
run-custom: $(TARGET)
	@echo "Running simulation with 20 requests for 15 seconds..."
	./$(TARGET) -n 20 -t 15 -v

# Run tests
test: $(TARGET)
	@echo "Running basic test..."
	./$(TARGET) -n 5 -t 5
	@echo "Test complete"

# Debug target (with extra debug info)
debug: CFLAGS += -DDEBUG -O0
debug: clean all

# Release target (optimized)
release: CFLAGS += -O2 -DNDEBUG
release: clean all

# Show help
help:
	@echo "MLFQ Web Server Simulation - Build Targets"
	@echo ""
	@echo "  make          - Build the simulation"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make run      - Build and run with defaults"
	@echo "  make run-verbose - Build and run with verbose output"
	@echo "  make run-custom  - Run with 20 requests, 15 seconds"
	@echo "  make test     - Run a quick test"
	@echo "  make debug    - Build with debug symbols"
	@echo "  make release  - Build optimized version"
	@echo "  make help     - Show this help"

.PHONY: all clean distclean run run-verbose run-custom test debug release help
