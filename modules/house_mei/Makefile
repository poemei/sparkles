CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
ROOT ?= ../..
BUILD ?= build
CPPFLAGS += -Iinclude -I$(ROOT)/include
.PHONY: all test clean
all: $(BUILD)/house_mei.so
$(BUILD)/house_mei.so: src/house_mei.c include/house_mei.h
	@mkdir -p $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared -o $@ src/house_mei.c -pthread
$(BUILD)/test_house_mei: tests/test_house_mei.c src/house_mei.c include/house_mei.h
	@mkdir -p $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ tests/test_house_mei.c -pthread
test: $(BUILD)/test_house_mei
	./$(BUILD)/test_house_mei
clean:
	rm -rf $(BUILD)
