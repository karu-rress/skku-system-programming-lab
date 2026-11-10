# Makefile for Week 7 assignment

# Compilation flags
CC = gcc
CFLAGS = -Wall -Wextra -std=gnu2x

# Executable file
TARGET = w7

# Source files and object files
SRCS = $(wildcard *.c)
OBJS := $(SRCS:.c=.o)

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ -ledit

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)