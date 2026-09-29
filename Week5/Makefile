# Makefile for week5 assignment

# variables list
TARGET=w5
CC=gcc
CFLAGS=-ledit
OBJECTS=w5.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

w5.o: w5.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
