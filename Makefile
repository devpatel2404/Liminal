CC = gcc
CFLAGS = -Wall -Wextra -Wfloat-equal -Wundef -Wshadow -Wpointer-arith -Wcast-align -Wstrict-prototypes -Wstrict-overflow=5 -Wwrite-strings -Waggregate-return -Wcast-qual -Wconversion -Wunreachable-code
targets = main.c lexer/lexer.c parser/parser.c analysis/semantic.c general/checkallocation.c general/hashmap.c general/stack.c

lim:
	${CC} ${CFLAGS} ${targets} -o lim


clean:
	rm -f *.o
	rm lim
