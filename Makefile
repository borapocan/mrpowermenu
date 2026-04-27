# mrpowermenu Makefile

PREFIX   = /usr
BINDIR   = $(PREFIX)/bin

CC       = gcc
CFLAGS   = -std=c11 -Wall -Wextra -Wno-unused-parameter \
           -Wno-deprecated-declarations \
           -O2 -march=native \
           $(shell pkg-config --cflags gtk4)
LDFLAGS  = $(shell pkg-config --libs gtk4) -lX11 -lm

SRC      = mrpowermenu.c
BIN      = mrpowermenu

# ── Targets ──────────────────────────────────────────────────────────

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

install: $(BIN)
	install -Dm755 $(BIN) $(DESTDIR)$(BINDIR)/$(BIN)

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(BIN)

clean:
	rm -f $(BIN)

.PHONY: all install uninstall clean
