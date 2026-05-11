CC = gcc
CFLAGS = -Wall -Wextra -g
SRC = $(wildcard src/*.c)
OBJ = $(SRC:.c=.o)

emulator: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^. 

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test:
	$(CC) $(CFLAGS) -o test_runner tests/test.c src/cpu.c src/mmu.c
	./test_runner

clean:
	rm -f $(OBJ) emulator test_runner 