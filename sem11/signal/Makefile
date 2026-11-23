CC = gcc
CFLAGS = -std=c23 -Wall -Wextra -Wpedantic -O2
TARGETS = pause suspend

.PHONY: all run clean

all: $(TARGETS)

%: %.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(TARGETS)
