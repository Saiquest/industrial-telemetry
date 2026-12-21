CFLAGS = -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -pedantic -g -Icore -Iuart
COMMON = uart/frame.c core/plant.c
HEADERS = core/plant.h uart/frame.h
.PHONY: all test demo clean sanitize
all: build/source build/decode build/server build/unit build/libplant.a
build:
	mkdir -p build
build/libplant.a: core/plant.c core/plant.h | build
	$(CC) $(CFLAGS) -c $< -o build/plant.o
	$(AR) rcs $@ build/plant.o
build/source: monitor/host.c
build/decode: uart/decode.c
build/server: tcp/server.c
build/unit: tests/unit.c
build/source build/decode build/server build/unit: $(COMMON) $(HEADERS) | build
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@
test: all
	./build/unit
	python3 tests/integration.py
demo: all
	./build/source --once | ./build/decode
sanitize: | build
	$(CC) $(CFLAGS) -no-pie -fno-sanitize-recover=all -fsanitize=address,undefined tests/unit.c $(COMMON) -o build/checked
	./build/checked
clean:
	rm -rf build
