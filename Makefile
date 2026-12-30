CC=gcc -std=c2x
CFLAGS=-Wall -Wextra -Werror
CLIBS=-Llibk -lk

PROG=http_server

INCD=incl
INCF=$(addprefix $(INCD)/, \
)
INCL=-Ilibk/incl -Iincl -Isrcs/utils

SRCD=srcs
SRCF= \
	main.c \
	$(addprefix server/, \
		socket.c \
		router.c \
		http_parser.c \
		http_response.c \
		thread_pool.c \
	) \
	$(addprefix handlers/, \
		post.c \
	)
SRCS=$(patsubst %, $(SRCD)/%, $(SRCF))

OBJD=bin/objs
OBJF=$(SRCF:.c=.o)
OBJS=$(patsubst %, $(OBJD)/%, $(OBJF))

$(OBJD)/%.o: $(SRCD)/%.c $(INCF)
	$(CC) $(CFLAGS) $(INCL) -c $< -o $@ -ggdb

$(PROG): $(OBJS)
	$(CC) $(OBJS) $(CLIBS) -o bin/$@ -ggdb

test:
	@echo $(OBJS)
	@echo $(SRCS)
	@echo $(INCF)

libk:
	make -sC libk

init:
	@echo -en "\e[1mIntialising project...\e[0m"
	@mkdir -p $(dir $(OBJS))
	@echo -e " \e[1;32m[ DONE ]\e[0m"

all: libk $(PROG)

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f bin/$(PROG)

re: fclean all

.PHONY: all clean fclean re libk init
