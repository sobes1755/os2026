.POSIX:

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c23 -g

.PHONY: all

all: sigaction

sigaction: sigaction.c
	$(CC) $(CFLAGS) $< -o $@

.PHONY: run

run:
	./sigaction

.PHONY: clean

clean:
	-rm -f ./sigaction
