.PHONY: all clean debug

NAME = prg3mamN3149
CC = gcc
CFLAGS = -Wall -Wextra -Werror

all: $(NAME)

$(NAME): main.c
	$(CC) -o $(NAME) $(CFLAGS) main.c

debug: main.c
	$(CC) -o $(NAME) $(CFLAGS) -g main.c

clean:
	rm -f $(NAME)
