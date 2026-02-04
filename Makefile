CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra

.PHONY: all
all: main

main: main.c

clean:
	rm -frv main