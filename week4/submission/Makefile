# Makefile for week4 assignment

# variables list
TARGET = w4
CC = gcc
OBJECTS = w4.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^

w4.o: w4.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
