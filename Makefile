CC = gcc
CFLAGS = -Wall -Wextra -g -O2 $(shell sdl2-config --cflags)
LDFLAGS = $(shell sdl2-config --libs)
SRC = $(wildcard source/*.c)
OBJ = $(SRC:.c=.o)

emulator: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) emulator test_runner 