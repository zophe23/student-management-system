CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic -O2
TARGET  = students
SRC     = src/main.c src/students.c

all: $(TARGET)

$(TARGET): $(SRC) src/students.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

test: $(TARGET)
	sh tests/run_tests.sh

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all test clean
