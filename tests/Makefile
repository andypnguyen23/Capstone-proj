CC ?= gcc
CFLAGS = -std=c11 -Wall -Wextra -Werror -pedantic -I../Core/Inc

.PHONY: test clean

test: test_lsm6ds3
	./test_lsm6ds3

test_lsm6ds3: test_lsm6ds3.c ../Core/Src/lsm6ds3.c ../Core/Inc/lsm6ds3.h
	$(CC) $(CFLAGS) -o $@ test_lsm6ds3.c ../Core/Src/lsm6ds3.c

clean:
	rm -f test_lsm6ds3 test_lsm6ds3.exe
