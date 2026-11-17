# Makefile for week5 assignment

# variables list
TARGET = w5
CC = gcc
OBJECTS = w5.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ -ledit

w5.o: w5.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
