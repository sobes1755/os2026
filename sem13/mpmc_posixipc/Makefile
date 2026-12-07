CC      = gcc
CFLAGS  = -std=c23 -Wall -Wextra -pedantic -Werror -O2
TARGET  = mpmc
SRC     = mpmc.c

.PHONY: all clean create remove status

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)

create: $(TARGET)
	./$(TARGET) create

remover: $(TARGET)
	./$(TARGET) remove

status: $(TARGET)
	./$(TARGET) status
