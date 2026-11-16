.POSIX:

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c23 -fsanitize=thread

.PHONY: all run clean

all: spsc_sync spsc_async mpmc

spsc_sync: spsc_sync.c gettime.c
	$(CC) $(CFLAGS) $^ -o $@

spsc_async: spsc_async.c gettime.c
	$(CC) $(CFLAGS) $^ -o $@

mpmc: mpmc.c gettime.c
	$(CC) $(CFLAGS) $^ -o $@

run: all
	./spsc_sync
	./spsc_async
	./mpmc
	# strace -o sync.strace -e inject=clone3:error=EPERM ./sync

clean:
	-rm -f ./spsc_sync
	-rm -f ./spsc_async
	-rm -f ./mpmc
