.POSIX:

CC = gcc
CFLAGS = -Wall -Wextra -std=c23 -pthread -O2 # -fsanitize=thread
CFLAGSASM = -Wall -Wextra -std=c23 -pthread -O2 -S -fverbose-asm -masm=intel

BINS = arg_ptr_race arg_value_no_race arg_heap_no_race static_race static_atomic_no_race static_mutex_no_race
ASMS = static_race.asm static_atomic_no_race.asm

.PHONY: all run clean

all: $(BINS) $(ASMS)

$(BINS): %: %.c
	$(CC) $(CFLAGS) $< -o $@

$(ASMS): %.asm: %.c
	$(CC) $(CFLAGSASM) $< -o $@

run:
	./arg_ptr_race 16
	./arg_value_no_race 16
	./arg_heap_no_race 16
	./static_race 256
	./static_mutex_no_race 256
	./static_atomic_no_race 256

clean:
	-rm -f $(BINS) $(ASMS)
