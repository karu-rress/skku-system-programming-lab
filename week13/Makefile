# Makefile for Week 13 assignment

# Compilation flags
CC = gcc
CFLAGS = -Wall -Wextra -std=gnu2x -pthread

# Executable file
TARGET = w13

# Source files and object files
SRCS = $(wildcard *.c)
OBJS := $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
