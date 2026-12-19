# Makefile for Week 14 assignment

CC = gcc
TARGET := w14
CFLAGS = -Wall -Wextra -Werror -std=gnu2x -pthread
LDLIBS = -lbsd

all: $(TARGET)

$(TARGET): w14.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

.PHONY: clean
clean:
	rm -f $(TARGET)
