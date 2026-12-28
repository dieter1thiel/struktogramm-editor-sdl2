// katce_text.c
#include "katce_graphics.h"  /* renderer */
#include "katce_text.h"
#include <stdio.h>
#include <stdlib.h>

extern TTF_Font *font_hi;   /* definiert in main.c (nur Android belegt) */

TTF_Font* LoadFont(const char *path, int size) {
    TTF_Font *f = TTF_OpenFont(path, size);
    if (!f) {
        fprintf(stderr, "Fehler beim Laden der Schriftart '%s': %s\n",
                path, TTF_GetError());
    }
    return f;
}

void RenderText(const char *text, int x, int y, SDL_Color color, TTF_Font *f) {
    SDL_Surface *surface;
    SDL_Texture *texture;
    SDL_Rect dest;
    int faktor = 1;
    TTF_Font *benutzt = f;

    if (text == NULL || text[0] == '\0')
        return;                     /* leerer Text: nichts zu zeichnen */

    if (font_hi) {              /* nur Tablet: doppelte Aufloesung */
        benutzt = font_hi;     /* MIT dem 32er-Font rendern ...   */
        faktor  = 2;           /* ... aber halb so gross zeichnen */
    }

    surface = TTF_RenderUTF8_Blended(benutzt, text, color);
    if (!surface) {
        fprintf(stderr, "Fehler: Text '%s' konnte nicht gerendert werden: %s\n",
                text, TTF_GetError());
        return;
    }

    texture = SDL_CreateTextureFromSurface(renderer, surface);
    if (!texture) {
        fprintf(stderr, "Fehler: Textur konnte nicht erstellt werden: %s\n",
                SDL_GetError());
        SDL_FreeSurface(surface);
        return;
    }

    dest.x = x; dest.y = y;
    dest.w = surface->w / faktor;
    dest.h = surface->h / faktor;
    SDL_RenderCopy(renderer, texture, NULL, &dest);

    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}
