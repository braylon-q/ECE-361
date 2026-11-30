.PHONY: all test clean

CC := gcc
CFLAGS := -std=c11 -Wextra -Wall

all: ht.o

ht.o: ht.c ht.h
	$(CC) $(CFLAGS) -I. -c ht.c -o ht.o

test: test_ht
	./test_ht

test_ht: ht.o test_ht.o
	$(CC) $(CFLAGS) ht.o test_ht.o -o test_ht

test_ht.o: tests/test_ht.c ht.h
	$(CC) $(CFLAGS) -I. -c tests/test_ht.c -o test_ht.o

clean:
	rm -f ht.o test_ht.o test_ht tests/test_ht.o