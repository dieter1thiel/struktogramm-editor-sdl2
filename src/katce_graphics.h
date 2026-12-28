// katce_graphics.h
#ifndef KATCE_GRAPHICS_H
#define KATCE_GRAPHICS_H

/* In katce_graphics.h (oder einer zentralen Header-Datei): */
#ifdef __ANDROID__
  #include <android/log.h>
  #define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "STRUK", __VA_ARGS__)
#else
  #define LOGI(...) SDL_Log(__VA_ARGS__)   /* PC unveraendert: stderr */
#endif

#include "SDL.h"
#include <stdbool.h>

// Globale Variablen
extern SDL_Window *window;
extern SDL_Renderer *renderer;
extern int screen_width;
extern int screen_height;

// Farben als SDL_Color
#define WHITE (SDL_Color){255, 255, 255, 255}  // Weiß
#define RED   (SDL_Color){255, 0, 0, 255}      // Rot
#define BLACK (SDL_Color){0, 0, 0, 255}        // Schwarz
#define GREEN (SDL_Color){0, 255, 0, 255}      // Grün
#define BLUE  (SDL_Color){0, 0, 255, 255}      // Blau
 
// Funktionsdeklarationen
void InitGraph(int width, int height, const char *title);
void CloseGraph();
void Line(int x1, int y1, int x2, int y2);
void Circle(int x, int y, int r, SDL_Color color);
void Bar(int x1, int y1, int x2, int y2, SDL_Color color);
void rechteck(int x1, int y1, int x2, int y2);
void SetColor(SDL_Color color);
void ClearDevice(SDL_Color color);
void ReadKey();
void tap_dups_loeschen(void);

#endif // KATCE_GRAPHICS_H
