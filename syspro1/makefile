OBJS = main.o parcer.o executeSimple.o executePipe.o history.o alias.o
CC = gcc
FLAGS = -g -c
OUT = mysh
HEADER = defs.h parser.h executeSimple.h history.h alias.c

all: ${OBJS}
	${CC} -g ${OBJS} -o ${OUT}

main.o: main.c
	${CC} ${FLAGS} main.c

parcer.o: parcer.c
	${CC} ${FLAGS} parcer.c

executeSimple.o: executeSimple.c
	${CC} ${FLAGS} executeSimple.c

executePipe.o: executePipe.c
	${CC} ${FLAGS} executePipe.c

history.o: history.c
	${CC} ${FLAGS} history.c

alias.o: alias.c
	${CC} ${FLAGS} alias.c

clean:
	rm -r ${OBJS} ${OUT}