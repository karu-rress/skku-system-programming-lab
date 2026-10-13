# Makefile for week6 assignment

# variables list
TARGET = w6
CC = gcc
OBJECTS = w6.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) -o $@ $^ -ledit

w6.o: w6.c
	$(CC) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
