# Makefile for PA1

# variables
TARGET=pa1
CC=gcc
CFLAGS=-O1
OBJECTS=main.o str.o io.o

# commands
.PHONY: clean

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c
	$(CC) $(CFLAGS) -c $< -o $@

str.o: str.c
	$(CC) $(CFLAGS) -c $< -o $@

io.o: io.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)