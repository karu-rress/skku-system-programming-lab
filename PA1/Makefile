# Makefile for PA1

# Compilation flags
CC = gcc
CFLAGS = -Wall -Wextra -O2

# Executable file
TARGET = pa1

# Source files and object files
SRCS = $(wildcard *.c)
OBJS := $(SRCS:.c=.o)

# Commands
.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)