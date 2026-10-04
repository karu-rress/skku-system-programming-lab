# Makefile for week3 assignment

# variables list
TARGET = w3
CC = gcc
CFLAGS = -O0
OBJECTS = plus.o minus.o main.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

plus.o: plus.c
	$(CC) $(CFLAGS) -ggdb -c $< -o $@

minus.o: minus.c
	$(CC) $(CFLAGS) -ggdb -c $< -o $@

main.o: main.c
	$(CC) $(CFLAGS) -ggdb -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)
