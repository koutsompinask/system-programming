OBJS1 = poller.o buffer.o hash.o votes.o
OBJS2 = pollSwayer.o
OBJS = ${OBJS1} ${OBJS2}
FLAGS = -g -c
OUT1 = poller
OUT2 = pollSwayer
OUT = ${OUT1} ${OUT2}
C = gcc

all: ${OBJS} ${OUT}

poller:
	${C} -g -pthread ${OBJS1} -o ${OUT1} 

pollSwayer:
	${C} -g -pthread ${OBJS2} -o ${OUT2}

pollSwayer.o : pollSwayer.c
	${C} ${FLAGS} pollSwayer.c

poller.o: poller.c
	${C} ${FLAGS} poller.c

buffer.o: buffer.c
	${C} ${FLAGS} buffer.c

hash.o: hash.c
	${C} ${FLAGS} hash.c

votes.o:votes.c
	${C} ${FLAGS} votes.c
	
clean: 
	rm ${OBJS} ${OUT}