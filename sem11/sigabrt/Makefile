CC      := gcc
STD     := -std=c23
CFLAGS  := $(STD) -g -O0 -Wall -Wextra -pedantic
LDFLAGS := -lm

TARGET  := frames
SRC     := frames.c

.PHONY: all run debug clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

run: $(TARGET)
	-ulimit -c unlimited && ./$(TARGET)

debug: $(TARGET)
	gdb -ex "bt full" $(TARGET) $$(ls -t core.* | head -n 1)

clean:
	rm -f $(TARGET) core.*

# cat /proc/sys/kernel/core_pattern
# cat /proc/sys/kernel/core_uses_pid
