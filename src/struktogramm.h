// struktogramm.h
#ifndef STRUKTOGRAMM_H
#define STRUKTOGRAMM_H

#include "katce_graphics.h"
#include "katce_text.h"
#include "katce_input.h" 
#include "globals.h"
void null_feld(int tiefe, schachtelungstype *r);
void alles_zuruecksetzen(strukturfeld *s, schachtelungstype *r);
void writeln(const char *text, int x, int y);
void breite_berechnen(strukturfeld *s, schachtelungstype *r);
void hoehe_berechnen(strukturfeld *s, schachtelungstype *r);
void struktogramm_zeichnen(strukturfeld *s, schachtelungstype *r);
void text_eingeben(strukturfeld *s, schachtelungstype *r, int oef);
void scroll_viewport_setzen(void);
void scroll_viewport_zurueck(void);
void tap_in_logisch(int *x, int *y);
int dialog_einlesen(const char *frage, char *puffer, int max_len,
                    int nur_ziffern, strukturfeld *s, schachtelungstype *r);
void dialog_band_zeichnen(int hoehe);
int svg_speichern(strukturfeld *s, schachtelungstype *r,
                  const char *dateiname, int mit_nummern);                    
int get_last_nr(strukturfeld *s);
int einfuegen_moeglich(strukturfeld *s, schachtelungstype *r);
void seriell_verschieben(schachtelungstype *r);
void struktur_ausgeben(strukturfeld *s);
int feld_am_punkt(int x, int y, strukturfeld *s);

int feld_waehlen(const char *frage, strukturfeld *s, schachtelungstype *r, int nur_oeffnen);                              
void verarbeitung_eingeben(strukturfeld *s, schachtelungstype *r, int oef);
void verarbeitung_zeichnen(strukturfeld *s, int idx);
void alternativen_eingeben(strukturfeld *s, schachtelungstype *r, int oef) ;
void Parallelverarb_eingeben(strukturfeld *s, schachtelungstype *r, int oef) ;
void schleife_eingeben(strukturfeld *s, schachtelungstype *r, int oef) ;
void up_v_tausch(strukturfeld *s, schachtelungstype *r, int oef); 
void loeschen(strukturfeld *s, schachtelungstype *r, int oef); 
void monitor(strukturfeld *s, schachtelungstype *r); 
int get_tiefe(int nr, schachtelungstype *r);
void zahlen_loeschen(strukturfeld *s); 
void zahlen_einfuegen(strukturfeld *s); 
void y_offset_plus(strukturfeld *s) ;
void y_offset_minus(strukturfeld *s) ;
void y_offset_null(strukturfeld *s);
void laden(strukturfeld *s, schachtelungstype *r);
void sichern(strukturfeld *s, schachtelungstype *r);
int name_bereinigen(char *puffer);
int drucken(strukturfeld *s, schachtelungstype *r);
void rahmen_zeichnen(strukturfeld *s);    /* erst unten definiert */
void hidemenue();
void bearbeiten_info();
void bearbeiten_leiste();
void alternativen_info();
void schleife_info();
/* globals.h */
void bild_auffrischen(void);   /* zeichnet je nach bildschirm alles neu + 1x Present */
#ifdef __ANDROID__
static void android_dateipfad(const char *name, const char *erweiterung,
                               char *ziel, int ziel_groesse);
#endif
int wahl();  // Gibt die gewählte Funktionstaste zurück (1-10)
// Menü anzeigen
void projekt_info();
#endif // STRUKTOGRAMM_H

