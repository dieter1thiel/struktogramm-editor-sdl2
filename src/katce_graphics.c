// katce_graphics.c
#include <SDL.h>
#include <SDL_ttf.h>
#include "katce_graphics.h"
#include <stdio.h>
#include <stdlib.h>

//SDL_Window *window = NULL;
//SDL_Renderer *renderer = NULL;
int screen_width = 1280;
int screen_height = 800;


void InitGraph(int logical_width, int logical_height, const char *title) {
    screen_width = logical_width;  // 640
    screen_height = logical_height; // 400
 
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        exit(1);
    }
    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init Error: %s\n", TTF_GetError());
        SDL_Quit();
        exit(1);
    }

    // Physikalische Fenstergröße (z. B. 1280x800 für 2x Skalierung)
    int window_width = 1280;
    int window_height = 800;

    window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        window_width,
        window_height,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        exit(1);
    }

    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        exit(1);
    }

    // Logische Rendergröße auf 640x400 setzen
    SDL_RenderSetLogicalSize(renderer, logical_width, logical_height);

    ClearDevice(WHITE);
}



void CloseGraph() {
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

void Line(int x1, int y1, int x2, int y2) {
	SDL_Color color = BLACK;
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
    //SDL_RenderPresent(renderer);
}

//Rechteck Zeichnen
void rechteck(int x1, int y1, int x2, int y2){
	SDL_Rect rect = {x1, y1, x2 - x1, y2 - y1};
	SDL_Color color = BLACK;
	SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
	SDL_RenderDrawRect(renderer,&rect);
    //SDL_RenderPresent(renderer);
}

void ClearDevice(SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(renderer);
    /* KEIN SDL_RenderPresent mehr! (Dieter 18.10.)
       Das versteckte Present verschiebt bei jedem Aufruf die
       Double-Buffer-Paritaet -> je nach Ablauf zeigte ein
       spaeteres Present den geleerten/weissen Puffer.
       Neu: ClearDevice loescht NUR. Presenten darf genau EIN
       Ort pro Bild - die Aufrufer tun das bereits alle selbst */
}
void ReadKey() {
    SDL_Event event;
    bool running = true;
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (
#ifdef __ANDROID__
                event.type == SDL_FINGERDOWN ||
#endif
                event.type == SDL_KEYDOWN      ||
                event.type == SDL_MOUSEBUTTONDOWN ||
                event.type == SDL_QUIT)
            {
                tap_dups_loeschen();
                running = false;
            }
        }
        SDL_Delay(10);
    }
}

/* Duplikat-Tap entsorgen: Android liefert pro Tipp ZWEI
   MOUSEBUTTONDOWN. Verbraucht einer, bleibt das zweite in der
   Queue und triggert die naechste wartende Eingabe (Geister-
   aktion, weggedrueckte Meldungen). Nach jedem verarbeiteten
   Tap aufrufen! */
void tap_dups_loeschen(void) {
    SDL_PumpEvents();
    SDL_FlushEvent(SDL_MOUSEBUTTONDOWN);
    SDL_FlushEvent(SDL_FINGERDOWN);
}
