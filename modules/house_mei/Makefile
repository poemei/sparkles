CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
ROOT ?= ../..
BUILD ?= build
PREFIX ?= /opt/sparkles
MODULEDIR ?= $(PREFIX)/modules/house_mei
MODULE_USER ?= stnlabz
MODULE_GROUP ?= stnlabz
CPPFLAGS += -Iinclude -I$(ROOT)/include
.PHONY: all test clean install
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
install: $(BUILD)/house_mei.so
	@id -u "$(MODULE_USER)" >/dev/null && getent group "$(MODULE_GROUP)" >/dev/null
	install -d -o "$(MODULE_USER)" -g "$(MODULE_GROUP)" -m 0755 "$(MODULEDIR)"
	install -o "$(MODULE_USER)" -g "$(MODULE_GROUP)" -m 0644 module.conf "$(MODULEDIR)/module.conf"
	@set -eu; if [ ! -e "$(MODULEDIR)/house_mei.conf" ] && [ ! -L "$(MODULEDIR)/house_mei.conf" ]; then \
	  install -o "$(MODULE_USER)" -g "$(MODULE_GROUP)" -m 0600 data/house_mei.conf "$(MODULEDIR)/house_mei.conf"; \
	fi
	@set -eu; staging=$$(mktemp "$(MODULEDIR)/.house_mei.so.XXXXXX"); \
	  trap 'rm -f "$$staging"' EXIT HUP INT TERM; \
	  install -o "$(MODULE_USER)" -g "$(MODULE_GROUP)" -m 0755 "$(BUILD)/house_mei.so" "$$staging"; \
	  cmp -s "$(BUILD)/house_mei.so" "$$staging"; mv -f "$$staging" "$(MODULEDIR)/house_mei.so"; \
	  trap - EXIT HUP INT TERM; cmp -s "$(BUILD)/house_mei.so" "$(MODULEDIR)/house_mei.so"
