CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -g
SAN     = -fsanitize=address,undefined -fno-omit-frame-pointer

all: treestats tests/test_bst

bst.o: bst.c bst.h
	$(CC) $(CFLAGS) -c bst.c -o bst.o

treestats: treestats.c bst.o bst.h
	$(CC) $(CFLAGS) treestats.c bst.o -o treestats

tests/test_bst: tests/test_bst.c bst.o bst.h
	$(CC) $(CFLAGS) tests/test_bst.c bst.o -o tests/test_bst

test: tests/test_bst
	./tests/test_bst

# Same tests, built with AddressSanitizer and UBSan, so a NULL read,
# use-after-free, or leak stops the run with a report.
tests/test_bst_san: tests/test_bst.c bst.c bst.h
	$(CC) $(CFLAGS) $(SAN) tests/test_bst.c bst.c -o tests/test_bst_san

memcheck: tests/test_bst_san
	./tests/test_bst_san

# Optional bonus: bst_remove tests, with the sanitizers.
tests/test_remove_san: tests/test_remove.c bst.c bst.h
	$(CC) $(CFLAGS) $(SAN) tests/test_remove.c bst.c -o tests/test_remove_san

bonus: tests/test_remove_san
	./tests/test_remove_san

clean:
	rm -f bst.o treestats tests/test_bst tests/test_bst_san tests/test_remove_san

.PHONY: all test memcheck bonus clean
