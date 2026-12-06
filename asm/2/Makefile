.PHONY: all nasm c clean FORCE

NAME = prg1mamN3149
TYPE_SIZE ?= 2
CFLAGS = -Wall -Wextra -Werror

all: $(NAME)

nasm: $(NAME)

$(NAME): $(NAME)_n.S FORCE
	nasm -D TYPE_SIZE=$(TYPE_SIZE) -f elf64 $< -o $(NAME)_n.o
	$(CC) -no-pie $(NAME)_n.o -o $@

c: $(NAME)_c.c
	$(CC) $(CFLAGS) $< -o $(NAME)_c

clean:
	rm -f $(NAME) $(NAME)_n $(NAME)_n.o $(NAME)_c

FORCE:
