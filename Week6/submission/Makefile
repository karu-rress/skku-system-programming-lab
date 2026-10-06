# Makefile for week6 assignment

# variables list
TARGET = w6
CC = gcc
OBJECTS = w6.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ -ledit

w5.o: w5.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
