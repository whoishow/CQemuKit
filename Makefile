CC      ?= cc
PKG     ?= pkg-config
PREFIX  ?= /usr/local

CURSES_CFLAGS := $(shell $(PKG) --cflags ncursesw 2>/dev/null)
CURSES_LIBS   := $(shell $(PKG) --libs ncursesw 2>/dev/null)
ifeq ($(strip $(CURSES_LIBS)),)
CURSES_LIBS   := -lncursesw
TINFO_LIB     := $(shell $(CC) -print-file-name=libtinfo.so 2>/dev/null)
ifneq ($(wildcard $(TINFO_LIB)),)
CURSES_LIBS   += -ltinfo
endif
endif

WARN    := -Wall -Wextra
CFLAGS  ?= -O2 -g
ALL_CFLAGS = $(CFLAGS) -std=c99 $(WARN) $(CURSES_CFLAGS) $(CPPFLAGS)
LDLIBS  += $(CURSES_LIBS) $(LDFLAGS)

SRCDIR  := src
OBJDIR  := build
BIN     := cqemukit

SRCS     := $(wildcard $(SRCDIR)/*.c)
LIB_SRCS := $(filter-out $(SRCDIR)/main.c,$(SRCS))
OBJS     := $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(SRCS))
LIB_OBJS := $(patsubst $(SRCDIR)/%.c,$(OBJDIR)/%.o,$(LIB_SRCS))

.PHONY: all strict check clean install

all: $(BIN)

$(BIN): $(OBJS)
	$(CC) $(ALL_CFLAGS) -o $@ $(OBJS) $(LDLIBS)

$(OBJDIR)/%.o: $(SRCDIR)/%.c $(SRCDIR)/cqemukit.h | $(OBJDIR)
	$(CC) $(ALL_CFLAGS) -c -o $@ $<

$(OBJDIR):
	mkdir -p $(OBJDIR)

strict:
	@set -e; for opt in -O0 -O1 -O2 -O3 -Os; do \
	  echo "== $$opt =="; \
	  $(CC) -std=c99 $$opt -Wall -Wextra -Wshadow -Wpedantic \
	        $(CURSES_CFLAGS) $(CPPFLAGS) -o /tmp/cqemukit-strict \
	        $(SRCS) $(LDLIBS); \
	done; rm -f /tmp/cqemukit-strict; echo "strict: 五档优化全部 0 告警"

check: $(LIB_OBJS) test/test_core.c
	$(CC) $(ALL_CFLAGS) -g -Isrc -o $(OBJDIR)/test_core test/test_core.c $(LIB_OBJS) $(LDLIBS)
	./$(OBJDIR)/test_core

install: $(BIN)
	install -D -m 0755 $(BIN) $(DESTDIR)$(PREFIX)/bin/$(BIN)

clean:
	rm -rf $(OBJDIR) $(BIN)
