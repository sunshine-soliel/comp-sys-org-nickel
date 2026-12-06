CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -g
SAN     = -fsanitize=address,undefined -fno-omit-frame-pointer

all: tests/test_ht

ht.o: ht.c ht.h
	$(CC) $(CFLAGS) -c ht.c -o ht.o

tests/test_ht: tests/test_ht.c ht.o ht.h
	$(CC) $(CFLAGS) tests/test_ht.c ht.o -o tests/test_ht

test: tests/test_ht
	./tests/test_ht

# Same tests, built with AddressSanitizer and UBSan, so a NULL read,
# use-after-free, or leak stops the run with a report.
tests/test_ht_san: tests/test_ht.c ht.c ht.h
	$(CC) $(CFLAGS) $(SAN) tests/test_ht.c ht.c -o tests/test_ht_san

memcheck: tests/test_ht_san
	./tests/test_ht_san

clean:
	rm -f ht.o tests/test_ht tests/test_ht_san

.PHONY: all test memcheck clean
