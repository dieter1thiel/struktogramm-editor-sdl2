
// katce_text.h
#ifndef KATCE_TEXT_H
#define KATCE_TEXT_H

#include "SDL.h"
#include "SDL_ttf.h"
#include <stdbool.h>

// Lädt eine Schriftart
TTF_Font* LoadFont(const char *path, int size);

// Rendert Text auf dem Bildschirm
void RenderText(const char *text, int x, int y, SDL_Color color, TTF_Font *font);

// Gibt die Breite des Textes zurück
int GetTextWidth(const char *text, TTF_Font *font);

// Gibt die Höhe des Textes zurück
int GetTextHeight(const char *text, TTF_Font *font);

#endif // KATCE_TEXT_H
