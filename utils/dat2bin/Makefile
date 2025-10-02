# Compiler and flags
CC := gcc
CFLAGS := -O3 -march=native -ffast-math -funroll-loops -Wall -Wextra -lm -fopt-info-vec -fopenmp

# Output binary
TARGET := dat2bin
SRCS := dat2bin.c

# Default rule
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

# Clean rule
clean:
	rm -f $(TARGET)
