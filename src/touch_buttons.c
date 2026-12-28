/* ---------- touch_buttons.c ---------- */
#include "SDL.h"
#include "SDL_ttf.h"
#include "katce_graphics.h"   /* renderer */
#include "katce_text.h"       /* RenderText (dorthin vermutlich) */
#include "globals.h"          /* font, BLACK */
#include "touch_buttons.h"
#define TB_MAX 16
#define TB_PAD  12              /* Luft um den Text = gut treffbar */

static SDL_Rect box[TB_MAX];
static int      code[TB_MAX];
static int      anzahl = 0;

void tb_reset(void) { anzahl = 0; }

/* unsichtbare Trefferbox nur eintragen */
void tb_box(int c, int x, int y, int w, int h)
{
    if (anzahl >= TB_MAX) return;
    if (h < 40) {              /* Touch braucht Mindesthoehe:   */
        y -= (40 - h) / 2;     /* duenner Textstreifen wird     */
        h  = 40;               /* nach oben/unten vergroessert  */
    }
    box[anzahl].x = x; box[anzahl].y = y;
    box[anzahl].w = w; box[anzahl].h = h;
    code[anzahl]  = c;
    anzahl++;
}
/* Pastell-Fuellfarbe der Buttons, pro Leiste einstellbar */
static SDL_Color tb_farbe = { 225, 225, 225, 255 };   /* Default: Grau */

void tb_farbe_setzen(Uint8 r, Uint8 g, Uint8 b) {
    tb_farbe.r = r;  tb_farbe.g = g;  tb_farbe.b = b;
}

/* Button mit FESTER Trefferbox: Rahmen + zentriertes Label */
void tb_button_box(const char *text, int c, int x, int y, int w, int h) {
    int tw = 0, th = 0;
    TTF_SizeText(font, text, &tw, &th);

    box[anzahl].x = x;  box[anzahl].y = y;
    box[anzahl].w = w;  box[anzahl].h = h;
    code[anzahl] = c;                    /* param heisst c, nicht code! */
    anzahl++;
    SDL_Rect r = { x + 2, y + 2, w - 4, h - 4 };
    /* Pastell-Fuellung, Rahmen in der halben Staerke */
    SDL_SetRenderDrawColor(renderer, tb_farbe.r, tb_farbe.g, tb_farbe.b, 255);
    SDL_RenderFillRect(renderer, &r);
    SDL_SetRenderDrawColor(renderer, tb_farbe.r / 2, tb_farbe.g / 2, tb_farbe.b / 2, 255);
    SDL_RenderDrawRect(renderer, &r);
    RenderText(text, x + (w - tw) / 2, y + (h - th) / 2, BLACK, font);
}

/* Menuepunkt zeichnen UND als Trefferbox merken.
   Identisch zu RenderText(...) - nur mit Anmeldung!           */
void tb_button(const char *text, int c, int x, int y)
{
    int w = 0, h = 0;
    RenderText(text, x, y, BLACK, font);
    TTF_SizeText(font, text, &w, &h);
    tb_box(c, x - TB_PAD, y - TB_PAD/2, w + 2*TB_PAD, h + TB_PAD);
}

int tb_hit(int x, int y)
{
    int i, best = 0;
    long best_abst = -1;

    for (i = 0; i < anzahl; i++) {
        if (x >= box[i].x && x <= box[i].x + box[i].w &&
            y >= box[i].y && y <= box[i].y + box[i].h) {

            /* Abstand zum MITTELPUNKT des Buttons messen */
            long dx = x - (box[i].x + box[i].w / 2);
            long dy = y - (box[i].y + box[i].h / 2);
            long abst = dx*dx + dy*dy;

            if (best_abst < 0 || abst < best_abst) {
                best_abst = abst;
                best = code[i];
            }
        }
    }

    return best;   /* 0, wenn kein Treffer */
}

