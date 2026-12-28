/* ---------- touch_buttons.h ---------- */
#ifndef TOUCH_BUTTONS_H
#define TOUCH_BUTTONS_H

void tb_reset(void);   /* Boxliste leeren (bei jedem Menue-Aufbau) */
void tb_button(const char *text, int code, int x, int y); /* zeichnen + merken */
void tb_box(int code, int x, int y, int w, int h);        /* nur merken */
int  tb_hit(int x, int y);           /* Treffer? -> Code, sonst 0 */
void tb_farbe_setzen(Uint8 r, Uint8 g, Uint8 b);
void tb_button_box(const char *text, int code, int x, int y, int w, int h);

#endif
