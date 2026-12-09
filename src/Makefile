# pvz-native-linux — launcher C. Copyright (C) 2026 Katon Bagaskoro — GPL-3.0-or-later.
CC      ?= cc
CFLAGS  ?= -O2 -pipe
CFLAGS  += -std=gnu11 -Wall -Wextra -Wno-unused-parameter
GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0 2>/dev/null)
GTK_LIBS   := $(shell pkg-config --libs gtk+-3.0 2>/dev/null)
PREFIX  ?= /usr

SRC := util.c sha256.c proses.c pak.c iso.c zip.c regemu.c \
       assets.c gui.c setup.c settings.c main.c
OBJ := $(SRC:.c=.o)

all: pvz-native

pvz-native: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(GTK_LIBS) -lz -lm

%.o: %.c pvznative.h
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJ) pvz-native

install: pvz-native
	install -Dm755 pvz-native $(DESTDIR)$(PREFIX)/bin/pvz-native

.PHONY: all clean install
