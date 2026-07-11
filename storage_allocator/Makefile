CC        := gcc
CFLAGS    := -Wall -Wextra -std=c99 -Iinclude
SRCDIR    := src
BUILDDIR  := build
TARGET    := bin/program

# Automatically find all .c files in src/ and map them to build/ .o files
SRCS      := $(wildcard $(SRCDIR)/*.c)
OBJS      := $(patsubst $(SRCDIR)/%.c,$(BUILDDIR)/%.o,$(SRCS))

.PHONY: all clean run

all: $(TARGET)

# Link the executable
$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CC) $(OBJS) -o $(TARGET)

# Compile source files to object files
$(BUILDDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@

# Clean up build artifacts
clean:
	rm -rf $(BUILDDIR) bin

# Quick command to compile and run immediately
run: all
	./$(TARGET)
