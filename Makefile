CC ?= gcc
CFLAGS ?= -O2 -g
override CFLAGS += -std=c99 -Wall -Wextra -Wpedantic
override CPPFLAGS += -Iinclude
override LDLIBS += -lm

BIN := lsystem-studio
SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=build/%.o)
LIB_OBJS := $(filter-out build/main.o,$(OBJS))

.PHONY: all test memcheck examples clean

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) $(CPPFLAGS) -MMD -MP -c $< -o $@

build/unit_tests: tests/unit_tests.c $(LIB_OBJS)
	$(CC) $(CFLAGS) $(CPPFLAGS) $^ -o $@ $(LDLIBS)

build:
	mkdir -p $@

test: $(BIN) build/unit_tests
	./build/unit_tests
	./tests/run_cases.sh

memcheck: $(BIN) build/unit_tests
	valgrind -q --leak-check=full --error-exitcode=1 ./build/unit_tests
	RUNNER="valgrind -q --leak-check=full --error-exitcode=1" ./tests/run_cases.sh

examples: $(BIN)
	./$(BIN) examples/gallery.txt

clean:
	rm -rf build $(BIN) *.ppm

-include $(OBJS:.o=.d)
