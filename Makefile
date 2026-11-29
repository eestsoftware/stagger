CC = gcc
BASECFLAGS = -Wall -Wextra $(shell pkg-config --cflags taglib_c libcurl libcjson)
DEBUG_CFLAGS += -g3 -O0 -DDEBUG -fno-omit-frame-pointer #debug
BUILD_CFLAGS += -O3 -flto -ffunction-sections -fdata-sections
LDLIBS = $(shell pkg-config --libs taglib_c libcurl libcjson)

PROGRAM = ./bin/stagger
OBJECTS = main.o json.o musicbrainz.o cli.o

PREFIX ?= /usr/local
DESTDIR:=$(PREFIX)/bin

all: build

build: CFLAGS = $(BASECFLAGS) $(BUILD_CFLAGS)
build: $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	mkdir -p ./bin
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

%.o: ./src/%.c
	$(CC) $(CFLAGS) -c $<

debug: CFLAGS = $(BASECFLAGS) $(DEBUG_CFLAGS)
debug: clean $(PROGRAM)

install: ./bin/stagger
	install -d $(DESTDIR)
	install -s -Dm755 ./bin/stagger -t $(DESTDIR)

uninstall:
	rm ${DESTDIR}/stagger

clean:
	rm -f $(OBJECTS) $(PROGRAM)
