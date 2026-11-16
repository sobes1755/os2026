.POSIX:

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c23 -fsanitize=thread

.PHONY: all run clean

all: rdwr rdwr_without_lock

rdwr: rdwr.c
	$(CC) $(CFLAGS) $< -o $@

rdwr_without_lock: rdwr.c
	$(CC) $(CFLAGS) -DWITHOUT_RW_LOCK $< -o $@

run: all
	./rdwr
	./rdwr_without_lock

clean:
	-rm -f ./rdwr
	-rm -f ./rdwr_without_lock
