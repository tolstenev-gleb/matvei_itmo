.PHONY: all nasm c dis test clean 16 32 64

NAME = prg1mamN3149
CFLAGS = -Wall -Wextra -Werror

all: $(NAME)

nasm: $(NAME)

$(NAME): $(NAME)_n.S 
	nasm -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	gcc -no-pie $(NAME)_n.o -o $(NAME)

c: $(NAME)_c.c
	gcc $(CFLAGS) $(NAME)_c.c -o $(NAME)_c

# disassembly C
dis: $(NAME)_c.c
	gcc $(CFLAGS) $(NAME)_c.c -o $(NAME)_c
	objdump -d --disassembler-options=intel $(NAME)_c > disassembler.txt

test:	$(NAME)_n.S 
# Test uint16: 2 bytes variable
	@nasm -D COUNT_BYTES=2 -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	@gcc -no-pie $(NAME)_n.o -o $(NAME)
	@bash test_uint16.sh
# Test uint32: 4 bytes variable
	@nasm -D COUNT_BYTES=4 -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	@gcc -no-pie $(NAME)_n.o -o $(NAME)
	@bash test_uint32.sh
# Test uint64: 8 bytes variable
	@nasm -D COUNT_BYTES=8 -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	@gcc -no-pie $(NAME)_n.o -o $(NAME)
	@bash test_uint64.sh

clean:
	rm -f $(NAME) $(NAME)_n $(NAME)_n.o $(NAME)_c disassembler.txt

16:
	nasm -D COUNT_BYTES=2 -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	gcc -no-pie $(NAME)_n.o -o $(NAME)

32:
	nasm -D COUNT_BYTES=4 -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	gcc -no-pie $(NAME)_n.o -o $(NAME)

64:
	nasm -D COUNT_BYTES=8 -f elf64 $(NAME)_n.S -o $(NAME)_n.o
	gcc -no-pie $(NAME)_n.o -o $(NAME)