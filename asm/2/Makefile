.PHONY: all nasm c dis test clean 

NAME = prg1mamN3149
COUNT_BYTES ?= 2
CC = gcc
CFLAGS = -Wall -Wextra -Werror

all: $(NAME)

nasm: $(NAME)

$(NAME): $(NAME)_n.S 
	nasm -D COUNT_BYTES=$(COUNT_BYTES) -f elf64 $< -o $(NAME)_n.o
	$(CC) -no-pie $(NAME)_n.o -o $@

c: $(NAME)_c.c
	$(CC) $(CFLAGS) $< -o $(NAME)_c

# disassembly C
dis: $(NAME)_c.c
	$(CC) $(CFLAGS) $< -o $(NAME)_c
	objdump -d --disassembler-options=intel $(NAME)_c > disassembler.txt

test:	$(NAME)_n.S 
# Test uint16: 2 bytes variable
	@nasm -D COUNT_BYTES=2 -f elf64 $< -o $(NAME)_n.o
	@$(CC) -no-pie $(NAME)_n.o -o $(NAME)
	@bash test_uint16.sh
# Test uint32: 4 bytes variable
	@nasm -D COUNT_BYTES=4 -f elf64 $< -o $(NAME)_n.o
	@$(CC) -no-pie $(NAME)_n.o -o $(NAME)
	@bash test_uint32.sh
# Test uint64: 8 bytes variable
	@nasm -D COUNT_BYTES=8 -f elf64 $< -o $(NAME)_n.o
	@$(CC) -no-pie $(NAME)_n.o -o $(NAME)
	@bash test_uint64.sh

clean:
	rm -f $(NAME) $(NAME)_n $(NAME)_n.o $(NAME)_c disassembler.txt

