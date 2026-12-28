#ifndef GLOBALS_H
#define GLOBALS_H
#include "SDL.h"
#include "SDL_ttf.h"
#include <stddef.h>
#include "katce_graphics.h"

// ======================
// Konstanten und Typen
// ======================
#define MAX_TIEFE      20
#define MAX_STRUKTUR   50
/* Tabellen-Grenzen (A4-Ausbau 15.12.): Reihen 10 -> 20, Spalten bleiben 10 */
#define MAX_SER 20
#define MAX_PAR 10
#define STR79_LENGTH   80
#define WINDOW_WIDTH   848    /* A4 hochkant: 210 mm x 297 mm   */
#define WINDOW_HEIGHT  1200   /* Verhaeltnis 1 : 1.414 (Wurzel 2) */
#define CELL_WIDTH     20
#define CELL_HEIGHT    20
#define MARGIN         100
#define ZEILE_H        42    /* Hoehe einer Verarbeitungszeile -
                                spaeter Skalierung/Zoom hier ansetzen */
/* --- gemeinsame Leisten-Geometrie fuer Touch-Buttons --- */
#define TB_ZELLE_H 56

// Farben als SDL_Color
#define WHITE (SDL_Color){255, 255, 255, 255}  // Weiss
#define RED   (SDL_Color){255, 0, 0, 255}      // Rot
#define BLACK (SDL_Color){0, 0, 0, 255}        // Schwarz
#define GREEN (SDL_Color){0, 255, 0, 255}     // Gruen
#define BLUE  (SDL_Color){0, 0, 255, 255}     // Blau


// Typdefinitionen
typedef char str79[STR79_LENGTH];  // Äquivalent zu string[79] in PASCAL

// schachtelungstype: 3D-Array (max_tiefe x [MAX_SER+1] x [MAX_PAR+1])
typedef int schachtelungstype[MAX_TIEFE + 1][MAX_SER + 1][MAX_PAR + 1];
// strukturtype: Record aus PASCAL
typedef struct {
    int art;            // Art der Struktur (z. B. fuer Typunterscheidung)
    int hoehe;          // Hoehe
    int breite;         // Breite
    int xrechts;        // x-Position (rechts)
    int yoben;          // y-Position (oben)
    str79 text;         // Text (string[79])
    str79 nr;           // Nummer (string[79])
} strukturtype;

// strukturfeld: Array von strukturtype
typedef strukturtype strukturfeld[MAX_STRUKTUR + 1];


// Globale Variablen (entspricht VAR in PASCAL)
extern int auswahl, art, station, d, dummy;
extern int ser, par;
extern int zeilen, max_char;
extern int text_breite, text_hoehe, text_laenge, cell_width, cell_height;
extern int attribute[10];  // Array[0..9] of integer

// ======================
// Globale Variablen
// ======================
extern SDL_Window   *window;
extern SDL_Renderer *renderer;
extern TTF_Font     *font;
extern TTF_Font     *font_hi;
extern int 			fenster_hoehe;	/* logische Hoehe, geraeteadaptiv */
extern int           text_groesse;   // Schriftgroesse in Pixel
extern int bildschirm;   /* 1=Projektmenue, 2=Bearbeiten, 3/4/...=Untermenues */
extern int   zoom_aktiv;      /* 0 = normal, 1 = Lesemodus 1,5x  */
extern float zoom_faktor;


// Zustand des Struktogramms (in main.c definiert)
extern int akt_tiefe;    // aktuelle Tiefenebene
extern int lfd_nr;       // laufende Nummer
extern int last_nr;      // hoechste vergebene Nummer
extern int last_tiefe;   // hoechste benutzte Tiefe
extern int ser, par;     // Einfuegeposition (Reihe/Spalte)
extern int choice;       // letzte Funktionstaste
extern int ftaste;       // Taste im Projektmenue
extern int y_offset;     // vertikaler Scroll

// Datentraeger (in main.c definiert, heissen dort s und r)
extern strukturfeld      s;
extern schachtelungstype r;


// Globaler Renderer und Fenster

extern int ftaste;
#endif
