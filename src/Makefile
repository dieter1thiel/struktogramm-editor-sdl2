# Compiler und Flags
CC = gcc
CFLAGS = -Wall -Wextra -g -I/usr/include/SDL2
LDFLAGS = -L/usr/lib/x86_64-linux-gnu -lSDL2 -lSDL2_ttf 

# Quelldateien und Objektdateien
SRCS = main.c struktogramm.c katce_graphics.c katce_text.c katce_input.c touch_buttons.c
OBJS = $(SRCS:.c=.o)
TARGET = struktogramm

# Standardziel: Kompilieren
all: $(TARGET)

# Ziel: Ausführbare Datei erstellen
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

# Ziel: Objektdateien aus Quelldateien erstellen
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Ziel: Aufräumen
clean:
	rm -f $(OBJS) $(TARGET)

# Ziel: Alles bereinigen
clobber: clean
	rm -f $(TARGET)

# Phony-Ziele
.PHONY: all clean clobber
