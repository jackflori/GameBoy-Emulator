CC = gcc
CFLAGS = -Wall -Wextra -g
SRC = $(wildcard source/*.c)
OBJ = $(SRC:.c=.o)

emulator: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test:
	$(CC) $(CFLAGS) -o test_runner tests/test.c source/cpu.c source/mmu.c
	./test_runner

clean:
	rm -f $(OBJ) emulator test_runner 