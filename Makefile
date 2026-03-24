CC      = gcc
TARGET  = tetris
SRCDIR  = src
SRCS    = $(SRCDIR)/main.c    \
          $(SRCDIR)/game.c    \
          $(SRCDIR)/pieces.c  \
          $(SRCDIR)/render.c  \
          $(SRCDIR)/input.c
OBJS    = $(SRCS:.c=.o)

# ---------------------------------------------------------------------------
# ncurses: prefer Homebrew's ncurses on macOS (has wide-char support and
# up-to-date headers); fall back to the system ncurses on Linux or when
# Homebrew is not installed.
# ---------------------------------------------------------------------------
HOMEBREW_NCURSES = /opt/homebrew/opt/ncurses
ifeq ($(wildcard $(HOMEBREW_NCURSES)),$(HOMEBREW_NCURSES))
    NCURSES_CFLAGS = -I$(HOMEBREW_NCURSES)/include
    NCURSES_LIBS   = -L$(HOMEBREW_NCURSES)/lib -lncurses
else
    NCURSES_CFLAGS = $(shell pkg-config --cflags ncurses 2>/dev/null)
    NCURSES_LIBS   = $(shell pkg-config --libs   ncurses 2>/dev/null || echo -lncurses)
endif

CFLAGS  = -std=c11 -Wall -Wextra -O2 $(NCURSES_CFLAGS)
LDFLAGS = $(NCURSES_LIBS)

# ---------------------------------------------------------------------------

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(SRCDIR)/%.o: $(SRCDIR)/%.c \
               $(SRCDIR)/pieces.h \
               $(SRCDIR)/game.h   \
               $(SRCDIR)/render.h \
               $(SRCDIR)/input.h
	$(CC) $(CFLAGS) -c -o $@ $<

run: all
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
