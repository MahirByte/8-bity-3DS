CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Iinclude

SRC := $(wildcard src/*.c)
OBJ := $(SRC:.c=.o)

TARGET := 8bity

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
