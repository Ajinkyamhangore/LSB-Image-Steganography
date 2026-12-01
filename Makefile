CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
PROGRAM = lsb_steg
SOURCES = test_encode.c encode.c decode.c common.c
HEADERS = types.h encode.h decode.h common.h

.PHONY: all test clean

all: $(PROGRAM)

$(PROGRAM): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

test: $(PROGRAM)
	sh tests/roundtrip.sh

clean:
	$(RM) $(PROGRAM) $(PROGRAM).exe
