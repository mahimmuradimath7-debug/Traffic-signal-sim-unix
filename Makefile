# Traffic Signal Simulation Using Unix Processes (Topic #20)
CC      = gcc
CFLAGS  = -Wall -Wextra -std=gnu11 -g -O2
TARGET  = traffic_signal
SRC     = $(wildcard src/*.c)
OBJ     = $(SRC:src/%.c=build/%.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

build/%.o: src/%.c $(wildcard src/*.h) | build
	$(CC) $(CFLAGS) -c -o $@ $<

build:
	mkdir -p build

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) -d

test: $(TARGET)
	bash tests/run_tests.sh

clean:
	rm -rf build $(TARGET) *.log

.PHONY: all run demo test clean
