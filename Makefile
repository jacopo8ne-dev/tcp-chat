# Makefile per il progetto TCP chat
# 'make'        compila sia server che client
# 'make clean'  rimuove gli eseguibili

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11

all: server client

server: server.c common.h
	$(CC) $(CFLAGS) -o server server.c

client: client.c common.h
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f server client

.PHONY: all clean
