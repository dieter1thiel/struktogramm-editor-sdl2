// struktogramm.c
#include <SDL.h>
#include <SDL_ttf.h>
#include "katce_graphics.h"
#include "globals.h"
#include "struktogramm.h"
#include "touch_buttons.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <dirent.h>

#define LIGHTGRAY (SDL_Color){220, 220, 220, 255}
int bildschirm = 0;
static int svg_mit_nummern = 0;
static void feld_waehlen_bild(const char *frage, const char *eingabe,
                              strukturfeld *s, schachtelungstype *r);
                              
void bild_auffrischen(void) {
    ClearDevice(WHITE);
    //SDL_RenderClear(renderer);
    switch (bildschirm) {
        case 1: projekt_info(); break;
        case 2: struktogramm_zeichnen(&s, &r);  bearbeiten_info(); break;
        case 3: alternativen_info(); break;      /* Untermenues nach Bedarf */
        case 4: schleife_info(); break;
        /* ... */
    }
    SDL_RenderPresent(renderer);
}
/* Weisses Band ueber dem Struktogramm-Hintergrund fuer
   Dialogflaechen (14.12.). Aufrufen NACH struktogramm_zeichnen,
   VOR den Dialogtexten/-Buttons.                              */
void dialog_band_zeichnen(int hoehe)
{
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_Rect deckel = { 0, 0, WINDOW_WIDTH, hoehe };
    SDL_RenderFillRect(renderer, &deckel);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
}
void hidemenue(void) {
    /* Zone oben: Titel + ggf. Dialogtext-Reste (beide Plattformen) */
    SDL_Rect oben = { 0, 0, WINDOW_WIDTH, 30 + 2 * (TB_ZELLE_H + 4) };  /* = 150 */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderFillRect(renderer, &oben);

#ifdef __ANDROID__
    /* Zone unten: die komplette zweizeilige Touch-Leiste          */
    SDL_Rect unten = { 0, WINDOW_HEIGHT - 2 * TB_ZELLE_H - 10,
                       WINDOW_WIDTH, 2 * TB_ZELLE_H + 10 };
    SDL_RenderFillRect(renderer, &unten);
#endif
}



/* Scroll-/Zoom-Zustand als Viewport anwenden (14.12.) - vor
   JEDEM Zeichnen, das den gescrollten Zustand zeigen soll.
   Identisch zum bisherigen Schleifenkopf von bearbeiten.      */
void scroll_viewport_setzen(void)
{
    SDL_Rect lv;  float sx, sy;
    SDL_RenderGetViewport(renderer, &lv);
    SDL_RenderGetScale(renderer, &sx, &sy);

    if (zoom_aktiv) {
        int shx = (int)(MARGIN * zoom_faktor - 3.0f);
        int shy = (int)(y_offset  * zoom_faktor - 3.0f);
        SDL_Rect vp = { lv.x - shx, lv.y - shy, lv.w + shx, lv.h + shy };
        SDL_RenderSetViewport(renderer, &vp);
        SDL_RenderSetScale(renderer, sx * zoom_faktor, sy * zoom_faktor);
    } else if (y_offset != 0) {
        SDL_Rect vp = { lv.x, lv.y - y_offset, lv.w, lv.h };
        SDL_RenderSetViewport(renderer, &vp);
    }
}

/* Danach: logische Groesse NEU ANWENDEN (nicht SetScale(1,1) -
   zerstoert auf Android die Letterbox-Skalierung!)             */
void scroll_viewport_zurueck(void)
{
    SDL_RenderSetLogicalSize(renderer, WINDOW_WIDTH, fenster_hoehe);
}


/* ---------- meldung_warten (Dieter 19.10.) --------------------
   EINHEITLICHES Muster fuer alle Meldungen im Menueband:
   weisses Band, Text, Present, beliebige Taste abwarten.
   Seit dieser Funktion wird weder das Present noch der
   Hinweis 'Taste druecken!' je wieder vergessen           */
void meldung_warten(const char *text)
{
    hidemenue();
    RenderText(text, 10, 10, BLACK, font);
    SDL_RenderPresent(renderer);
    ReadKey();
}


 void text_eingeben(strukturfeld *s, schachtelungstype *r, int oef) {
    char input[STR79_LENGTH];
    char frage[STR79_LENGTH];
    int  nummer;
	(void)oef; 
	
    /* KEIN neues Element mehr anlegen! F1 aendert nur den Text
       einer VORHANDENEN Verarbeitung (art != 0, nicht Wurzel). */
       
    hidemenue();
    nummer = feld_waehlen("Text aendern, Struktur Nr. - Feld antippen!", s, r, 0);
    if (nummer < 0) return;   
       
       
      
    /* Neuer Text im SDL-Dialog                                 */
    sprintf(frage, "Neuer Text fuer Element %d:", nummer);
    if (dialog_einlesen(frage, input, STR79_LENGTH, 0, s, r) != 0) {
        return;                              /* ESC = Abbruch     */
    }

    strncpy((*s)[nummer].text, input, STR79_LENGTH - 1);
    (*s)[nummer].text[STR79_LENGTH - 1] = '\0';

    /* Geometrie NICHT anfassen: Breite/Hoehe/Position bleiben,
       der Text steht ohnehin zentriert im Rechteck              */
}               


int get_last_nr(strukturfeld *s)
{
    int i = MAX_STRUKTUR;
    while (i > 0 && (*s)[i].text[0] == '\0') {
        i--;
    }
    return i;
}

void tap_in_logisch(int *x, int *y)
{
    /* 15.12.: SDL liefert Maus-/Touch-Events bei gesetzter
       Logical-Size BEREITS in logischen Koordinaten (Beweis:
       geo-dump, Tap auf Feld-10-Mitte kam als wy=556 an, Feld 10
       liegt bei 536..578 logisch). KEIN Teilen durch sx/sy und
       KEIN lv-Abzug - nur die Scroll-/Zoom-Verschiebungen
       zurueckrechnen!                                          */
    if (zoom_aktiv) {
        int shx = (int)(MARGIN * zoom_faktor - 3.0f);
        int shy = (int)(y_offset  * zoom_faktor - 3.0f);
        *x = (int)(*x / zoom_faktor + shx);
        *y = (int)(*y / zoom_faktor + shy);
    } else {
        *y += y_offset;      /* x bleibt: Spalten sind unverschoben */
    }
}

/* ---------- Modaler SDL-Eingabedialog (Umlaut-faehig 19.10.) ----
   UTF-8-Eingabe ueber SDL_TEXTINPUT (e.text.text = UTF-8-String,
   kann mehrere Bytes pro Zeichen sein: ae/oe/ue/ss = 2 Bytes).
   KLASSISCHE FALLE: bei aktiver Text-Eingabe liefern Buchstaben-
   tasten KEYDOWN *UND* TEXTINPUT - Zeichen duerfen NUR aus dem
   TEXTINPUT-Event geholt werden, sonst doppelt im Puffer!
   Backspace loescht GANZE Zeichen (alle UTF-8-Folgebytes)   */
int dialog_einlesen(const char *frage, char *puffer, int max_len,
                    int nur_ziffern, strukturfeld *s, schachtelungstype *r)
{
    SDL_Event e;
    int len = 0;                     /* Laenge in BYTES            */
    int fertig = 0;
    char pend = 0;  /* KEYDOWN-Buchstabe, wartet auf sein TEXTINPUT */
    const SDL_Rect rahmen = { 10, 60, WINDOW_WIDTH - 20, 40 };
	/* lokale Variablen oben im dialog_einlesen dazu: */
	char  letzte_einf[8] = "";
	int   letzte_einf_len = 0;

	/* statt der ts-Vergleiche: */
	int kd_seit_textinput = 0;    /* KEYDOWN seit letztem TEXTINPUT? */
	int burst_n = 0;               /* per pend-Flush nachgebaute Bytes  */
    puffer[0] = '\0';
    /* VOLLST�NDIGES Bild statt nur Band: der Backbuffer ist nach
       einem Present nicht garantiert erhalten (Bug 19.10.:
       erster Dialog nach Start -> schwarz unter dem Band)    */
    ClearDevice(WHITE);
    hidemenue();
    scroll_viewport_setzen();          /* NEU: Hintergrund im  */
    struktogramm_zeichnen(s, r);       /*       Scrollzustand   */
    scroll_viewport_zurueck();         /* NEU: Dialog flach     */
    dialog_band_zeichnen(110);            /* NEU: Deckel bis y=55   */
    RenderText(frage, 10, 10, BLACK, font);    
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &rahmen);
    RenderText(puffer, rahmen.x + 5, rahmen.y + 10, BLACK, font);
    SDL_RenderPresent(renderer);
    SDL_StartTextInput();            /* UTF-8-Eingabe aktivieren  */

    /* ============================================================
       FUENF EINGABE-VERHALTENSWEISEN (Android, 10/11.2026):
       1. Normales Tippen: KEYDOWN + TEXTINPUT-Paar, ZWISCHEN-
          schalten von TEXTEDITING (Composing) - Zeichen NUR aus
          TEXTINPUT, KEYDOWN-Buchstaben nur als pend merken.
       2. Maschinen-TEXTINPUT-Dups: identisches TEXTINPUT ohne
          KEYDOWN dazwischen -> kd_seit_textinput-Dedupe.
       3. Gboard-ENTER-Burst: Backspace x N + Shift + Buchstaben
          als NUR-KEYDOWNs -> pend-Flush (nur bei KEYDOWN!) baut
          auf; Loeschen und Nachbau heben sich auf.
       4. Samsung-ENTER-Burst: wie 3, PLUS ganzes Wort als ein
          mehrzeicheniges TEXTINPUT -> burst_n-Zaehler: die per
          Flush nachgebauten Bytes entfernen, Wort einfuegen.
       5. Steuer-Tasten (Backspace/ESC/RETURN): KEYDOWN-Zweig.
       Flush VOR WaitEvent = stale-e-Falle (Doppelbuchstaben).
       Wichtigste Falle: die Reihenfolge WAIT->FLUSH->DIAGNOSE->
       KEYDOWN->TEXTINPUT->REDRAW nicht anroesten!
       ============================================================ */

while (!fertig) {
    int veraendert = 0;

    if (SDL_WaitEvent(&e) == 0) { SDL_StopTextInput(); return -1; }

/* Flush: NUR bei KEYDOWN. TEXTEDITING/TEXTINPUT heissen:
   die Tastatur ist noch in der Composing-Phase - pend wartet. */
if (pend != 0 && e.type == SDL_KEYDOWN) {
    if (len + 1 < max_len && (!nur_ziffern || (pend >= '0' && pend <= '9'))) {
        puffer[len++] = pend; puffer[len] = '\0'; veraendert = 1;
        burst_n++;                                   /* ← DIESE ZEILE NEU */
    }
    pend = 0;
}

/* Diagnose entfernt */









   /* --- 0) TOUCH: ESC-Button + Tastatur-zurueckholen ---  NEU */
    if (e.type == SDL_MOUSEBUTTONDOWN) {
        int b = tb_hit(e.button.x, e.button.y);
        if (b == 97) {                       /* ESC-Button = ESC-Taste */
            SDL_StopTextInput();
            tb_reset();                      /* Geister-Boxen-Falle! */
            return -1;
        }
        /* Tip ins Eingabefeld: Tastatur wieder oeffnen */
        if (e.button.x >= rahmen.x && e.button.x <= rahmen.x + rahmen.w &&
            e.button.y >= rahmen.y && e.button.y <= rahmen.y + rahmen.h) {
            SDL_StartTextInput();
            
        }
    }


    /* --- 1) KEYDOWN: reine STEUERTASTEN, NIEMALS Buchstaben ---
       Buchstaben kommen als KEYDOWN *und* TEXTINPUT - hier waere
       die Einfuegung doppelt! Daher: Buchstaben nur pend merken. */ 
    if (e.type == SDL_KEYDOWN) {
        SDL_Keycode k = e.key.keysym.sym;
        kd_seit_textinput = 1;              /* KEYDOWN trennt TEXTINPUTs */



        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
            fertig = 1;                    /* pend ist oben laengst gefluetet */
        }
        else if (k == SDLK_ESCAPE) {
            SDL_StopTextInput();
            return -1;                     /* Abbruch */
        }
        else if (k == SDLK_BACKSPACE && len > 0) {
        /* im BACKSPACE-Zweig: */
			len--;
			while (len > 0 && (puffer[len] & 0xC0) == 0x80) len--;
				puffer[len] = '\0';
			if (burst_n > 0) burst_n--;             /* Burst-Zaehler mitloeschen */
				veraendert = 1;
		}
        else if (k >= 32 && k < 127 && !e.key.repeat) {
            pend = (char)k;                 /* Tastatur-Commit ohne TEXTINPUT */
        }
    }
    /* --- 2) TEXTINPUT: DIE Quelle fuer Zeichen --- */
    else if (e.type == SDL_TEXTINPUT) {
		pend = 0;   /* TEXTINPUT liefert das Zeichen -> KEYDOWN-Kandidat verwerfen! */
        int l = (int)strlen(e.text.text);
        int i, ok = 1;
        
         /* Samsung-Falle (08.11.): mehrzeicheniges TEXTINPUT waehrend
           der pend-Flush Burst-Buchstaben nachgebaut hat = die Tastatur
           committet das GANZE Wort -> Nachbau war verfrueht, ersetzen */
        if (l > 1 && burst_n > 0) {
            len -= burst_n;
            if (len < 0) len = 0;
            puffer[len] = '\0';
            burst_n = 0;
        }
        else if (l == 1) {
            burst_n = 0;   /* normales Einzelizeichen beendet Burst-Phase */
        }
        
        
        if (nur_ziffern) {
            for (i = 0; i < l; i++)
                if (e.text.text[i] < '0' || e.text.text[i] > '9') ok = 0;
        }
        /* Maschinen-Dup: identisches TEXTINPUT direkt nach dem
           vorigen, ohne KEYDOWN dazwischen */
        if (ok && l == letzte_einf_len && l < (int)sizeof(letzte_einf)
            && memcmp(e.text.text, letzte_einf, l) == 0
            && kd_seit_textinput == 0) {
        }
        else if (ok && len + l < max_len) {
            memcpy(puffer + len, e.text.text, l);
            len += l;
            puffer[len] = '\0';
            veraendert = 1;
        }
        if (l < (int)sizeof(letzte_einf)) {  /* Merker fuer Dreifach-Dups */
            memcpy(letzte_einf, e.text.text, l);
            letzte_einf[l] = '\0';
            letzte_einf_len = l;
        }
        /* ganz am Ende des TEXTINPUT-Zweigs: */
        /* WICHTIG: nach jedem TEXTINPUT zuruecksetzen */
            kd_seit_textinput = 0;    
       
        
    }
else if (e.type == SDL_WINDOWEVENT
         && (e.window.event == SDL_WINDOWEVENT_RESTORED
             || e.window.event == SDL_WINDOWEVENT_EXPOSED)) {
    veraendert = 1;      /* bestehenden Redraw-Pfad wiederverwenden */
}
    /* --- 3) pend-Flush + Redraw wie gehabt (am Schleifenkopf bzw. unten) --- */

        if (veraendert) {           /* NUR bei Eingabe komplett neu */
			ClearDevice(WHITE);
			hidemenue();
			scroll_viewport_setzen();          /* NEU: Hintergrund im  */
			struktogramm_zeichnen(s, r);       /*       Scrollzustand   */
			scroll_viewport_zurueck();         /* NEU: Dialog flach     */
			dialog_band_zeichnen(110);        /* NEU: Deckel hier!   */
			RenderText(frage, 10, 10, BLACK, font);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
            SDL_RenderDrawRect(renderer, &rahmen);
            RenderText(puffer, rahmen.x + 5, rahmen.y + 10, BLACK, font);
            tb_reset();                                    /* ← NEU */
            tb_button_box("ESC: Abbruch", 97, 10,          /* ← NEU */
                           WINDOW_HEIGHT - 60, 150, 45);   /* ← NEU */
            SDL_RenderPresent(renderer);
        }
        
    }
    SDL_StopTextInput();
    
    return 0;
}

int einfuegen_moeglich(strukturfeld *s, schachtelungstype *r)
{
    int a, b, c;
    
	(void)s;               /* Parameter wird hier nicht benutzt  */
	

    /* SONDERFALL Wurzel: sie steht als 0 in der Tabelle, aber 0 ist
       auch der Leerwert aller Zellen! Deshalb direkt an ihrer
       bekannten Position r[0][1][1] behandeln.                     */
    if (lfd_nr == 0) {
        if ((*r)[0][1][1] == 0) {          /* Wurzel vorhanden?   */
            ser       = 1;
            par       = 1;
            akt_tiefe = 0;
            return 1;
        }
        return 0;                          /* keine Wurzel da      */
    }

    /* ECHTE TABELLENSUCHE wie im Pascal-Original. KEIN Shortcut
       mehr fuer die 'lineare Kette' - seit layout_kette tabellen-
       gesteuert laeuft, MUSS der echte Platz (Reihe/Spalte) her,
       sonst landen Einfuegungen alle an derselben Position       */
    for (c = 0; c <= MAX_TIEFE; c++) {
        for (a = 1; a <= MAX_SER; a++) {
            for (b = 1; b <= MAX_PAR; b++) {
                if (   (abs((*r)[c][a][b]) == lfd_nr)
                    && (lfd_nr > 0)
                    && (((*r)[c][0][b] < MAX_SER)) ) {
                    /* Treffer: Position merken */
                    ser       = a;
                    par       = b;
                    akt_tiefe = c;
                    return 1;                 /* moeglich */
                }
            }
        }
    }
    return 0;                                 /* nicht moeglich */
}

void struktur_ausgeben(strukturfeld *s)
{	
	(void)s;               /* Parameter wird hier nicht benutzt  */
	
	for (int y = 1; y <= MAX_SER; y++){
#ifdef DEBUG
		printf("art: %d, hoehe: %d, breite: %d, xrechts: %d  yoben: %d , text: %s, nr: %s  \n"
			,(*s)[y].art, (*s)[y].hoehe, (*s)[y].breite, (*s)[y].xrechts, (*s)[y].yoben,(*s)[y].text, (*s)[y].nr);
#endif
	}
}

/* === Blockfunktionen aus dem Pascal-Original === */

/* seriell_verschieben: Spaltenelemente ab ser+1 nach hinten      */
void seriell_verschieben(schachtelungstype *r)
{
    int y;
    for (y = MAX_SER; y >= ser + 1; y--) {
        (*r)[akt_tiefe][y][par] = (*r)[akt_tiefe][y - 1][par];
    }
}
/* seriell_aufruecken: Spaltenelemente ab ser eine Position nach
   vorn, letzte Zelle leeren, Spaltenzaehler -1 (Original)        */
void seriell_aufruecken(schachtelungstype *r)
{
    int y;
    for (y = ser; y <= MAX_SER - 1; y++) {
        (*r)[akt_tiefe][y][par] = (*r)[akt_tiefe][y + 1][par];
    }
    (*r)[akt_tiefe][MAX_SER][par] = 0;
    (*r)[akt_tiefe][0][par] = (*r)[akt_tiefe][0][par] - 1;

}
/* oeffnen_moeglich: gibt zurueck, ob das Oeffnen einer einfachen
   Struktur zu einem Block moeglich ist; setzt bei Erfolg
   ser/par/akt_tiefe auf den gefundenen Tabellenplatz.
   ACHTUNG (Dieter 13.10.): Unterprogramm (art 3) kann NICHT
   geoeffnet werden! Einzige Aktion fuer ein UP ist die
   Rueckwandlung in eine einfache Verarbeitung (F8, up_v_tausch) */
int oeffnen_moeglich(int lfd_nr, strukturfeld *s, schachtelungstype *r)
{
    int a, b, c;
    (void)s;                       /* Struktur selbst unbenutzt      */
    for (c = 0; c <= MAX_TIEFE; c++) {
        for (a = 1; a <= MAX_SER; a++) {
            for (b = 1; b <= 10; b++) {
                if ((*r)[c][a][b] == lfd_nr && lfd_nr > 0 &&
                    ((*s)[lfd_nr].art == 2 ||
                     (*s)[lfd_nr].art == 8)) {
                    ser = a;
                    par = b;
                    akt_tiefe = c;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* tiefe_verschieben: alle Ebenen ab akt_tiefe+1 um eins nach
   hinten schieben (Platz fuer neue Ebene schaffen)             */
void tiefe_verschieben(schachtelungstype *r)
{
    int z, y, x;
    for (z = MAX_TIEFE; z >= akt_tiefe + 1; z--) {
        for (y = 0; y <= MAX_SER; y++) {
            for (x = 0; x <= 10; x++) {
                (*r)[z][y][x] = (*r)[z-1][y][x];
            }
        }
    }
}

/* null_feld: eine Ebene der Tabelle komplett auf 0 setzen      */
void null_feld(int tiefe, schachtelungstype *r)
{
    int y, x;
    for (y = 0; y <= MAX_SER; y++) {
        for (x = 0; x <= 10; x++) {
            (*r)[tiefe][y][x] = 0;
        }
    }
}

void verarbeitung_eingeben(strukturfeld *s, schachtelungstype *r, int oef)
{
    char text1[STR79_LENGTH];
    char text3[STR79_LENGTH];
    char puffer[STR79_LENGTH];
    char frage[STR79_LENGTH];
    int  nummer;
    (void)oef;

    strcpy(text1, "                Verarbeitung einfuegen, hinter welche Struktur Nr:     ?     ");
    strcpy(text3, "  Nicht moeglich!                               Taste druecken!               ");

    hidemenue();
    /* Aufforderung ins freie Menueband zeichnen - NICHT den ganzen
       Bildschirm loeschen (frueher: schwarzer RenderClear -> das
       Fenster wurde schwarz/weiss je nach Zweig!)                    */

    /* VORSCHLAG Dieter: Bei der ERSTEN Verarbeitung nicht nach
       der Nr fragen - sie beginnt einfach bei 1                */
    if (last_nr == 0) {                   /* Kette noch leer      */
        hidemenue();
        RenderText("    Erste Verarbeitung - Text eingeben:", 10, 10, BLACK, font);
        SDL_RenderPresent(renderer);

        lfd_nr = 1;                       /* erste Nummer          */
        switch (choice) {                  /* gewaehlte Art uebernehmen */
            case 1: (*s)[1].art = 3;  break;   /* Unterprogramm     */
            case 2: (*s)[1].art = 2;  break;   /* Verarbeitung      */
            case 3: (*s)[1].art = 8;  break;   /* Abbruchanweisung  */
            default: (*s)[1].art = 2; break;
        }
        (*s)[1].hoehe = ZEILE_H;
        (*s)[1].breite  = WINDOW_WIDTH - 2 * MARGIN;
        (*s)[1].xrechts = MARGIN + (*s)[1].breite;
        (*s)[1].yoben   = MARGIN + 100;   /* erste Zeile           */
        sprintf((*s)[1].nr, "%d", 1);
        (*s)[1].text[0] = '\0';
        last_nr = 1;

        /* in die Schachtelungstabelle - wie Pascal-Init:
           Element 1 an [0][1][1], Zaehler [0][1][0]=1 (ein Stamm),
           Spaltenzaehler [0][0][1]=1                               */
        (*r)[0][1][1] = 1;
        (*r)[0][1][0] = 1;
        (*r)[0][0][1] = 1;

        /* Text direkt im SDL-Dialog abfragen                   */
        if (dialog_einlesen("Erste Verarbeitung - Text eingeben:",
                            puffer, STR79_LENGTH, 0, s, r) == 0) {
            strncpy((*s)[1].text, puffer, STR79_LENGTH - 1);
            (*s)[1].text[STR79_LENGTH - 1] = '\0';
        }
        return;                          /* fertig - keine Nr-Abfrage */
    }



    hidemenue();
    nummer = feld_waehlen("Verarbeitung einfügen hinter Nr. - Feld antippen!", s, r, 0);
    if (nummer < 0) return;                     /* ESC-Abbruch */


    /* Struktur-Nr im SDL-Dialog erfragen (nur Ziffern)          
    if (dialog_einlesen("Verarbeitung einfuegen, hinter welche Struktur Nr:",
                        puffer, STR79_LENGTH, 1, s, r) != 0) {
        return;                          
    }
    nummer = atoi(puffer);
    lfd_nr = nummer;
*/

    hidemenue();
	lfd_nr = nummer;
    if (einfuegen_moeglich(s, r)) {
        if (ser + 1 > MAX_SER) {
            meldung_warten("Struktur nicht moeglich - Reihen voll!");
            return;
        }
        /* --- PASCAL-SEMANTIK: Nummern sind STABIL!
               Kein Verschieben des s[]-Feldes, keine Neu-
               nummerierung. Die REIHENFOLGE regelt allein die
               r-Tabelle (seriell_verschieben). Neue Nummer
               kommt IMMER ans Feldende: lfd_nr = last_nr + 1.
               (Das alte Array-Shifting zerstoerte Tabellen-
               referenzen: Eintraege zeigten auf alte Nummern,
               layout_kette lief ins Leere -> yoben=0-Bug)     */
   
        lfd_nr = last_nr + 1;

        /* --- Neues Element ans Feldende setzen ---------------- */
        switch (choice) {
            case 1: (*s)[lfd_nr].art = 3;  break;   /* F1: Unterprogramm  */
            case 2: (*s)[lfd_nr].art = 2;  break;   /* F2: Verarbeitung   */
            case 3: (*s)[lfd_nr].art = 8;  break;   /* F3: Abbruchanweis. */
            default: (*s)[lfd_nr].art = 2; break;
        }
        (*s)[lfd_nr].hoehe  = ZEILE_H;
        (*s)[lfd_nr].breite = WINDOW_WIDTH - 2 * MARGIN;
        (*s)[lfd_nr].xrechts = MARGIN + (*s)[lfd_nr].breite;
        sprintf((*s)[lfd_nr].nr, "%d", lfd_nr);
        (*s)[lfd_nr].text[0] = '\0';        /* Text kommt gleich */

        /* --- Tabelle: hinter Ziel einreihen ------------------ */
        if ((*r)[akt_tiefe][ser + 1][par] != 0) {
            seriell_verschieben(r);         /* Nachfolger runter   */
        }
        (*r)[akt_tiefe][ser + 1][par] = lfd_nr;
        (*r)[akt_tiefe][0][par] = (*r)[akt_tiefe][0][par] + 1;

        last_nr = last_nr + 1;          /* Kette um eins laenger   */

        /* Text im SDL-Dialog einlesen.
           VORSICHT: dialog_einlesen ruft struktogramm_zeichnen,
           das die GLOBALE Variable lfd_nr als Schleifenzaehler
           ueberschreibt! Deshalb Nummer lokal sichern.           */
        {
            int nr_neu = lfd_nr;
            sprintf(frage, "Text fuer %d:", nr_neu);
            if (dialog_einlesen(frage, puffer, STR79_LENGTH, 0, s, r) == 0) {
                strncpy((*s)[nr_neu].text, puffer, STR79_LENGTH - 1);
                (*s)[nr_neu].text[STR79_LENGTH - 1] = '\0';
            }
            lfd_nr = nr_neu;              /* globalen Stand wiederherstellen */
        }
    } else {
        /* Fehlermeldung: 'Nicht moeglich!' im Menueband + warten */
        meldung_warten(text3);
    }
}

/* ---------- Bedingte Verarbeitung (art 4) - wie Original ----------
   Rechteck + Ecke oben rechts (Bedingungsfeld)                 */
void bed_verarb_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect r;
    int x_l, x_r, x_n;          /* links / rechts / NEIN-Kante    */
    int y_t, y_h;

    r.x = (*s)[idx].xrechts - (*s)[idx].breite;
    r.y = (*s)[idx].yoben   - (*s)[idx].hoehe;
    r.w = (*s)[idx].breite;
    r.h = (*s)[idx].hoehe;

    x_l = r.x;
    x_r = r.x + r.w;
    x_n = x_r - 60;              /* schmale NEIN-Kante rechts      */
    y_t = r.y;
    y_h = r.y + ZEILE_H;        /* Unterkante des Kopfteils       */

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    /* Aussenrechteck des Blocks                                 */
    SDL_RenderDrawRect(renderer, &r);

    /* Kopfdreieck: Diagonalen NICHT zur Mitte, sondern zur
       schmalen NEIN-Kante (Dieter 05.10.): der JA-Bereich ist
       breit, der NEIN-Streifen schmal und leer                  */
    SDL_RenderDrawLine(renderer, x_l, y_t, x_n, y_h);
    SDL_RenderDrawLine(renderer, x_r, y_t, x_n, y_h);

    /* Kopf von den Zweigen trennen                              */
    SDL_RenderDrawLine(renderer, x_l, y_h, x_r, y_h);

    /* Senkrechte Trennlinie am NEIN-Streifen (nur unterhalb des
       Kopfs, bis zur Block-Unterkante)                          */
    SDL_RenderDrawLine(renderer, x_n, y_h, x_n, r.y + r.h);

    /* Element-Nr oben links                                     */
    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);
    /* Bedingung im Kopf, ZENTRIERT ueber der Dreiecksspitze      */
    if ((*s)[idx].text[0] != '\0') {
        int tw = 0, th = 0;
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        if (tw > x_n - x_l - 20) tw = x_n - x_l - 20;
        RenderText((*s)[idx].text, x_l + (x_n - x_l - tw) / 2,
                   y_t + 4, BLACK, font);
    }

    /* ja / nein unterhalb der Diagonalen                         */
    RenderText("ja",   x_l + 10,      y_h - 24, BLACK, font);
    RenderText("nein", x_r - 45,      y_h - 24, BLACK, font);
}

/* ---------- Mehrfache Alternative (art 6) - Grundriss ----------
   wie im Original zunaechst nur Rechteck + Text; die Trennlinien
   zwischen den Faellen zeichnen wir, sobald hoehe_berechnen/
   breite_berechnen die Staemme liefern                            */
void mehrf_alternative_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect box;               /* NICHT 'r' - wuerde die globale
                                   Schachtelungstabelle r
                                   ueberdecken (Kompilierfehler
                                   Dieter 05.10.)                    */
    int x_l, x_r, y_t, y_h;
    int staemme;
    int tw = 0, th = 0;

    box.x = (*s)[idx].xrechts - (*s)[idx].breite;
    box.y = (*s)[idx].yoben   - (*s)[idx].hoehe;
    box.w = (*s)[idx].breite;
    box.h = (*s)[idx].hoehe;

    x_l = box.x;
    x_r = box.x + box.w;
    y_t = box.y;
    y_h = box.y + ZEILE_H;      /* Unterkante des Kopfteils     */

    /* Fallzahl aus der globalen Schachtelungstabelle r:
       die Ebene, deren Wurzel dieses Element ist               */
    staemme = 0;
    {
        int a;
        for (a = 1; a <= MAX_TIEFE; a++) {
            if (r[a][0][0] == idx) {
                staemme = r[a][1][0];
                break;
            }
        }
    }
    if (staemme < 2) staemme = 2;         /* Sicherheitsminimum    */

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    /* Aussenrechteck des Blocks                                 */
    SDL_RenderDrawRect(renderer, &box);

    /* EIN EINZIGES Dreieck im Kopf (Dieter 10.10., Vorlage
       NassiShneiderman-case.svg): KEIN Faecher! Eine Diagonale
       von links oben zur Apex-Spitze unten (Ursprungspunkt),
       die andere von dort nach rechts oben. Der LINKE Zweig
       traegt die Faelle (Fall x), der RECHTE Zweig ist der
       DEFAULT-Zweig. Apex = Grenze zwischen letzter Fall-
       spalte und default-Spalte                            */
    {
        int x_apex = x_l + box.w * (staemme - 1) / staemme;
        SDL_RenderDrawLine(renderer, x_l, y_t, x_apex, y_h);
        SDL_RenderDrawLine(renderer, x_apex, y_h, x_r, y_t);
    }

    /* 'default' im rechten Dreieck, auf halber Hoehe ueber
       der Kopf-Trennlinie                                          */
    {
        int twd = 0, thd = 0;
        int x_apex = x_l + box.w * (staemme - 1) / staemme;
        TTF_SizeText(font, "default", &twd, &thd);
        RenderText("default",
                   x_apex + (x_r - x_apex - twd) / 2,
                   y_h - thd +3, BLACK, font);
    }

    /* Element-Nr oben links                                     */
    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);

    /* Variable/Ausdruck OBEN im Kopf, zentriert                  */
    if ((*s)[idx].text[0] != '\0') {
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        if (tw > box.w - 40) tw = box.w - 40;
        RenderText((*s)[idx].text, x_l + (box.w - tw) / 2,
                   y_t + 4, BLACK, font);
    }
}

/* ---------- Parallelverarbeitung (art 7) - wie Original ----------
   Rechteck + gestrichelte Linien oben und unten                  */
void parallelverarb_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect r;
    int x_l, x_r, y_t, y_b;

    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    x_r = (*s)[idx].xrechts;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;
    y_b = (*s)[idx].yoben;

    r.x = x_l; r.y = y_t; r.w = x_r - x_l; r.h = y_b - y_t;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &r);

    /* gestrichelte Linien oben + unten (SDL: Strichlierung via
       SDL_SetRenderDrawBlendMode nicht noetig - kurze Segmente) */
    {
        int x;
        for (x = x_l; x < x_r; x += 12) {
            SDL_RenderDrawLine(renderer, x, y_t + 40,
                               x + 6, y_t + 40);
            SDL_RenderDrawLine(renderer, x, y_b - 40,
                               x + 6, y_b - 40);
        }
    }

    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);
    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text, x_l + 40, y_t + 8, BLACK, font);
    }
}

/* ---------- Abbruchanweisung (art 8) - wie Original ----------
   Rechteck + Pfeil, der auf die Mitte zeigt                      */
void abbruchanw_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect r;
    int x_l, x_r, y_t, y_b, y_m;

    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    x_r = (*s)[idx].xrechts;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;
    y_b = (*s)[idx].yoben;
    y_m = y_t + (y_b - y_t) / 2;

    r.x = x_l; r.y = y_t; r.w = x_r - x_l; r.h = y_b - y_t;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &r);

    /* Pfeil: Linie nach rechts + Spitze                           */
    SDL_RenderDrawLine(renderer, x_l + 60, y_m, x_l + 160, y_m);
    SDL_RenderDrawLine(renderer, x_l + 160, y_m, x_l + 140, y_m - 8);
    SDL_RenderDrawLine(renderer, x_l + 160, y_m, x_l + 140, y_m + 8);

    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);
    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text, x_l + 170, y_m - 8, BLACK, font);
    }
}

/* ---------- Schleifen (art 9/10/11) - Vorlage Dieter 11.10.:
   Vorbedingung: Kopf oben mit Diagonale (Spitze unten-links)
   Nachbedingung: Kopf unten, Diagonale gespiegelt (Spitze oben-
   rechts). Wiederholung: Kopf oben ohne Diagonale            */
/* ---------- Vorbedingte Schleife (art 9) -------------------
   Kopf OBEN (Dieters Vorlage 11.10.): Bedingungsstreifen eine
   Zeile hoch, Diagonale von der RECHTEN OBEREN Ecke zur
   linken unteren (Spitze unten-links), Bedingung links im
   Dreieck. Trennlinie zum Rumpf. Kinder stapeln ab Kopf-Ende  */
void schleife_vorbeding_zeichnen(strukturfeld *s, int idx)
{
    int x_l, x_r, y_t, y_b;

    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    x_r = (*s)[idx].xrechts;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;
    y_b = (*s)[idx].yoben;
   // y_h = y_t + ZEILE_H;              /* Unterkante Kopf       */

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    /* Aussenrechteck + Kopf-Trennlinie                       */
    {
        SDL_Rect r = { x_l, y_t, x_r - x_l, y_b - y_t };
        SDL_RenderDrawRect(renderer, &r);
    }
    //SDL_RenderDrawLine(renderer, x_l, y_h, x_r, y_h);

    /* KEINE Diagonale (Dieter 11.10.): alle drei Schleifentypen
       sind schlichte Kopf-/Fuss-Streifen                     */

    /* Nummer oben links im Kopf                                */
    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);

    /* Bedingung links im Kopfstreifen                          */
    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text, x_l + 40, y_t + 8, BLACK, font);
    }
}

/* ---------- Nachbedingte Schleife (art 10) ------------------
   Kopf UNTEN (Vorlage 11.10.): Bedingungsstreifen am Block-
   Fuss, Diagonale von der LINKEN UNTEREN Ecke hinauf nach
   rechts oben (Spitze oben-rechts), Bedingung links.
   Kinder stapeln ab Block-Oberkante (ohne Kopf-Versatz)     */
void schleife_nachbeding_zeichnen(strukturfeld *s, int idx)
{
    int x_l, x_r, y_t, y_f, y_b;

    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    x_r = (*s)[idx].xrechts;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;
    y_b = (*s)[idx].yoben;
    y_f = y_b - ZEILE_H;              /* Oberkante Fuss        */

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    /* Aussenrechteck + Fuss-Trennlinie                       */
    {
        SDL_Rect r = { x_l, y_t, x_r - x_l, y_b - y_t };
        SDL_RenderDrawRect(renderer, &r);
    }
    //SDL_RenderDrawLine(renderer, x_l, y_f, x_r, y_f);

    /* KEINE Diagonale (Dieter 11.10.)                         */

    /* Nummer links im Fuss                                     */
    RenderText((*s)[idx].nr, x_l + 3, y_f + 3, BLACK, font);

    /* Bedingung im Fussstreifen                                */
    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text, x_l + 40, y_f + 8, BLACK, font);
    }
}

/* ---------- Wiederholung ohne Bedingung (art 11) -----------
   Kopf OBEN mit Text (z.B. Zaehlanweisung) + FUSS UNTEN
   (Dieter 11.10.): der Block umfasst das Kind oben, links
   und unten - es 'schwebt' mit dem -50-Einzug am rechten
   Rand. Grundhoehe = 2*ZEILE_H (Kopf + Fuss) steht in
   hoehe_berechnen, damit auch der Rahmen stimmt           */
void wiederholung_zeichnen(strukturfeld *s, int idx)
{
    int x_l, x_r, y_t, y_b;

    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    x_r = (*s)[idx].xrechts;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;   /* echte Blockgeometrie! */
    y_b = (*s)[idx].yoben;                       /* (KEIN +ZEILE_H mehr -
                                                   die Extra-Zeile steht
                                                   jetzt in hoehe)      */
   // y_h = y_t + ZEILE_H;              /* Unterkante Kopf       */
   // y_f = y_b - ZEILE_H;              /* Oberkante Fuss        */

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    {
        SDL_Rect r = { x_l, y_t, x_r - x_l, y_b - y_t };
        SDL_RenderDrawRect(renderer, &r);
    }

    /* Fuss-Trennlinie unten (Kopf-Trennlinie uebernimmt das
       Kind-Rechteck an y_h)                                  */
    //SDL_RenderDrawLine(renderer, x_l, y_f, x_r, y_f);

    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);
    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text, x_l + 40, y_t + 8, BLACK, font);
    }
}

void verarbeitung_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect r;
    //SDL_Color weiss = { 255, 255, 255, 255 };
    /* idx kommt jetzt als PARAMETER - kein globales lfd_nr mehr! */
    /* Position und Groesse des Rechtecks aus den Felddaten,
       wie im Pascal-Original: xrechts/yoben sind die
       rechte untere Ecke, breite/hoehe die Ausdehnung        */
    r.x = (*s)[idx].xrechts - (*s)[idx].breite;
    r.y = (*s)[idx].yoben   - (*s)[idx].hoehe;
    r.w = (*s)[idx].breite;
    r.h = (*s)[idx].hoehe;

#ifdef DEBUG
	printf("idx=%d art=%d x=%d y=%d w=%d h=%d\n",
       idx, (*s)[idx].art,
       r.x, r.y, r.w, r.h);
#endif

    /* --- Rechteck zeichnen (SCHWARZ - Hintergrund ist weiss!) --- */
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &r);

    /* --- Nummer links oben schreiben --- */
    RenderText((*s)[idx].nr,
               r.x + 3,
               r.y + 3,
               BLACK, font);

    /* --- Text schreiben (leerer Text -> TTF-Fehler abfangen) --- */
    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text,
                   r.x + 40,
                   r.y + (r.h - text_groesse) / 2,   /* vertikal zentriert */
                   BLACK, font);
    }
    /* KEIN SDL_RenderPresent hier! Bei Present in der Schleife
       wechselt der Double-Buffer pro Element -> nur jedes
       zweite Rechteck ist sichtbar (2,4,6 fehlen!).          */
}

/* ---------- Einfache Alternative (art 5) ----------
   Nassi-Shneiderman-Entscheidung: Kopfteildreieck (Bedingung),
   darunter zwei Zweige (ja links / nein rechts), getrennt durch
   senkrechte Linie. Gesamt hoehe = 3*ZEILE_H:
   Kopf ZEILE_H + Zweige 2*ZEILE_H.                           */
void einf_alternative_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect r;
    int x_l, x_r, x_m;          /* links / rechts / Mitte       */
    int y_t, y_h;               /* Element-Oberkante / Kopfende */

    r.x = (*s)[idx].xrechts - (*s)[idx].breite;
    r.y = (*s)[idx].yoben   - (*s)[idx].hoehe;
    r.w = (*s)[idx].breite;
    r.h = (*s)[idx].hoehe;

    x_l = r.x;
    x_r = r.x + r.w;
    x_m = x_l + r.w / 2;
    y_t = r.y;
    y_h = r.y + ZEILE_H;        /* Unterkante des Kopfteils     */

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    /* Aussenrechteck des gesamten Blocks                       */
    SDL_RenderDrawRect(renderer, &r);

    /* Kopfdreieck: \/ - Diagonalen von den OBEREN Ecken zur
       Spitze UNTEN in der Mitte (klassische NS-Entscheidung)     */
    SDL_RenderDrawLine(renderer, x_l, y_t, x_m, y_h);
    SDL_RenderDrawLine(renderer, x_r, y_t, x_m, y_h);

    /* Kopf von den Zweigen trennen                              */
    SDL_RenderDrawLine(renderer, x_l, y_h, x_r, y_h);

    /* Senkrechte Trennlinie zwischen den Zweigen                */
    SDL_RenderDrawLine(renderer, x_m, y_h, x_m, r.y + r.h);

    /* Element-Nr oben links                                     */
    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);
    /* Bedingung OBEN im Kopfteil, HORIZONTAL ZENTRIERT ueber
       der Dreiecksspitze (echte Textbreite messen, damit lange
       Bedingungen nicht ueber den Rand ragen oder uebereinander
       landen)                                                   */
    if ((*s)[idx].text[0] != '\0') {
        int tw = 0, th = 0;
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        if (tw > r.w - 20) tw = r.w - 20;    /* notfalls clippen    */
        RenderText((*s)[idx].text, x_m - tw / 2, y_t + 4, BLACK, font);
    }

    /* JA / NEIN in den Ecken des Kopfdreiecks - wie im Original:
       die Dreiecksecken links und rechts der unteren Spitze
       markieren die zwei Zweige                               */
    RenderText("ja",   x_l + 10,      y_h - 24, BLACK, font);
    RenderText("nein", x_r - 45,      y_h - 24, BLACK, font);

    /* Zweige sind zunaechst LEER - das Fuellen mit Verarbeitungen
       (Schachtelungstabelle) kommt in einem spaeteren Schritt   */
}

/* ---------- Strich (art 12) - Fall-Beschriftungsfeld ----------
   SICHTBAR bei mehrf. Alternativen (Dieter 10.10.): Das Feld
   traegt Indexnummer (oben links) und Falltext (zentriert),
   seine zwei senkrechten Seitenlinien trennen die Faelle -
   aber NUR im Band des Strichs (halb so hoch wie der Block
   bei 2 Zeilen), nicht nach unten in den Inhalt.
   Bei art 4/5 sind die Striche unsichtbare Anker (hoehe 0,
   Hinterzimmer-Nummern) - hier faellt das Zeichnen leer.    */
void strich_zeichnen(strukturfeld *s, int idx)
{
    int x_l, y_t;
    int tw = 0, th = 0;

    if ((*s)[idx].hoehe == 0) return;   /* unsichtbarer Anker */

    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;

    /* KEINE vertikalen Seitenlinien mehr (Dieter 10.10.):
       Diagonalen des Kopfs trennen die Faelle, nicht Striche.
       Das Feld zeigt nur seine Indexnummer und den Text     */
	SDL_RenderDrawLine(renderer, x_l, y_t, x_l, y_t + ZEILE_H );
	
    /* Indexnummer oben links                                   */
    RenderText((*s)[idx].nr, x_l + 3, y_t + 3, BLACK, font);

    /* Falltext horizontal UND vertikal zentriert               */
    if ((*s)[idx].text[0] != '\0') {
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        RenderText((*s)[idx].text,
                   x_l + ((*s)[idx].breite - tw) / 2,
                   y_t + ((*s)[idx].hoehe - th) / 2,
                   BLACK, font);
    }
}

/* ---------- Unterprogramm (art 3) - wie Pascal-Original ----------
   aeusseres Rechteck + innen ein zweites (doppelrahmen-Effekt)   */
void unterprogramm_zeichnen(strukturfeld *s, int idx)
{
    SDL_Rect aussen, innen;

    /* aeusseres Rechteck */
    aussen.x = (*s)[idx].xrechts - (*s)[idx].breite;
    aussen.y = (*s)[idx].yoben   - (*s)[idx].hoehe;
    aussen.w = (*s)[idx].breite;
    aussen.h = (*s)[idx].hoehe;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDrawRect(renderer, &aussen);

    /* Nummer: etwas mehr Abstand vom Rand (Dieter 13.10.)    */
    RenderText((*s)[idx].nr, aussen.x + 4, aussen.y + 4, BLACK, font);

    /* inneres Rechteck: NUR HORIZONTAL versetzt (+10 links und
       rechts), vertikal AUF den Aussenkanten (Dieter 13.10.:
       obere/untere Innenlinie liegt exakt auf der Aussenlinie
       und ist unsichtbar - sichtbar bleiben nur die zwei
       senkrechten Linien im Abstand 10)                     */
    innen.x = aussen.x + 20;
    innen.y = aussen.y;
    innen.w = aussen.w - 40;
    innen.h = aussen.h;
    SDL_RenderDrawRect(renderer, &innen);

    if ((*s)[idx].text[0] != '\0') {
        RenderText((*s)[idx].text, innen.x + 20, innen.y + 4,
                   BLACK, font);
    }
}
/* ---------- MONITOR (Debug, Konsole) - Dieter 18.10. verfeinert:
   KOMPAKT: nur belegte Zellen, Nullen unterdrueckt.
   Struktur der Ausgabe je Ebene:
     Kopf: '== Tiefe t: Wurzel w (art a) ==' - nur wenn Ebene belegt
     Pro Reihe b (nur wenn Reihe belegt): 'R b: spalte=z, ...'
   Nach der Tabelle die Elementliste wie bisher.
   Bedienung: Pfeil hoch/runter = Ebene wechseln, UNDO(ESC) =
   Tabellen-Modus verlassen, dann Elementliste + wahl()          */
void monitor(strukturfeld *s, schachtelungstype *r)
{
    int choice, tiefe;
    int ser_l, par_l;      /* LOKALE Schleifenvariablen - die globalen
                              ser/par (Einfuegeposition) NICHT zerstoeren! */

    printf("\n=== MONITOR ===\n");

    do {
        /* --- Kopfzeile der Ebene --------------------------------- */
        if ((*r)[akt_tiefe][0][0] != 0) {
            printf("\n== Tiefe %d: Wurzel %d (art %d) ==\n",
                   akt_tiefe,
                   (*r)[akt_tiefe][0][0],
                   (*s)[abs((*r)[akt_tiefe][0][0])].art);
        } else {
            printf("\n== Tiefe %d: (leer) ==\n", akt_tiefe);
        }

        /* --- KOMPAKTE Tabelle: nur belegte Reihen/Spalten -------- */
        {
            int reihe_belegt;
            for (ser_l = 0; ser_l <= MAX_SER; ser_l++) {
                reihe_belegt = 0;
                for (par_l = 0; par_l <= 10; par_l++) {
                    if ((*r)[akt_tiefe][ser_l][par_l] != 0) {
                        reihe_belegt = 1;
                        break;
                    }
                }
                if (!reihe_belegt) continue;   /* leere Reihe: weg */

                printf("R%-2d:", ser_l);
                for (par_l = 1; par_l <= 10; par_l++) {
                    int wert = (*r)[akt_tiefe][ser_l][par_l];
                    if (wert != 0) {            /* Nullen unterdruecken */
                        printf(" %d=%d", par_l, wert);
                    }
                }
                printf("\n");
            }
        }

        printf("\n(Pfeil hoch/runter: Ebene, ESC: weiter zur Elementliste)\n");
        choice = wahl();

        if (choice == 72 && akt_tiefe < MAX_TIEFE) akt_tiefe = akt_tiefe + 1;
        if (choice == 80 && akt_tiefe > 0)        akt_tiefe = akt_tiefe - 1;

        printf("\033[2J\033[H");          /* ANSI: Konsole loeschen */
    } while (choice != 97);               /* UNDO = ESC */

    /* --- Elementliste ------------------------------------------- */
    printf("\nElemente (lfd_nr, art, breite, hoehe, xrechts, yoben, Tiefe):\n");
    for (ser_l = 0; ser_l <= last_nr; ser_l++) {
        if ((*s)[ser_l].art == 0) continue;     /* unbenutzt: weg */
        tiefe = get_tiefe(ser_l, r);
        printf("  %2d: art=%2d  b=%4d h=%4d x=%4d y=%4d  T=%d  '%s'\n",
               ser_l,
               (*s)[ser_l].art,
               (*s)[ser_l].breite,
               (*s)[ser_l].hoehe,
               (*s)[ser_l].xrechts,
               (*s)[ser_l].yoben,
               tiefe,
               (*s)[ser_l].text);
    }
    printf("\nlast_nr=%d last_tiefe=%d akt_tiefe=%d y_offset=%d\n",
           last_nr, last_tiefe, akt_tiefe, y_offset);
    printf("Taste druecken...\n");
    wahl();
}

int get_tiefe(int nr, schachtelungstype *r)
{
    int a;
    int tiefe = 0;

    for (a = 1; a <= last_tiefe; a++) {
        if ((*r)[a][0][0] == nr) {
            tiefe = a;              /* wie im Original: letzter Treffer zaehlt */
        }
    }
    return tiefe;
}
int feld_am_punkt(int x, int y, strukturfeld *s)
{
    int n, best = 0;
    long best_flaeche = 0;
	tap_in_logisch(&x, &y);      /* Fenster -> logisch (14.12.)  */
	
	
    for (n = 1; n <= last_nr; n++) {
        int h = (*s)[n].hoehe;
        long flaeche;

        if ((*s)[n].art == 0)
            continue;
        if ((*s)[n].art == 12 && h == 0)
            continue;               /* unsichtbare Anker: NIEMALS treffbar */
        if (h == 0)
            h = ZEILE_H;            /* Kopf: gezeichnet mit Zeilenhoehe */

        if (x > (*s)[n].xrechts || x <= (*s)[n].xrechts - (*s)[n].breite)
            continue;
        if (y >= (*s)[n].yoben || y < (*s)[n].yoben - h)
            continue;               /* yoben = UNTERKANTE */

        flaeche = (long)(*s)[n].breite * h;
        if (best == 0 || flaeche < best_flaeche) {
            best = n;               /* innerstes (kleinstes) Feld gewinnt */
            best_flaeche = flaeche;
        }
    }
    return best;
}


/* Bild fuer feld_waehlen: Vollbild + Frage (+ getippte Nr) */
static void feld_waehlen_bild(const char *frage, const char *eingabe,
                              strukturfeld *s, schachtelungstype *r)
{   
    ClearDevice(WHITE);
    hidemenue();
    scroll_viewport_setzen();          /* NEU */
    struktogramm_zeichnen(s, r);
    scroll_viewport_zurueck();         /* NEU: Frage/Esc-Button flach */
    dialog_band_zeichnen(55);            /* NEU: Deckel bis y=55   */
    RenderText(frage, 10, 10, BLACK, font);
    tb_reset();
    
	tb_button_box("ESC: Abbruch", 97, 10, WINDOW_HEIGHT - 60, 150, 45);
    if (eingabe[0] != '\0')
        RenderText(eingabe, 10, 60, BLACK, font);   /* getippte Nr zeigen */
 #ifdef DEBUG       
  /* --- DEBUG: Trefferbereiche als rote Rahmen (spaeter RAUS) --- */
    {
        int n;
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        for (n = 1; n <= last_nr; n++) {
            SDL_Rect rc;
            if ((*s)[n].art == 0) continue;
            rc.x = (*s)[n].xrechts - (*s)[n].breite;
            rc.y = (*s)[n].yoben - (*s)[n].hoehe;
            rc.w = (*s)[n].breite;
            rc.h = (*s)[n].hoehe > 0 ? (*s)[n].hoehe : ZEILE_H;
            SDL_RenderDrawRect(renderer, &rc);
        }
    }  
 #endif   
    
    SDL_RenderPresent(renderer);
}

/* Feld-Auswahl per Tipp (oder getippte Nr + RETURN als PC-Fallback).
   Liefert die Feld-Nr (>=1) oder -1 bei ESC.                */
int feld_waehlen(const char *frage, strukturfeld *s, schachtelungstype *r, int nur_oeffnen)
{
    SDL_Event e;
    char eingabe[8] = "";                   /* getippte Nummer           */
    int nr = 0, len = 0;
	
    feld_waehlen_bild(frage, eingabe, s, r);

    while (nr == 0) {
        if (SDL_WaitEvent(&e) == 0) return -1;


        if (e.type == SDL_MOUSEBUTTONDOWN &&
            e.button.button == SDL_BUTTON_LEFT) {
			int code = tb_hit(e.button.x, e.button.y);
			if (code == 97) {
				tb_reset();
			return -1;
			}
			SDL_StartTextInput();   /* Tastatur wieder oeffnen */
            nr = feld_am_punkt(e.button.x, e.button.y, s);
            int art_getippt = (*s)[nr].art;


            if (nur_oeffnen && 
				(art_getippt == 4 || art_getippt == 5 ||
                art_getippt == 6 || art_getippt == 7)) {
                nr = 0;               /* Kopf ist KEIN gueltiges Ziel! */
                feld_waehlen_bild("Diese Struktur ist nicht oeffnungsfaehig - bitte Verarbeitung antippen!",
                                  eingabe, s, r);
                continue;              /* jetzt echt: weiterwarten     */
            }

            if (nr == 0) {
                /* danebengegriffen: kurz melden, weiter warten */
                feld_waehlen_bild("Kein Feld getroffen - bitte Feld antippen!",
                                  eingabe, s, r);
            }
            
            tap_dups_loeschen();
        }
        else if (e.type == SDL_KEYDOWN) {
            SDL_Keycode k = e.key.keysym.sym;
            if (k == SDLK_ESCAPE) {
                
                return -1;
            }
            else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                nr = atoi(eingabe);
                
                if (nr < 1 || nr > MAX_STRUKTUR || (*s)[nr].art == 0) {
                    nr = 0;                 /* ungueltig: weiterwarten */
                    eingabe[0] = '\0'; len = 0;
                    feld_waehlen_bild("Nummer ungueltig - Feld antippen oder Nr. tippen!",
                                      eingabe, s, r);
                }
            }
            else if (k >= SDLK_0 && k <= SDLK_9 && len < 5 && !e.key.repeat) {
                eingabe[len++] = (char)k;
                eingabe[len] = '\0';
                feld_waehlen_bild(frage, eingabe, s, r);
            }
        }
        else if (e.type == SDL_WINDOWEVENT
                 && (e.window.event == SDL_WINDOWEVENT_RESTORED
                  || e.window.event == SDL_WINDOWEVENT_EXPOSED)) {
            feld_waehlen_bild(frage, eingabe, s, r);   /* Lebenszyklus */
        }
    }
    tap_dups_loeschen();
    return nr;
}


/* ---------- Alternativen (F4) - Ablauf wie Pascal-Original ----------
   1. Untermenue alternative_info: F1=bedingte Verarb, F2=einf. Alt,
      F3=mehrf. Alt  -> Taste holen
   2. 'Welche einfache Verarbeitung oeffnen?' -> vorhandene einfache
      Struktur (art 2/3/8) wird zu einem Block GEOEFFNET
   3. Tabelleneintrag NEGATIV: r[akt_tiefe][ser][par] = -lfd_nr
   4. art 4 (staemme=1), art 5 (staemme=2), art 6 (staemme fragen)
   5. Neue Tiefe: akt_tiefe+1, tiefe_verschieben, null_feld
   6. Pro Zweig: Strich-Element (art 12) + UP-Rumpf (art 3)       */
void alternativen_eingeben(strukturfeld *s, schachtelungstype *r, int oef) {
    char puffer[STR79_LENGTH];
    int  staemme, x, nr;
    (void)oef;
    
	alternativen_info();
    SDL_RenderPresent(renderer);
    choice = wahl();                     /* F1 / F2 / F3              */
    tb_reset();                          /* Untermenue-Boxen deaktivieren */

    /* --- MEHRFACHE ALTERNATIVE: Anzahl ERST fragen, BEVOR das
           Element zum Block wird! (Dieter 10.10.: waehrend des
           Dialogs zeichnet der Redraw sonst schon einen 2-Fall-
           Block mit Strichen - staemme war noch nicht bekannt) */
    staemme = 0;
    if (choice == 3) {
		
        hidemenue();
        if (dialog_einlesen("Wieviele alternative Faelle? (max. 10)",
                            puffer, STR79_LENGTH, 1, s, r) != 0) {
            return;                      /* ESC = Abbruch           */
        }
        
        staemme = atoi(puffer);
        if (staemme < 2) staemme = 2;
        if (staemme > 10) staemme = 10;
    }

    /* --- Welche einfache Verarbeitung oeffnen? ------------------ */
    hidemenue();
    lfd_nr = feld_waehlen("Alternativen: Welche einfache Verarbeitung oeffnen - Feld antippen!", s, r, 1);
 
 
    
    if (lfd_nr < 0) return;
    

    if (last_tiefe < MAX_TIEFE) {
        last_tiefe = last_tiefe + 1;
    }

    if (!oeffnen_moeglich(lfd_nr, s, r)) {
        //meldung_warten("Oeffnen nicht moeglich!   Taste druecken!");
        meldung_warten("Oeffnen nicht moeglich - Struktur gehoert zu einem anderen Block!");
        return;
    }

    /* Tabelleneintrag NEGATIV = Blockverweis                    */
    (*r)[akt_tiefe][ser][par] = -lfd_nr;

    switch (choice) {
        case 1: (*s)[lfd_nr].art = 4; staemme = 1; break;  /* bed.Verarb. */
        case 2: (*s)[lfd_nr].art = 5; staemme = 2; break;  /* einf. Alt.  */
        case 3: (*s)[lfd_nr].art = 6;                      /* mehrf. Alt. */
            /* staemme wurde OBEN abgefragt, bevor der Block
               entstand - hier nur noch uebernehmen             */
            break;
        default: return;
    }

    /* --- Neue Tiefenebene anlegen ------------------------------- */
    akt_tiefe = akt_tiefe + 1;
    if (akt_tiefe < last_tiefe) {
        tiefe_verschieben(r);
    }
    null_feld(akt_tiefe, r);

    (*r)[akt_tiefe][0][0] = lfd_nr;      /* Wurzel der neuen Ebene   */

    /* --- Pro Zweig: Strich (art 12) + Verarbeitung (art 2) ------
       art 6 (mehrf. Alternative): Striche SICHTBARE, normal
       nummerierte Beschriftungsfelder (Dieter 10.10.: jeder
       Falltext braucht eine Indexnummer, mit F1 aenderbar).
       Sie bilden den Fall-Band unter dem Kopf; ihre Seiten-
       linien sind die Fall-Trenner.
       art 4/5: Striche bleiben UNSICHTBARE Anker mit hoehe 0
       und Hinterzimmer-Nummern (MAX_STRUKTUR abwaerts)        */
    lfd_nr = last_nr + 1;
    (*r)[akt_tiefe][1][0] = staemme;
    {
        int sichtbar = ((*s)[(*r)[akt_tiefe][0][0]].art == 6);

        for (x = 1; x <= staemme; x++) {
            /* Reihenzaehler der Spalte: 2 (Strich + Verarb.)   */
            (*r)[akt_tiefe][0][x] = 2;

            if (sichtbar) {
                /* Strich = Fall-Beschriftungsfeld, normale
                   lueckenlose Nummer, volle Zeile hoech          */
                nr = lfd_nr - 1 + x;
                (*r)[akt_tiefe][1][x] = nr;
                (*s)[nr].art = 12;
                (*s)[nr].hoehe = ZEILE_H;
                sprintf((*s)[nr].nr, "%d", nr);
                sprintf((*s)[nr].text, "Fall %d", x);

                /* Verarbeitung dahinter                        */
                nr = lfd_nr - 1 + x + staemme;
                (*r)[akt_tiefe][2][x] = nr;
                (*s)[nr].art = 2;
                (*s)[nr].hoehe = ZEILE_H;
                sprintf((*s)[nr].nr, "%d", nr);
            } else {
                static int strich_next = MAX_STRUKTUR;

                /* unsichtbarer Anker, hoehe 0                  */
                nr = strich_next--;
                (*r)[akt_tiefe][1][x] = nr;
                (*s)[nr].art = 12;
                (*s)[nr].hoehe = 0;
                sprintf((*s)[nr].nr, "%d", nr);

                /* Verarbeitung lueckenlos                      */
                nr = lfd_nr - 1 + x;
                (*r)[akt_tiefe][2][x] = nr;
                (*s)[nr].art = 2;
                (*s)[nr].hoehe = ZEILE_H;
                sprintf((*s)[nr].nr, "%d", nr);
            }
        }
        last_nr = last_nr + staemme
                         + (sichtbar ? staemme : 0);
    }

    /* --- JA/NEIN-Beschriftung wie im Original ------------------- */
    {
        int wurzel = (*r)[akt_tiefe][0][0];
        if ((*s)[wurzel].art == 4) {          /* bedingte Verarbeitung */
            strcpy((*s)[(*r)[akt_tiefe][1][1]].text, "JA");
        }
        if ((*s)[wurzel].art == 5) {           /* einfache Alternative  */
            strcpy((*s)[(*r)[akt_tiefe][1][1]].text, "JA");
            strcpy((*s)[(*r)[akt_tiefe][1][2]].text, "NEIN");
        }
    }
    {
}
    
}

/* ---------- Parallelverarbeitung (F5) - 1:1 Pascal-Original ---
   art 7: Block oeffnen, Kinder = parallele Staemme direkt auf
   Reihe 1 (KEINE Strich-Anker!). Anzahl VOR dem Oeffnen fragen
   (gleiche Lehre wie art 6: sonst zeichnet der Redraw waehrend
   des Dialogs einen vorzeitigen Block)                        */
void Parallelverarb_eingeben(strukturfeld *s, schachtelungstype *r, int oef) {
    char puffer[STR79_LENGTH];
    int  staemme, x, nr;
	(void)oef;
	
    /* --- Anzahl paralleler Staemme ERST fragen (max. 10) ------ */
    hidemenue();
    if (dialog_einlesen("Wieviele parallele Staemme? (maximal 10)",
                        puffer, STR79_LENGTH, 1, s, r) != 0) {
        return;                          /* ESC = Abbruch         */
    }
    staemme = atoi(puffer);
    if (staemme < 2) staemme = 2;
    if (staemme > 10) staemme = 10;

    /* --- Welche einfache Verarbeitung oeffnen? --------------- */
    hidemenue();
    lfd_nr = feld_waehlen("Parallelverarbeitung: Welche einfache Verarbeitung oeffnen - Feld antippen!", s, r, 1);
    
    if (lfd_nr < 0) return;
   // lfd_nr = atoi(puffer);

    if (last_tiefe < MAX_TIEFE) {
        last_tiefe = last_tiefe + 1;
    }

	if (!oeffnen_moeglich(lfd_nr, s, r)) {
		/* bisher: stummer Rücksprung */
		meldung_warten("Oeffnen nicht moeglich - Struktur gehoert zu einem anderen Block!");
    return;   /* bzw. der bestehende Rücksprung */
	}

    /* Tabelleneintrag NEGATIV = Blockverweis                    */
    (*r)[akt_tiefe][ser][par] = -lfd_nr;
    (*s)[lfd_nr].art = 7;

    /* --- Neue Tiefenebene --------------------------------------- */
    akt_tiefe = akt_tiefe + 1;
    if (akt_tiefe < last_tiefe) {
        tiefe_verschieben(r);
    }
    null_feld(akt_tiefe, r);
    (*r)[akt_tiefe][0][0] = lfd_nr;      /* Wurzel                */

    /* --- Staemme: Kinder DIREKT auf Reihe 1, je Spalte eine
           Reihe hoch (Original: [0][x]=1), LUECKENLOS nummeriert.
           Die Spalten nebeneinander ergeben die vertikalen
           Trennlinien - jedes Kind zeichnet seinen eigenen Rand */
    lfd_nr = last_nr + 1;
    (*r)[akt_tiefe][1][0] = staemme;
    for (x = 1; x <= staemme; x++) {
        nr = lfd_nr - 1 + x;
        (*r)[akt_tiefe][1][x] = nr;
        (*r)[akt_tiefe][0][x] = 1;       /* eine Reihe je Spalte  */
        (*s)[nr].art = 2;
        (*s)[nr].hoehe = ZEILE_H;
        sprintf((*s)[nr].nr, "%d", nr);
    }
    last_nr = last_nr + staemme;
}

void schleife_eingeben(strukturfeld *s, schachtelungstype *r, int oef) {
    
    int  nr;
    (void)oef;
    
	schleife_info();                     /* zeichnet UND setzt bildschirm=4 */
    
    SDL_RenderPresent(renderer);
    choice = wahl();                     /* F1 / F2 / F3          */
    tb_reset();                          /* Untermenue-Boxen deaktivieren */
    if (choice < 1 || choice > 3) return;
 
    /* --- Welche Verarbeitung oeffnen / Schleife aendern? ------ */
	/* NEU: */
    hidemenue();
    nr = feld_waehlen("Schleife: Welche Verarbeitung oeffnen oder Schleife aendern - Feld antippen!", s, r, 1);
    
    
    if (nr < 0) return;                     /* ESC-Abbruch */
 
    lfd_nr = nr;
     

    /* --- Fall B: bereits Schleife -> nur Typ umschalten.
           NUR wenn sie zur LINEAREN KETTE gehoert (Verweis -nr
           auf Tiefe 0)! Block-Kinder sind unantastbar.        */
           
    if ((*s)[nr].art == 9 || (*s)[nr].art == 10 || (*s)[nr].art == 11) {
        int gefunden = 0, t, a, b;
        for (t = 0; t <= last_tiefe && !gefunden; t++) {
            for (a = 1; a <= MAX_SER && !gefunden; a++) {
                for (b = 1; b <= 10; b++) {
                    if ((*r)[t][a][b] == -nr) {
                        gefunden = 1;
                        break;
                    }
                }
            }
        }
        if (!gefunden) {
            /* Notbremse: art 9/10/11 ohne Blockverweis waere ein
               Tabellenfehler - nicht umschalten, sondern melden */
            meldung_warten("Schleife ohne Blockverweis (interner Fehler)!");
            return;
        }
        switch (choice) {
            case 1: (*s)[nr].art = 9;  break;
            case 2: (*s)[nr].art = 10; break;
            case 3: (*s)[nr].art = 11; break;
        }
        return;
    }


	
    if (last_tiefe < MAX_TIEFE) {
        last_tiefe = last_tiefe + 1;
    }




    /* --- Fall A: einfache Verarbeitung oeffnen -> neue Schleife */
   
    if (oeffnen_moeglich(lfd_nr, s, r)) {
        (*r)[akt_tiefe][ser][par] = -lfd_nr;    /* Blockverweis   */

        switch (choice) {
            case 1: (*s)[lfd_nr].art = 9;  break;   /* vorbedingt  */
            case 2: (*s)[lfd_nr].art = 10; break;   /* nachbedingt */
            case 3: (*s)[lfd_nr].art = 11; break;   /* Wiederholung*/
        }

        /* Neue Tiefenebene mit EINEM Rumpf-Kind (wie Original:
           keine Striche, Kind direkt auf Reihe 1)            */
        akt_tiefe = akt_tiefe + 1;
        if (akt_tiefe < last_tiefe) {
            tiefe_verschieben(r);
        }
        null_feld(akt_tiefe, r);
        (*r)[akt_tiefe][0][0] = lfd_nr;          /* Wurzel        */
        (*r)[akt_tiefe][1][0] = 1;               /* ein Stamm     */
        (*r)[akt_tiefe][0][1] = 1;               /* eine Reihe    */

        /* Rumpf: einfache Verarbeitung, LUECKENLOS nummeriert   */
        nr = last_nr + 1;
        (*r)[akt_tiefe][1][1] = nr;
        (*s)[nr].art = 2;
        (*s)[nr].hoehe = ZEILE_H;
        sprintf((*s)[nr].nr, "%d", nr);
        last_nr = last_nr + 1;
        return;
    }

    /* --- weder-noch: Kopf im fremden Block, UP, voller Platz ... */
    meldung_warten("Oeffnen nicht moeglich - Struktur gehoert zu einem anderen Block!");       
}

void up_v_tausch(strukturfeld *s, schachtelungstype *r, int oef) {
    
    int  nummer;
	(void)oef;
    (void)r;                    /* Tabelle wird nicht gebraucht */

    /* UP <--> V: Welche Nummer? (1:1 Pascal-Original)          
    hidemenue();
    if (dialog_einlesen("UP <--> V:   Welche Nummer?",
                        puffer, STR79_LENGTH, 1, s, r) != 0) {
        return;                          
    }
    nummer = atoi(puffer);
    */
    hidemenue();
    nummer = feld_waehlen("Einfache Verarbeitung <--> Unterprogramm - Feld antippen!", s, r, 0);
    if (nummer < 0) return;                     /* ESC-Abbruch */
    

    /* Nur einfache Verarbeitung (2) und Unterprogramm (3)
       sind tauschbar. Bloecke, Striche, Wurzel: nicht moeglich  */
    if (nummer < 1 || nummer > MAX_STRUKTUR ||
        ((*s)[nummer].art != 2 && (*s)[nummer].art != 3)) {
        meldung_warten("Nicht moeglich!   Taste druecken!");
        return;
    }
    
    
    

    /* Umschalten - Nummer, Text und Geometrie bleiben, nur
       die Rahmenoptik aendert sich (einfach <-> Doppelrahmen)  */
    if ((*s)[nummer].art == 2) {
        (*s)[nummer].art = 3;             /* V -> UP              */
    } else {
        (*s)[nummer].art = 2;             /* UP -> V              */
    }
}

/* nummern_kompaktieren (Dieter 11.10.): Nach dem Loeschen ruecken
   alle folgenden Verarbeitungen ZURUECK - keine Nummern-Luecken!
   1. s-Array dicht packen (art 0/13 faellt raus), Map alt->neu
   2. Schachtelungstabelle auf neue Nummern umgebogen
   3. nr-Strings neu beschriften, last_nr korrigieren
   Strich-Anker im 'Hinterzimmer' (> last_nr) bleiben unberuehrt  */
void nummern_kompaktieren(strukturfeld *s, schachtelungstype *r)
{
    static int map[MAX_STRUKTUR + 1];
    int altes_last = last_nr;
    int von, nach, a, b, c, v, av, neu, neg;

    if (last_nr <= 0) return;

    nach = 1;
    for (von = 1; von <= last_nr; von++) {
        if ((*s)[von].art == 0 || (*s)[von].art == 13) {
            map[von] = 0;               /* faellt raus             */
            continue;
        }
        map[von] = nach;
        if (nach != von) {
            (*s)[nach] = (*s)[von];     /* zurueckruecken         */
        }
        nach++;
    }
    last_nr = nach - 1;

    /* Uberzaehlige Kopien am oberen Rand des Bereichs loeschen  */
    for (von = last_nr + 1; von <= altes_last; von++) {
        if ((*s)[von].art != 12) {      /* Anker im Hinterzimmer
                                           unberuehrt lassen!     */
            (*s)[von].art = 0;
            (*s)[von].text[0] = '\0';
            (*s)[von].hoehe = 0;
        }
    }

    /* Schachtelungstabelle remappen                               */
    for (c = 0; c <= MAX_TIEFE; c++) {
        for (a = 0; a <= MAX_SER; a++) {
            for (b = 0; b <= 10; b++) {
                v = (*r)[c][a][b];
                if (v == 0) continue;
                neg = (v < 0);
                av = abs(v);
                if (av > altes_last) continue;   /* Anker-Nummern  */
                neu = map[av];
                (*r)[c][a][b] = (neu == 0) ? 0 : (neg ? -neu : neu);
            }
        }
    }

    /* Nr-Strings der sichtbaren Elemente neu beschriften         */
    for (von = 1; von <= last_nr; von++) {
        sprintf((*s)[von].nr, "%d", von);
    }
}

/* block_freigeben (Dieter 11.10., Testfall 6): REKURSIV den
   kompletten Block-Baum aufloesen. Ein Kind im Zweig kann selbst
   wieder ein Block sein (negativer Tabellenverweis) - dann muss
   auch DESSEN Ebene samt Kindern freigegeben werden, sonst bleibt
   ein Waisen-Kindblock mit veralteter Geometrie uebrig.        */
void block_freigeben(strukturfeld *s, schachtelungstype *r, int tiefe)
{
    int a, b, kind;

    for (a = 1; a <= MAX_SER; a++) {
        for (b = 1; b <= 10; b++) {
            kind = (*r)[tiefe][a][b];
            if (kind < 0) {             /* innerer Block: Rekursion */
                block_freigeben(s, r, get_tiefe(abs(kind), r));
            }
            if (kind != 0) {
                kind = abs(kind);
                (*s)[kind].art = 0;
                (*s)[kind].hoehe = 0;
                (*s)[kind].text[0] = '\0';
            }
        }
    }
    null_feld(tiefe, r);
}

/* ebenen_kompaktieren: Luecken im Tiefen-Stack schliessen.
   Nach dem Loeschen eines (verschachtelten) Blocks bleiben leere
   Ebenen zurueck - die darueberliegenden ruecken dicht.        */
void ebenen_kompaktieren(schachtelungstype *r)
{
    int von, nach, y, x;

    nach = 1;
    for (von = 1; von <= MAX_TIEFE; von++) {
        if ((*r)[von][0][0] == 0) continue;    /* leere Ebene     */
        if (nach != von) {
            for (y = 0; y <= MAX_SER; y++) {
                for (x = 0; x <= 10; x++) {
                    (*r)[nach][y][x] = (*r)[von][y][x];
                }
            }
            null_feld(von, r);
        }
        nach++;
    }
    for (von = nach; von <= MAX_TIEFE; von++) {
        null_feld(von, r);
    }
    last_tiefe = nach - 1;
}

void loeschen(strukturfeld *s, schachtelungstype *r, int oef) {
    
    int nummer;
    int a, b;
	(void)oef;
	
    hidemenue();
    nummer = feld_waehlen("Welche Struktur soll gelöscht werden - Feld antippen!", s, r, 0);
    if (nummer < 0) return;

    
	lfd_nr = nummer;
	
    /* --- Bloecke (art 4/5/6,7,9,10,11): ZURUECKFALLEN auf
           einfache Verarbeitung (Dieter 05.10.)! Die Struktur
           behaelt Nummer + Text, wird aber wieder art 2 mit
           ZEILE_H. Alle Kinder der Block-Ebene werden frei-
           gegeben, die Tiefenebene rueckt auf den Vorgaenger   */
    if ((*s)[nummer].art == 4 || (*s)[nummer].art == 5 ||
        (*s)[nummer].art == 6 || (*s)[nummer].art == 7 ||
        (*s)[nummer].art == 9 || (*s)[nummer].art == 10 ||
        (*s)[nummer].art == 11) {

        int tiefe_block = -1;
        int a;

        /* Tiefenebene des Blocks suchen (Wurzel-Eintrag)      */
        for (a = 1; a <= MAX_TIEFE; a++) {
            if ((*r)[a][0][0] == nummer) {
                tiefe_block = a;
                break;
            }
        }
        if (tiefe_block == -1) {
        meldung_warten("Block nicht in Tabelle gefunden!   Taste druecken!");
            return;
        }

        /* Kompletten Block-Baum REKURSIV freigeben (Testfall 6:
           Kindbloecke im Zweig haben eigene Ebenen, die muessen
           mit weg - sonst bleiben Waisen mit falscher Geometrie) */
        block_freigeben(s, r, tiefe_block);

        /* NEGATIVEN Blockverweis im Vorgaenger wieder POSITIV
           stellen (Bug 11.10.: das Minus ueberlebte das Auf-
           loesen - die Kette behandelte das Element weiter
           als Block, oeffnen/loeschen ging nicht mehr)         */
        {
            int cc, aa, bb;
            for (cc = 0; cc <= MAX_TIEFE; cc++) {
                for (aa = 0; aa <= MAX_SER; aa++) {
                    for (bb = 0; bb <= 10; bb++) {
                        if ((*r)[cc][aa][bb] == -nummer) {
                            (*r)[cc][aa][bb] = nummer;
                        }
                    }
                }
            }
        }

        /* Tiefen-Ebenen dicht packen: freigewordene Ebenen
           raus, darueberliegende rutschen nach (bei Ver-
           schachtelung koennen MEHRERE Ebenen frei werden)    */
        ebenen_kompaktieren(r);

        /* Block wird wieder einfache Verarbeitung             */
        (*s)[nummer].art = 2;
        (*s)[nummer].hoehe = ZEILE_H;

        /* Freigegebene Kinder schliessen ihre Luecken: alles
           rueckt nach (Dieter 11.10.)                          */
        nummern_kompaktieren(s, r);
        return;                          /* fertig             */
    }

    /* --- PASCAL-SEMANTIK (verarbeitung_loeschen):
           KEIN Array-Shifting, KEINE Neunummerierung! Das Element
           wird nur als 'geloescht' markiert (art 13) und aus der
           Tabelle entfernt (seriell_aufruecken rueckt die
           Spalteneintraege hoch). Nummern bleiben stabil.       */

    /* Tabellenplatz des Elements suchen: einfache Elemente
       art 2/3/8 - aber NUR in der LINEAREN KETTE (Tiefe 0)!
       (Dieter 11.10.: Block-Kinder gehoeren zum Block und
       muessen einzeln UNLOESCHBAR bleiben, solange der Block
       existiert - sie verschwinden nur mit der Block-Loeschung) */
    {
        int gefunden = 0;
        for (a = 1; a <= MAX_SER && !gefunden; a++) {
            for (b = 1; b <= 10; b++) {
                if ((*r)[0][a][b] == nummer
                    && ((*s)[nummer].art == 2 ||
                        (*s)[nummer].art == 3 ||
                        (*s)[nummer].art == 8)) {
                    ser = a;
                    par = b;
                    akt_tiefe = 0;
                    gefunden = 1;
                    break;
                }
            }
        }
        if (!gefunden) {
        meldung_warten("Loeschen nicht moeglich (nur Ketten-Elemente oder Block-Nr.)!   Taste druecken!");
            return;
        }
    }

    /* Element als geloescht markieren (Original: art 13)         */
    (*s)[nummer].art = 13;

    /* Tabelleneintrag entfernen: Spalte rueckt hoch             */
    seriell_aufruecken(r);

    /* Nachruecken: keine Nummern-Luecken (Dieter 11.10.)       */
    nummern_kompaktieren(s, r);
}
/* --- Dateinamen bereinigen (Android 08.11.): Tastaturen liefern
   gern fuehrende/nachfolgende Leerzeichen (Autokorrektur-Commit,
   'Temperatur ') und ganze Leer-Commits. Rueckgabe: 1 = Name gueltig
   und bereinigt, 0 = leer -> Aufrufer muss abweisen.        */
int name_bereinigen(char *puffer)
{
    int a = 0, b;

    /* Laenge in Bytes (UTF-8-sicher: nur ASCII-Leerzeichen trimmen) */
    b = (int)strlen(puffer);

    /* hinten abschneiden: Spaces und Steuerzeichen (Tab etc.) */
    while (b > a && (puffer[b-1] == ' ' || puffer[b-1] == '\t'
                  || puffer[b-1] == '\n' || puffer[b-1] == '\r'))
        puffer[--b] = '\0';

    /* vorne: Anfang schieben, solange Leerzeichen */
    while (puffer[a] == ' ' || puffer[a] == '\t') a++;

    /* in sich zurueckschieben (memmove schliesst '\0' ein) */
    if (a > 0)
        memmove(puffer, puffer + a, strlen(puffer + a) + 1);

    return puffer[0] != '\0';
}
/* ---------- Verzeichnis-Auswahl (11.12.) ------------------- */
/* Zeigt vorhandene .dat-Dateien als tippbare Liste.
   Rueckgabe: 1 = Name gewaehlt (in puffer, OHNE Endung)
              0 = keine Auswahl (Taste gedrueckt, Ordner leer
                  oder nicht lesbar) -> Aufrufer macht den
                  klassischen Namensdialog                       */
static int vergleich_text(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

int verzeichnis_waehlen(const char *titel, strukturfeld *s,
                        schachtelungstype *r,
                        char *puffer, int puffer_groesse)
{
    char namen[40][STR79_LENGTH + 1];
    int  n = 0, i;
    DIR *d;
    struct dirent *e;

#ifdef __ANDROID__
    d = opendir("/storage/emulated/0/Struktogramm");
#else
    d = opendir(".");                 /* PC: Arbeitsverzeichnis */
#endif
    if (!d) return 0;

    while ((e = readdir(d)) != NULL && n < 40) {
        int l = (int)strlen(e->d_name);
        if (l > 4 && strcmp(e->d_name + l - 4, ".dat") == 0) {
            int k = l - 4;            /* Endung abschneiden      */
            if (k >= STR79_LENGTH) k = STR79_LENGTH - 1;
            memcpy(namen[n], e->d_name, k);
            namen[n][k] = '\0';
            n++;
        }
    }
    closedir(d);
    if (n == 0) return 0;            /* nichts da -> Dialog wie gehabt */

    qsort(namen, n, sizeof(namen[0]), vergleich_text);

    {
        int zeige = (n < 14) ? n : 14;   /* TB_MAX=16: nie mehr   */
        int veraendert = 1;              /* anf. zeichnen!        */
        SDL_Event ev;

        while (1) {
            if (veraendert) {
                /* Redraw EXAKT wie dialog_einlesen: komplettes  */
                /* Bild neu, sonst Geister-Reste                  */
                ClearDevice(WHITE);
                hidemenue();
                struktogramm_zeichnen(s, r);
                                /* Karte: weisser Grund hinter der Liste, damit die
                   Namen nicht im Struktogramm untergehen (12.12.) */
                {
                    int karte_w = 0, tw = 0, th = 0;
                    SDL_Rect karte;

                    /* breitester Inhalt: Name, Titel oder der      */
                    /* Tastatur-Button bestimmen die Kartenbreite   */
                    for (i = 0; i < zeige; i++) {
                        TTF_SizeText(font, namen[i], &tw, &th);
                        if (tw > karte_w) karte_w = tw;
                    }
                    TTF_SizeText(font, titel, &tw, &th);
                    if (tw > karte_w) karte_w = tw;
                    TTF_SizeText(font, "Anderen Namen eintippen ...", &tw, &th);
                    if (tw > karte_w) karte_w = tw;
                    karte_w += 40;              /* Luft rechts     */
                    if (karte_w > WINDOW_WIDTH)
                        karte_w = WINDOW_WIDTH; /* Notbremse       */

                    karte.x = 0;  karte.y = 0;
                    karte.w = karte_w;
                    karte.h = WINDOW_HEIGHT - 50;  /* bis ueber den
                        unteren Button, unterhalb der Leiste       */
                    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
                    SDL_RenderFillRect(renderer, &karte);
                    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                    SDL_RenderDrawRect(renderer, &karte);   /* feine Kante */
                }

                RenderText(titel, 10, 10, BLACK, font);
                
                
                
                RenderText(titel, 10, 10, BLACK, font);
                tb_reset();
                for (i = 0; i < zeige; i++)
                    tb_button(namen[i], i + 1, 10, 60 + i * 44);
                if (n > zeige) {
                    char hinweis[80];
                    snprintf(hinweis, sizeof(hinweis),
                             "... und %d weitere", n - zeige);
                    RenderText(hinweis, 10, 60 + zeige * 44,
                               BLACK, font);
                }
                tb_button("Anderen Namen eintippen ...", 98,
                          10, WINDOW_HEIGHT - 100);
               
                           
                SDL_RenderPresent(renderer);
                veraendert = 0;
            }

            if (SDL_WaitEvent(&ev) == 0) return 0;

            if (ev.type == SDL_MOUSEBUTTONDOWN) {
                int b = tb_hit(ev.button.x, ev.button.y);
                if (b >= 1 && b <= zeige) {
                    snprintf(puffer, puffer_groesse, "%s", namen[b - 1]);
                    tb_reset();               /* Geister-Boxen!   */
                    return 1;
                }
                if (b == 98) {                /* zum Namensdialog */
                    tb_reset();
                    return 0;                 /* dialog_einlesen  */
                }                             /* oeffnet die      */
                /* daneben getippt: warten, kein Abbruch         */
            }
            else if (ev.type == SDL_KEYDOWN) {
                tb_reset();
                return 0;                     /* -> Namensdialog  */
            }
            else if (ev.type == SDL_WINDOWEVENT
                     && (ev.window.event == SDL_WINDOWEVENT_RESTORED
                         || ev.window.event == SDL_WINDOWEVENT_EXPOSED)) {
                veraendert = 1;               /* Black-Screen-Falle */
            }
        }
    }
}
/* ==================== SICHERN / LADEN ====================
   Port des Pascal-Originals (SICHERN/laden): Original schrieb
   zwei Dateien (.DAT: Integer-Bloecke mit Tabelle + Geometrie,
   .TXT: Texte). Wir speichern EINE Datei im Textformat mit
   Kennung + Versionsnummer, aber denselben vollstaendigen
   Daten: last_tiefe, root_finder-Tabelle, alle Struktur-
   felddaten (art/hoehe/breite/xrechts/yoben) und alle Texte  */

#define DATEI_KENNUNG   0x53545253   /* 'STRS' = Struktogramm     */
#define DATEI_VERSION   2	/* A4-Ausbau 15.12.: Tabelle bis MAX_SER (21 Reihen) */
void sichern(strukturfeld *s, schachtelungstype *r) {
    char puffer[STR79_LENGTH];
    char dateiname[512];                /* Pfad (32) + Name + Endung */
    FILE *datei;
    int a, j, i;

    hidemenue();
    if (verzeichnis_waehlen("Sichern: Datei antippen - oder Taste fuer Namenseingabe:",
                            s, r, puffer, STR79_LENGTH) == 0) {
        /* Klassischer Pfad wie bisher                            */
        if (dialog_einlesen("Sichern: Name eingeben, ENTER=ok, ESC=Abbruch:",
                            puffer, STR79_LENGTH, 0, s, r) != 0) {
            return;                          /* ESC = Abbruch      */
        }
        if (!name_bereinigen(puffer)) {
            meldung_warten("Kein gueltiger Name!   Taste druecken!");
            return;
        }
        {   /* getippte Endung respektieren (besteht bereits)    */
            int n = (int)strlen(puffer);
            if (n > 4 && strcmp(puffer + n - 4, ".dat") == 0)
                puffer[n - 4] = '\0';
        }
    }
    /* Ab hier: puffer enthaelt immer den Namen OHNE .dat        */


#ifdef __ANDROID__
    android_dateipfad(puffer, ".dat", dateiname, sizeof(dateiname));
#else
    /* Name + Endung .dat (wie Original: Anhaengen automatisch) */
    sprintf(dateiname, "%.79s.dat", puffer);
#endif
    /* Datei schon vorhanden? Dann Rueckfrage wie Original
       (J = ueberschreiben, alles andere bricht ab)            */

    datei = fopen(dateiname, "r");
    if (datei != NULL) {
        int antwort = 0;
        int x = 10, w = 0, h = 0;

        fclose(datei);
        hidemenue();
        tb_reset();
        tb_button("Ja: ueberschreiben", 1, x, 10);
        TTF_SizeText(font, "Ja: ueberschreiben", &w, &h); x += w + 24;
        tb_button("Nein: Abbruch", 2, x, 10);
        RenderText("Datei schon vorhanden!", 10, 40, BLACK, font);
        SDL_RenderPresent(renderer);

        antwort = wahl();
        tb_reset();
        if (antwort != 1) {
            return;                      /* nicht ueberschreiben   */
        }
    }


    datei = fopen(dateiname, "w");
    if (datei == NULL) {
        meldung_warten("Datei kann nicht geschrieben werden!   Taste druecken!");
        return;
    }

/*    {
        char meldung[512];
        snprintf(meldung, sizeof(meldung),
                 "Name='%s' Gesichert: %.62s   Taste druecken!",
                 puffer, dateiname);
        meldung_warten(meldung);
    }
*/
    /* --- Kopf: Kennung + Version ------------------------------ */
    fprintf(datei, "%d %d\n", DATEI_KENNUNG, DATEI_VERSION);

    /* --- last_tiefe ------------------------------------------- */
    fprintf(datei, "%d\n", last_tiefe);

    /* --- root_finder-Tabelle: wie Original alle Ebenen
           komplett (a=0..MAX_TIEFE, j=0..10, i=0..10)           */
    for (a = 0; a <= MAX_TIEFE; a++) {
        for (j = 0; j <= MAX_SER; j++) {
            for (i = 0; i <= 10; i++) {
                fprintf(datei, "%d ", (*r)[a][j][i]);
            }
            fprintf(datei, "\n");
        }
    }
    /* --- Strukturdaten: art/hoehe/breite/xrechts/yoben --------
       Wurzel (i==0): hoehe ist Laufzeit-Schmierwert der Geometrie-
       Berechnung (Anker-Schreiberei ~Zeile 3417), fuer Byteweise
       stabile Dateien konstant 0 schreiben - Feld selbst UNANGETASTET */
    for (i = 0; i <= MAX_STRUKTUR; i++) {
        int h = (i == 0) ? 0 : (*s)[i].hoehe;
        fprintf(datei, "%d %d %d %d %d\n",
                (*s)[i].art,
                h,
                (*s)[i].breite,
                (*s)[i].xrechts,
                (*s)[i].yoben);
    }

    /* --- Texte: je eine Zeile (Text darf leer sein) ---------- */
    for (i = 0; i <= MAX_STRUKTUR; i++) {
        if ((*s)[i].text[0] == '\0') {
            fprintf(datei, "\n");
        } else {
            fprintf(datei, "%s\n", (*s)[i].text);
        }
    }

    fclose(datei);

    /* Erfolgsmeldung MIT Pfad - zeigt genau, was geschrieben wurde */
    {
        char meldung[512];
        snprintf(meldung, sizeof(meldung),
                 "Gesichert: %.62s (%d x %d)   Taste druecken!",
                 dateiname, WINDOW_WIDTH, WINDOW_HEIGHT);
        meldung_warten(meldung);
    }
}


void laden(strukturfeld *s, schachtelungstype *r) {
    char puffer[STR79_LENGTH];
    char dateiname[512];
    FILE *datei;
    int kennung, version, a, j, i, gelesen, wert;

    hidemenue();
    if (verzeichnis_waehlen("Laden: Datei antippen - oder Taste fuer Namenseingabe:",
                            s, r, puffer, STR79_LENGTH) == 0) {
        /* Klassischer Pfad wie bisher                            */
        if (dialog_einlesen("Laden: Name eingeben, ENTER=ok, ESC=Abbruch:",
                            puffer, STR79_LENGTH, 0, s, r) != 0) {
            return;                          /* ESC = Abbruch      */
        }
        if (!name_bereinigen(puffer)) {
            meldung_warten("Kein gueltiger Name!   Taste druecken!");
            return;
        }
        {   /* getippte Endung respektieren (besteht bereits)    */
            int n = (int)strlen(puffer);
            if (n > 4 && strcmp(puffer + n - 4, ".dat") == 0)
                puffer[n - 4] = '\0';
        }
    }
	
#ifdef __ANDROID__
	/* laden():     */
	android_dateipfad(puffer, ".dat", dateiname, sizeof(dateiname));
#else
    sprintf(dateiname, "%s.dat", puffer);
#endif

    datei = fopen(dateiname, "r");
    if (datei == NULL) {
        meldung_warten("Datei nicht gefunden!   Taste druecken!");
        return;
    }

    /* --- Kopf pruefen ----------------------------------------- */
    gelesen = fscanf(datei, "%d %d", &kennung, &version);
    if (gelesen != 2 || kennung != DATEI_KENNUNG) {
        fclose(datei);
        meldung_warten("Keine Struktogramm-Datei!   Taste druecken!");
        return;
    }
    /* --- last_tiefe ------------------------------------------- */
    fscanf(datei, "%d", &a);
    last_tiefe = a;

     {   /* A4-Ausbau 15.12.: Version 1 = 11 REIHEN (MAX_SER war 10).
           Die EBENEN-Zahl (MAX_TIEFE=20) ist bei v1 identisch -
           nur die Reihen weichen! Ohne Weiche wuerde der 21er-
           Reihen-Loop alte Dateien falsch lesen (Bug 15.12.)    */
        int ser_max = (version >= 2) ? MAX_SER : 10;
        for (a = 0; a <= MAX_TIEFE; a++) {
            for (j = 0; j <= ser_max; j++) {
                for (i = 0; i <= 10; i++) {
                    if (fscanf(datei, "%d", &wert) == 1) {
                        (*r)[a][j][i] = wert;
                    } else {
                        (*r)[a][j][i] = 0;
                    }
                }
            }
        }
    }

    /* --- Strukturdaten ---------------------------------------- */
    for (i = 0; i <= MAX_STRUKTUR; i++) {
        if (fscanf(datei, "%d %d %d %d %d",
                   &(*s)[i].art, &(*s)[i].hoehe, &(*s)[i].breite,
                   &(*s)[i].xrechts, &(*s)[i].yoben) != 5) {
            (*s)[i].art = 0;
            (*s)[i].hoehe = 0;
            (*s)[i].breite = 0;
            (*s)[i].xrechts = 0;
            (*s)[i].yoben = 0;
        }
    }


     /* fscanf laesst das '\n' der letzten Datenzeile im Stream
       stehen - ZEILENREST CONSUMIEREN, sonst frisst die Text-
       lesung dieses '\n' als 'Zeile 0' und alle Texte rutschen
       um eine Position (Bug 19.10., cat -A bewies die doppelte
       Leerzeile)                                               */
    {
        int ch;
        while ((ch = fgetc(datei)) != EOF && ch != '\n') {
            /* Rest der letzten Datenzeile ueberlesen          */
        }
    }   
    
    
    /* --- Texte: je eine Zeile --------------------------------- */
    {
        char zeile[STR79_LENGTH];
        int c;
        int ch;
        for (i = 0; i <= MAX_STRUKTUR; i++) {
            zeile[0] = '\0';
            c = 0;
            /* Zeile bis \n lesen (fgets geht nicht nach den
               fscanf-Aufrufen zuverlaessig - zeichenweise)    */
            while ((ch = fgetc(datei)) != EOF && ch != '\n') {
                if (c < STR79_LENGTH - 1) {
                    zeile[c++] = (char)ch;
                }
            }
            zeile[c] = '\0';
            strncpy((*s)[i].text, zeile, STR79_LENGTH - 1);
            (*s)[i].text[STR79_LENGTH - 1] = '\0';
        }
    }

    fclose(datei);

    /* last_nr aus den Daten ableiten: hoechste Nummer mit art!=0
       (wie get_last_nr, aber das verlaesst sich auf Text - hier
       ist die art der sicherere Indikator)                     */
    last_nr = 0;
    for (i = 0; i <= MAX_STRUKTUR; i++) {
        if ((*s)[i].art != 0 && (*s)[i].art != 12) {
            if (i > last_nr) last_nr = i;
        }
    }

    /* --- Nummern rekonstruieren (Bug 14.10.): die nr-Strings
       werden NICHT gespeichert (wie im Original) - nach dem
       Laden waeren sie leer. Nummer = Feldindex, genau wie
       in nummern_kompaktieren. Anker im Hinterzimmer (>last_nr,
       art 12 mit hoehe 0) bleiben unsichtbar und unb-nummeriert */
    for (i = 1; i <= last_nr; i++) {
        sprintf((*s)[i].nr, "%d", i);
    }
    (*s)[0].nr[0] = '\0';              /* Wurzel ohne Nummer     */

    /* --- Globale Zustandsvariablen ZURUECKSETZEN (Bug 13.10.:
           nach dem Laden hinkten akt_tiefe/ser/par/lfd_nr noch
           aus dem vorherigen Zustand hinterher -> F6 bearbeiten
           und Einfuegen arbeiteten mit falschen Tabellen-
           platzen). Frisch geladen = frischer Eingabezustand  */
    akt_tiefe = 0;
    ser       = 1;
    par       = 1;
    lfd_nr    = 0;

    hidemenue();
    meldung_warten("Struktogramm geladen.  Beliebige Taste druecken!");

 
    /* (Dieter 14.10.) Nach dem Laden SOFORT anzeigen und direkt
       in den Bearbeiten-Modus wechseln - nicht zurueck ins
       Projektmenue, wo der Nutzer nochmal F6 druecken muesste.
       geladen_und_bearbeiten laesst die Hauptschleife direkt
       bearbeiten() aufrufen (Flag, siehe main.c)               */
    {
        extern int nach_laden_bearbeiten;
        nach_laden_bearbeiten = 1;
    }
    
}

#ifdef __ANDROID__
#include <sys/stat.h>

/* Allen drei Filefunktionen: gemeinsamer, frei zugaenglicher Ordner  */
static void android_dateipfad(const char *name, const char *erweiterung,
                              char *ziel, int ziel_groesse)
{
    mkdir("/storage/emulated/0/Struktogramm", 0770);  /* ggf. anlegen  */
    snprintf(ziel, ziel_groesse,
             "/storage/emulated/0/Struktogramm/%s%s", name, erweiterung);
}
#endif

/* ==================== DRUCKEN (F9) ====================
   Stufe 1 (Plan 14.10.): PNG-Export. Das Original rief die
   OS-Hardcopy auf (scrdmp) und haengte zwei Bildschirme an-
   einander. Wir lesen stattdessen den Fensterinhalt als
   Pixelbild (SDL_RenderReadPixels), spiegeln die Zeilen
   (BMP speichert bottom-up) und schreiben eine BMP-Datei.
   BMP statt PNG: keine zusaetzliche Bibliothek noetig -
   SDL_bmp waere ein rewrite, fwrite reicht hier voellig.
   Der Nutzer druckt die Datei dann ueber sein Betriebssystem  */

int drucken(strukturfeld *s, schachtelungstype *r)
{
    char puffer[STR79_LENGTH];
    /* 64 statt STR79+8: GCC leitet die max. Namenslaenge aus der
       Puffergroesse ab (nicht aus %.58s!) - mit 64 rechnet er die
       Meldung sicher: 63 + 45 Resttext < 120                 */
    char dateiname[512];
    FILE *datei;
    int breite, hoehe, zeilen_bytes, bild_groesse, datei_groesse, i;
    SDL_Rect rechteck;
    unsigned char *pixel;
    unsigned char *zeilen_puffer;

    (void)s; (void)r;              /* nur aktuelles Bild noetig  */

    hidemenue();
    if (verzeichnis_waehlen("Drucken: Name antippen oder Taste fuer neuen Namen:",
                            s, r, puffer, STR79_LENGTH) == 0) {
        /* Klassischer Pfad wie bisher                            */
        if (dialog_einlesen("Drucken: Dateiname fuer Bildausgabe, ENTER=ok, ESC=Abbruch:",
                            puffer, STR79_LENGTH, 0, s, r) != 0) {
            return -1;                         /* ESC = Abbruch  ← Z. 2311 */
        }
        if (!name_bereinigen(puffer)) {
            meldung_warten("Kein gueltiger Name!   Taste druecken!");
            return -1;                         /* ← Z. 2315 */
        }
        {   /* getippte Endung respektieren (falls du den Block  */
            /* aus laden() mitkopiert hast, incl. ".dat"-Strip)  */
            int n = (int)strlen(puffer);
            if (n > 4 && strcmp(puffer + n - 4, ".dat") == 0)
                puffer[n - 4] = '\0';
        }
    }
        /* --- Formatwahl (12.12.): 1=BMP, 2/3=SVG ----------------- */
    {
        int format = 0;
        hidemenue();
        ClearDevice(WHITE);
        RenderText("Drucken: Format waehlen", 10, 10, BLACK, font);
        tb_reset();
        tb_button("1. BMP (Pixelfoto, wie bisher)", 1, 10, 60);
        tb_button("2. SVG (ohne Element-Nummern)", 2, 10, 110);
        tb_button("3. SVG (mit Element-Nummern)",  3, 10, 160);
        SDL_RenderPresent(renderer);

        format = wahl();
        tb_reset();
        if (format < 1 || format > 3) return -1;   /* ESC o.ae.  */

        if (format >= 2) {                /* SVG: fertig machen    */
#ifdef __ANDROID__
          android_dateipfad(puffer, ".svg", dateiname,sizeof(dateiname));
#else
            snprintf(dateiname, sizeof(dateiname),
                     "%.58s.svg", puffer);
#endif
            
            int rc = svg_speichern(s, r, dateiname, format == 3);
            if (rc == 0 || rc == 2) {          /* ← DIESE ZEILE FEHLT! */
				char meldung[STR79_LENGTH + 60];
				const char *nur_name = strrchr(dateiname, '/');
				if (nur_name) nur_name++;
				else          nur_name = dateiname;
				hidemenue();
				ClearDevice(WHITE);
				struktogramm_zeichnen(s, r);
				dialog_band_zeichnen(30);           /* Meldungszeile bei y=10 */
				snprintf(meldung, sizeof(meldung),
					"SVG gespeichert: %.58s%s",
					nur_name,
					rc == 2 ? "   HINWEIS: Hoehe > A4! Unten "
                                 "fortsetzen (Unterprogramm)!"
                                : "   Taste druecken!");
				RenderText(meldung, 10, 10, BLACK, font);
				SDL_RenderPresent(renderer);
				ReadKey();
				return 0;   
            }
            meldung_warten("SVG konnte nicht geschrieben werden!   "
                          "Taste druecken!");
            return -1;
        }
        /* format == 1: BMP-Pfad laeuft ab hier WEITER wie bisher */
    }
    
    /* Ab hier: puffer enthaelt immer den Namen OHNE .dat        */

    
    /* Name auf 58 Zeichen begrenzen (Pr�zision im Formatstring -
       GCC sieht die Grenze und rechnet die Meldungs-Puffer sicher),
       + ".bmp" = maximal 62 Zeichen                          */

    /* Name + ".bmp" - Android: ins App-eigene Verzeichnis      */
    
#ifdef __ANDROID__
    /* drucken():   */
	android_dateipfad(puffer, ".bmp", dateiname, sizeof(dateiname));
#else
    snprintf(dateiname, sizeof(dateiname), "%.58s.bmp", puffer);
#endif

    /* --- Komplettbild neu aufbauen (Struktogramm OHNE Menueband) */
    ClearDevice(WHITE);
    hidemenue();
    struktogramm_zeichnen(s, r);
    rahmen_zeichnen(s);

    /* KEIN SDL_RenderPresent vor dem Lesen! (Bug 16.10.: das
       Present tauscht bei beschleunigten Renderern die Puffer -
       ReadPixels las danach den geleerten NEUEN Backbuffer,
       die BMP blieb leer/schwarz). Richtig: flushen, lesen,
       DANACH presentieren                                    */
    SDL_RenderFlush(renderer);

    /* --- Pixel aus dem Renderer lesen -------------------------- */
    SDL_GetRendererOutputSize(renderer, &breite, &hoehe);

    zeilen_bytes = breite * 3;          /* 24 Bit pro Pixel      */
    /* Zeilen auf 4-Byte-Grenze auffuellen (BMP-Vorschrift)     */
    while (zeilen_bytes % 4 != 0) zeilen_bytes++;

    bild_groesse = zeilen_bytes * hoehe;
    datei_groesse = 54 + bild_groesse;  /* 54 Bytes BMP-Kopf     */

    pixel = (unsigned char *)malloc(zeilen_bytes * sizeof(char));
    zeilen_puffer = (unsigned char *)malloc(bild_groesse);
    if (pixel == NULL || zeilen_puffer == NULL) {
        if (pixel) free(pixel);
        if (zeilen_puffer) free(zeilen_puffer);
        meldung_warten("Speicher voll!   Taste druecken!");
        return -1;
    }

    rechteck.x = 0;
    rechteck.y = 0;
    rechteck.w = breite;
    rechteck.h = 1;                      /* zeilenweise lesen     */

    /* Zeile 0 (oben) kommt im BMP ZUM SCHLUSS (bottom-up)      */
    for (i = 0; i < hoehe; i++) {
        rechteck.y = i;
        if (SDL_RenderReadPixels(renderer, &rechteck,
                                 SDL_PIXELFORMAT_RGB24,
                                 pixel, zeilen_bytes) != 0) {
            free(pixel);
            free(zeilen_puffer);
        meldung_warten("Pixel konnte nicht gelesen werden!   Taste druecken!");
            return -1;
        }
        /* Zeile spiegeln: oberste Fensterzeile -> letzte BMP-Zeile */
        memcpy(zeilen_puffer + (hoehe - 1 - i) * zeilen_bytes,
               pixel, zeilen_bytes);
    }
    free(pixel);

 
    /* --- BMP-Datei schreiben ----------------------------------- */
    datei = fopen(dateiname, "wb");
    if (datei == NULL) {
        free(zeilen_puffer);
        meldung_warten("Datei kann nicht geschrieben werden!   Taste druecken!");
        return -1;
    }

    /* BMP-Header: 14 Bytes Datei- + 40 Bytes Informationskopf   */
    {
        unsigned char kopf[54];
        int wert;

        /* --- Dateikopf (BITMAPFILEHEADER) -------------------- */
        kopf[0] = 'B'; kopf[1] = 'M';   /* Signatur              */
        wert = datei_groesse;           /* Dateigroesse          */
        kopf[2] = wert & 0xFF;
        kopf[3] = (wert >> 8) & 0xFF;
        kopf[4] = (wert >> 16) & 0xFF;
        kopf[5] = (wert >> 24) & 0xFF;
        kopf[6] = 0; kopf[7] = 0;       /* reserviert            */
        kopf[8] = 0; kopf[9] = 0;
        wert = 54;                      /* Offset Bilddaten       */
        kopf[10] = wert & 0xFF;
        kopf[11] = (wert >> 8) & 0xFF;
        kopf[12] = (wert >> 16) & 0xFF;
        kopf[13] = (wert >> 24) & 0xFF;

        /* --- Informationskopf (BITMAPINFOHEADER) ------------- */
        wert = 40;                      /* Groesse Info-Kopf      */
        kopf[14] = wert & 0xFF;
        kopf[15] = (wert >> 8) & 0xFF;
        kopf[16] = (wert >> 16) & 0xFF;
        kopf[17] = (wert >> 24) & 0xFF;
        wert = breite;                  /* Bildbreite             */
        kopf[18] = wert & 0xFF;
        kopf[19] = (wert >> 8) & 0xFF;
        kopf[20] = (wert >> 16) & 0xFF;
        kopf[21] = (wert >> 24) & 0xFF;
        wert = hoehe;                   /* Bildhoehe              */
        kopf[22] = wert & 0xFF;
        kopf[23] = (wert >> 8) & 0xFF;
        kopf[24] = (wert >> 16) & 0xFF;
        kopf[25] = (wert >> 24) & 0xFF;
        kopf[26] = 1;                   /* Ebenen                 */
        kopf[27] = 0;
        kopf[28] = 24;                  /* Bits pro Pixel         */
        kopf[29] = 0;
        kopf[30] = 0;                   /* Kompression: keine     */
        kopf[31] = 0; kopf[32] = 0; kopf[33] = 0;
        wert = bild_groesse;            /* Bildgroesse            */
        kopf[34] = wert & 0xFF;
        kopf[35] = (wert >> 8) & 0xFF;
        kopf[36] = (wert >> 16) & 0xFF;
        kopf[37] = (wert >> 24) & 0xFF;
        wert = 2835;                 /* 72 dpi (2835 Pixel pro Meter) -
                                       BYTEWEISE! Einfache Zuweisung
                                       koepf[38]=2835 schnitt auf 19 ab
                                       (unsigned char = 1 Byte) und
                                       schrieb einen kaputten DPI-Wert */
        kopf[38] = wert & 0xFF;
        kopf[39] = (wert >> 8) & 0xFF;
        kopf[40] = (wert >> 16) & 0xFF;
        kopf[41] = (wert >> 24) & 0xFF;
        kopf[42] = wert & 0xFF;
        kopf[43] = (wert >> 8) & 0xFF;
        kopf[44] = (wert >> 16) & 0xFF;
        kopf[45] = (wert >> 24) & 0xFF;
        kopf[46] = 0; kopf[47] = 0;     /* Farbpalette: keine     */
        kopf[48] = 0; kopf[49] = 0; kopf[50] = 0; kopf[51] = 0;
        kopf[52] = 0; kopf[53] = 0;

        fwrite(kopf, 1, 54, datei);
    }
    fwrite(zeilen_puffer, 1, bild_groesse, datei);
    fclose(datei);
    free(zeilen_puffer);

     /* --- Menue wiederherstellen + Meldung --------------------- */
    hidemenue();
    {
        char meldung[STR79_LENGTH + 40];
        const char *nur_name = strrchr(dateiname, '/');

        if (nur_name) {
            nur_name++;                 /* hinter den letzten '/' */
        } else {
            nur_name = dateiname;       /* PC: Name ohnehin pur   */
        }
        snprintf(meldung, sizeof(meldung),
                 "Bild gespeichert: %.58s (%d x %d)   Taste druecken!",
                 nur_name, breite, hoehe);
        RenderText(meldung, 10, 10, BLACK, font);
    }
 

    SDL_RenderPresent(renderer);
    ReadKey();
    return 0;
}

/* ==================== SVG-EXPORT (12.12.) ======================
   Vektor-Ausgabe parallel zum BMP: dieselbe Geometrie wie
   struktogramm_zeichnen (gleiche berechnen-Aufrufe, gleiche
   art-Schleife), nur drei primitive Ausgaben: rect, line, text.
   SVG-y ist die GRUNDLINIE, RenderText-y die OBERKANTE ->
   Grundlinie = Oberkante + gemessene Texthoehe.               */
/* Vorwaertsdeklaration: beide sind erst weiter unten definiert */

void layout_kette(strukturfeld *s, schachtelungstype *r);
void yoben_berechnen(strukturfeld *s, schachtelungstype *r);
static FILE *svg_datei = NULL;

/* XML-Sonderzeichen maskieren - sonst verweigert jeder Viewer */
static void svg_text_escaped(const char *txt)
{
    const char *p;
    for (p = txt; *p; p++) {
        if      (*p == '&') fputs("&amp;", svg_datei);
        else if (*p == '<') fputs("&lt;",  svg_datei);
        else if (*p == '>') fputs("&gt;",  svg_datei);
        else                fputc(*p, svg_datei);
    }
}

/* Umriss-Rechteck = SDL_RenderDrawRect (keine Fuellung!)      */
static void svg_rect(int x, int y, int w, int h)
{
    fprintf(svg_datei,
        "  <rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" "
        "fill=\"none\" stroke=\"black\"/>\n", x, y, w, h);
}

static void svg_linie(int x1, int y1, int x2, int y2)
{
    fprintf(svg_datei,
        "  <line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" "
        "stroke=\"black\"/>\n", x1, y1, x2, y2);
}

static void svg_text(int x, int y, const char *txt)
{
    int tw = 0, th = 0;
    if (txt[0] == '\0') return;
    TTF_SizeText(font, txt, &tw, &th);   /* Grundlinien-Korrektur */
    fprintf(svg_datei,
        "  <text x=\"%d\" y=\"%d\" font-family=\"DejaVu Sans\" "
        "font-size=\"%d\" fill=\"black\">",
        x, y + th, text_groesse);
    svg_text_escaped(txt);
    fputs("</text>\n", svg_datei);
}

static void svg_verarbeitung(strukturfeld *s, int idx)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int y_t = (*s)[idx].yoben   - (*s)[idx].hoehe;
    svg_rect(x_l, y_t, (*s)[idx].breite, (*s)[idx].hoehe);
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_t + 3, (*s)[idx].nr);
    svg_text(x_l + 40, y_t + ((*s)[idx].hoehe - text_groesse) / 2,
             (*s)[idx].text);
}

static void svg_unterprogramm(strukturfeld *s, int idx)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int y_t = (*s)[idx].yoben   - (*s)[idx].hoehe;
    int br  = (*s)[idx].breite,  ho = (*s)[idx].hoehe;
    svg_rect(x_l, y_t, br, ho);                 /* Aussen        */
    svg_rect(x_l + 20, y_t, br - 40, ho);        /* Innen: zwei   */
    if (svg_mit_nummern)                        /* sichtbare      */
        svg_text(x_l + 4, y_t + 4, (*s)[idx].nr);/* Senkrechte    */
    svg_text(x_l + 40, y_t + 4, (*s)[idx].text);
}
/* Text mit RECHTSKante auf x (wie RenderText mit linker Kante).
   text-anchor="end" laesst den Viewer die Ausrichtung mit
   SEINER Schriftmetrik machen - SDL-ttff-Breite wuerde hier
   nichts nutzen, der Browser rendert breiter (13.12.)        */
static void svg_text_rechts(int x, int y, const char *txt)
{
    int tw = 0, th = 0;
    if (txt[0] == '\0') return;
    TTF_SizeText(font, txt, &tw, &th);   /* nur fuer Grundlinie  */
    fprintf(svg_datei,
        "  <text x=\"%d\" y=\"%d\" font-family=\"DejaVu Sans\" "
        "font-size=\"%d\" fill=\"black\" text-anchor=\"end\">",
        x, y + th, text_groesse);
    svg_text_escaped(txt);
    fputs("</text>\n", svg_datei);
}
/* Text MITTIG um x (wie ueberr-Dreiecksspitze). text-anchor=
   "middle": der Viewer zentriert mit SEINER Metrik - SDL-
   Breite taugt hier nichts (gleiche Lehre wie 'nein' 13.12.) */
static void svg_text_mitte(int x, int y, const char *txt)
{
    int tw = 0, th = 0;
    if (txt[0] == '\0') return;
    TTF_SizeText(font, txt, &tw, &th);   /* nur fuer Grundlinie  */
    fprintf(svg_datei,
        "  <text x=\"%d\" y=\"%d\" font-family=\"DejaVu Sans\" "
        "font-size=\"%d\" fill=\"black\" text-anchor=\"middle\">",
        x, y + th, text_groesse);
    svg_text_escaped(txt);
    fputs("</text>\n", svg_datei);
}
static void svg_bed_verarb(strukturfeld *s, int idx)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int x_r = (*s)[idx].xrechts;
    int x_n = x_r - 60;
    int y_t = (*s)[idx].yoben - (*s)[idx].hoehe;
    int y_h = y_t + ZEILE_H;
    int y_b = (*s)[idx].yoben;
    int tw = 0, th = 0;

    svg_rect(x_l, y_t, x_r - x_l, y_b - y_t);
    svg_linie(x_l, y_t, x_n, y_h);          /* Dreieck zur NEIN-Kante */
    svg_linie(x_r, y_t, x_n, y_h);
    svg_linie(x_l, y_h, x_r, y_h);          /* Kopf-Trennlinie        */
    svg_linie(x_n, y_h, x_n, y_b);          /* NEIN-Trennlinie        */
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_t + 3, (*s)[idx].nr);
    if ((*s)[idx].text[0] != '\0') {
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        if (tw > x_n - x_l - 20) tw = x_n - x_l - 20;
        svg_text(x_l + (x_n - x_l - tw) / 2, y_t + 4, (*s)[idx].text);
    }
    svg_text(x_l + 10, y_h - 24, "ja");
    /* 'nein' RECHTSBUENDIG: text-anchor="end" laesst den Viewer
       mit seiner eigenen (breiteren) Schriftmetrik ausrichten  */
    svg_text_rechts(x_r - 5, y_h - 24, "nein");
}

static void svg_einf_alternative(strukturfeld *s, int idx)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int x_r = (*s)[idx].xrechts;
    int x_m = x_l + (*s)[idx].breite / 2;
    int y_t = (*s)[idx].yoben - (*s)[idx].hoehe;
    int y_h = y_t + ZEILE_H;
    int y_b = (*s)[idx].yoben;
    int tw = 0, th = 0;

    svg_rect(x_l, y_t, x_r - x_l, y_b - y_t);
    svg_linie(x_l, y_t, x_m, y_h);          /* \/ Kopfdreieck    */
    svg_linie(x_r, y_t, x_m, y_h);
    svg_linie(x_l, y_h, x_r, y_h);
    svg_linie(x_m, y_h, x_m, y_b);          /* Zweig-Trenner     */
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_t + 3, (*s)[idx].nr);
    if ((*s)[idx].text[0] != '\0') {
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        if (tw > x_r - x_l - 20) tw = x_r - x_l - 20;
        svg_text(x_m - tw / 2, y_t + 4, (*s)[idx].text);
    }
    svg_text(x_l + 10, y_h - 24, "ja");
    /* 'nein' RECHTSBUENDIG: text-anchor="end" laesst den Viewer
       mit seiner eigenen (breiteren) Schriftmetrik ausrichten  */
    svg_text_rechts(x_r - 5, y_h - 24, "nein");
}

static void svg_mehrf_alternative(strukturfeld *s, int idx)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int x_r = (*s)[idx].xrechts;
    int y_t = (*s)[idx].yoben - (*s)[idx].hoehe;
    int y_h = y_t + ZEILE_H;
    int y_b = (*s)[idx].yoben;
    int x_apex, staemme = 2, a, tw = 0, th = 0;

    for (a = 1; a <= MAX_TIEFE; a++) {      /* Stammzahl wie SDL  */
        if (r[a][0][0] == idx) { staemme = r[a][1][0]; break; }
    }
    if (staemme < 2) staemme = 2;

    svg_rect(x_l, y_t, x_r - x_l, y_b - y_t);
    x_apex = x_l + (x_r - x_l) * (staemme - 1) / staemme;
    svg_linie(x_l, y_t, x_apex, y_h);      /* EIN Dreieck, kein  */
    svg_linie(x_apex, y_h, x_r, y_t);      /* Faecher             */

    TTF_SizeText(font, "default", &tw, &th);
    
    svg_text_rechts(x_r - 5, y_h - 24,  "default");
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_t + 3, (*s)[idx].nr);
    if ((*s)[idx].text[0] != '\0') {
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        if (tw > x_r - x_l - 40) tw = x_r - x_l - 40;
        svg_text_mitte(x_l + (x_r - x_l - tw) / 2, y_t + 4, (*s)[idx].text);
    }
}

static void svg_parallelverarb(strukturfeld *s, int idx)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int x_r = (*s)[idx].xrechts;
    int y_t = (*s)[idx].yoben - (*s)[idx].hoehe;
    int y_b = (*s)[idx].yoben;

    svg_rect(x_l, y_t, x_r - x_l, y_b - y_t);
    /* gestrichelt wie SDL: Segmente 6px, Luecke 6px = dasharray */
    fprintf(svg_datei,
        "  <line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" "
        "stroke=\"black\" stroke-dasharray=\"6,6\"/>\n",
        x_l, y_t + 40, x_r, y_t + 40);
    fprintf(svg_datei,
        "  <line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" "
        "stroke=\"black\" stroke-dasharray=\"6,6\"/>\n",
        x_l, y_b - 40, x_r, y_b - 40);
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_t + 3, (*s)[idx].nr);
    svg_text(x_l + 40, y_t + 8, (*s)[idx].text);
}

static void svg_schleife_kopf(strukturfeld *s, int idx, int im_fuss)
{
    int x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    int y_t = (*s)[idx].yoben   - (*s)[idx].hoehe;
    int y_b = (*s)[idx].yoben;
    int y_zeile = im_fuss ? y_b - ZEILE_H : y_t;   /* Kopf oder Fuss */

    svg_rect(x_l, y_t, (*s)[idx].breite, (*s)[idx].hoehe);
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_zeile + 3, (*s)[idx].nr);
    svg_text(x_l + 40, y_zeile + 8, (*s)[idx].text);
}
static void svg_strich(strukturfeld *s, int idx)
{
    int x_l, y_t, tw = 0, th = 0;
    if ((*s)[idx].hoehe == 0) return;      /* unsichtbarer Anker */
    x_l = (*s)[idx].xrechts - (*s)[idx].breite;
    y_t = (*s)[idx].yoben  - (*s)[idx].hoehe;
    svg_linie(x_l, y_t, x_l, y_t + ZEILE_H);
    if (svg_mit_nummern)
        svg_text(x_l + 3, y_t + 3, (*s)[idx].nr);
    if ((*s)[idx].text[0] != '\0') {
        TTF_SizeText(font, (*s)[idx].text, &tw, &th);
        svg_text(x_l + ((*s)[idx].breite - tw) / 2,
                 y_t + ((*s)[idx].hoehe - th) / 2, (*s)[idx].text);
    }
}

    /* art 10: Nummer/Text im FUSS (y_f statt y_t)             */
    
/* ---------- Index ein-/ausblenden (Original zahlen_loeschen/
   zahlen_einfuegen, Tasten CLR_HOME / INSERT im Bearbeiten-
   Modus) ----------
   Ausblenden: alle Nummern-Anzeigen leeren.
   Einfuegen: Nummern NEU ERZEUGEN aus dem Feldindex (wie das
   Original: zweiseitige Nummer aus div/mod 10 - bei uns bis
   50 reicht der sprintf auf laufende Nummern, das Bild ist
   identisch: Nummer = Elementindex, Anker im Hinterzimmer
   (>last_nr, art 12) werden wie im Original auch numeriert,
   sind aber hoehe 0 und damit unsichtbar                    */
void zahlen_loeschen(strukturfeld *s) {
    int a;
    for (a = 0; a <= MAX_STRUKTUR; a++) {
        (*s)[a].nr[0] = '\0';
    }
}

void zahlen_einfuegen(strukturfeld *s) {
    int a;
    for (a = 0; a <= MAX_STRUKTUR; a++) {
        sprintf((*s)[a].nr, "%d", a);
    }
    (*s)[0].nr[0] = '\0';       /* Wurzel ohne Nummer             */
}

int svg_speichern(strukturfeld *s, schachtelungstype *r,
                  const char *dateiname, int mit_nummern)
{
    int idx, art, y_top = 0x7FFFFFFF, y_bot = 0, i;
    int rand = 2;
	int hoehe_limitiert = 0;        /* A4-Hoehen-Warnung (14.12.) */
	
    svg_mit_nummern = mit_nummern;

    /* Geometrie frisch wie struktogramm_zeichnen - das SVG ist
       damit IMMER komplett, unabhaengig von Scroll/Zoom         */
    breite_berechnen(s, r);
    hoehe_berechnen(s, r);
    layout_kette(s, r);
    yoben_berechnen(s, r);

    /* Rahmengeometrie: IDENTISCHE Formel wie rahmen_zeichnen   */
    for (i = 1; i <= last_nr; i++) {
        if ((*s)[i].art == 0 || (*s)[i].yoben == 0) continue;
        if ((*s)[i].yoben - (*s)[i].hoehe < y_top)
            y_top = (*s)[i].yoben - (*s)[i].hoehe;
        if ((*s)[i].yoben > y_bot) y_bot = (*s)[i].yoben;
    }
    if (y_top == 0x7FFFFFFF) return -1;   /* leeres Struktogramm */

    svg_datei = fopen(dateiname, "w");
    if (svg_datei == NULL) return -1;

    /* --- DIN A4 hochkant (13.12.): Blatt 210 x 297 mm = 794 x
       1123 px (96 dpi, 1 mm = 3.7795 px). Zeichnung wird in die
       nutzbare Flaeche eingepasst (scale), zentriert, Blattrand
       15 mm.                                                  */
    {
        double mm = 3.7795;
        int    rand_px  = (int)(15 * mm);   /* Blattrand 15 mm   */
        int    blatt_w  = (int)(210 * mm);  /* 794 px             */
        int    blatt_h  = (int)(297 * mm);  /* 1123 px            */
        int    x_0  = (*s)[1].xrechts - (*s)[1].breite - rand;
        int    y_0  = y_top - rand;
        int    zeich_w = (*s)[1].breite + 2 * rand;
        int    zeich_h = y_bot - y_top + 2 * rand;
        double k;

        if (zeich_w < 1) zeich_w = 1;        /* Divisionsschutz   */
        if (zeich_h < 1) zeich_h = 1;

        k = (blatt_w - 2 * rand_px) / (double)zeich_w;
        if ((blatt_h - 2 * rand_px) / (double)zeich_h < k)
            k = (blatt_h - 2 * rand_px) / (double)zeich_h;
        /* Breite immer der engere Faktor? Normalfall. Nur wenn
           die HOEHE weiter drueckt, passt das Struktogramm nicht
           mehr auf ein A4 - dann warnt der Rueckgabewert 2     */
        hoehe_limitiert =
            ((blatt_h - 2 * rand_px) / (double)zeich_h)
          < ((blatt_w - 2 * rand_px) / (double)zeich_w);
          
        fprintf(svg_datei,
            "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<svg xmlns=\"http://www.w3.org/2000/svg\" "
            "width=\"210mm\" height=\"297mm\" "
            "viewBox=\"0 0 %d %d\">\n", blatt_w, blatt_h);
        fprintf(svg_datei,
            "  <rect x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" "
            "fill=\"white\"/>\n", blatt_w, blatt_h);
        fprintf(svg_datei,
            "  <g transform=\"translate(%d, %d) scale(%.4f)\">\n",
            (int)((blatt_w - k * zeich_w) / 2 - k * x_0),
            (int)((blatt_h - k * zeich_h) / 2 - k * y_0), k);
    }


    /* Aussenrahmen: dieselben Werte wie rahmen_zeichnen        */
    svg_rect((*s)[1].xrechts - (*s)[1].breite - rand,
             y_top - rand,
             (*s)[1].breite + 2 * rand,
             y_bot - y_top + 2 * rand);

    /* Elementschleife: IDENTISCH zu struktogramm_zeichnen      */
    for (idx = 1; idx <= last_nr; idx++) {
        art = (*s)[idx].art;
        if (art == 0) continue;
        switch (art) {
            case 1:  break;              /* Wurzel: Rahmen oben   */
            case 2:  svg_verarbeitung(s, idx);        break;
            case 3:  svg_unterprogramm(s, idx);       break;
            case 4:  svg_bed_verarb(s, idx);          break;
            case 5:  svg_einf_alternative(s, idx);    break;
            case 6:  svg_mehrf_alternative(s, idx);   break;
            case 7:  svg_parallelverarb(s, idx);      break;
            case 8:  svg_verarbeitung(s, idx);        break;
                     /* art 8: bewusst nicht gebaut (12.12.),
                        als Verarbeitung zeichnen, nie leer ausgeben */
            case 9:  svg_schleife_kopf(s, idx, 0);    break;
            case 10: svg_schleife_kopf(s, idx, 1);    break;
            case 11: svg_schleife_kopf(s, idx, 0);    break;
            case 12: svg_strich(s, idx);              break;
            default: break;
        }
    }

    fputs("  </g>\n</svg>\n", svg_datei);
    fclose(svg_datei);
    svg_datei = NULL;
    if (hoehe_limitiert) return 2;   /* passt nicht mehr auf A4 */
    return 0;
}


/* ---------- Y-OFFSET: vertikales Verschieben (Original) -----
   Umstellung 17.10. auf SDL_RenderSetViewport: Diese Funktionen
   sind jetzt REINE SETTER des y_offset-Werts (+600/-600/0,
   Grenze 1200 wie Original). Das eigentliche Verschieben macht
   der Viewport beim Zeichnen in bearbeiten() - die Geometrie
   in s[] wird NIE angefasst. Vorteil: BMP-Export ueber F11
   bleibt immer komplett, unabhaengig vom Scroll-Stand     */
void y_offset_plus(strukturfeld *s) {
    (void)s;
    if (y_offset == 0) {
        y_offset = y_offset + 600;
    }
}

void y_offset_minus(strukturfeld *s) {
    (void)s;
    if (y_offset == 600) {
        y_offset = y_offset - 600;
    }
}

void y_offset_null(strukturfeld *s) {
    (void)s;
    y_offset = 0;
}


// Tastendruck abfragen - liefert einheitliche Codes
int wahl() {
    SDL_Event event;
    
    while (1) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_WINDOWEVENT
    && (event.window.event == SDL_WINDOWEVENT_RESTORED
        || event.window.event == SDL_WINDOWEVENT_EXPOSED)) {
    bild_auffrischen();
    /* NICHT returnen - weiter auf echte Eingabe warten */
}
            if (event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.button == SDL_BUTTON_LEFT) {
                int c = tb_hit(event.button.x, event.button.y);
     
                     {   int lw = 0, lh = 0, ww = 0, wh = 0;
                    SDL_RenderGetLogicalSize(renderer, &lw, &lh);
                    SDL_GetWindowSize(window, &ww, &wh);
                     }
                tap_dups_loeschen();
                if (c > 0) return c;

                /* Lesemodus: Tippen UEBER der Leiste blaettert seitlich.
                   Nur im Bearbeiten-Bildschirm - sonst wuerde der Zoom
                   auch Taps in Dialogen schlucken.                      */             
            }
			
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_F1:  return 1;
                    case SDLK_F2:  return 2;
                    case SDLK_F3:  return 3;
                    case SDLK_F4:  return 4;
                    case SDLK_F5:  return 5;
                    case SDLK_F6:  return 6;
                    case SDLK_F7:  return 7;
                    case SDLK_F8:  return 8;
                    case SDLK_F9:  return 9;
                    case SDLK_F10: return 10;
                    case SDLK_F11: return 11;   /* Drucken im Bearbeiten-Modus */
                    case SDLK_UP:    return 72;   /* wie Pascal-Code */
                    case SDLK_DOWN:  return 80;
                    case SDLK_INSERT: return 82;
                    case SDLK_HOME:   return 71;  /* CLR_HOME */
                    case SDLK_ESCAPE: return 97;  /* UNDO/Abbruch */
                    case SDLK_g: return 'g';
                    case SDLK_k: return 'k';
                    case SDLK_i: return 'i';   /* Index ein/aus (Toggle) */
                }
            }
        }
        SDL_Delay(10);
    }
}

/* y-Koordinate einer Leistenzeile: PC oben (sichtbarer Bereich),
   Android unten (Daumenreich). zeile: 0=erste, 1=zweite Zeile */
static int leiste_y(int zeile) {
#ifdef __ANDROID__
    return WINDOW_HEIGHT - 2 * TB_ZELLE_H - 10 + zeile * TB_ZELLE_H;
#else
    return 30 + zeile * (TB_ZELLE_H + 4);
#endif
}


void bearbeiten_info(void) {

    int y = leiste_y(0);

    bildschirm = 2;
    if (!font) { fprintf(stderr, "Fehler: Keine Schriftart\n"); return; }

    tb_reset();
    tb_farbe_setzen(205, 225, 245);   /* Pastell-Blau: Bearbeiten */
    RenderText("BEARBEITUNG:", 10, 10, BLACK, font);

    /* Zeile 1: 8 Zellen a 106, Luecken OHNE Button (F3/F6 existieren nicht) */
    tb_button_box("Text",     1,   0*106, y, 106, 56);
    tb_button_box("Verarb.",  2, 1*106     , y, 106, 56);
    tb_button_box("Schleife", 7, 2*106, y, 106, 56);                               
    tb_button_box("Altern.",  4, 3*106, y, 106, 56);
    tb_button_box("Par.",      5, 4*106, y, 106, 56);
    tb_button_box("UP<->V",    8, 5*106, y, 106, 56);
    /*   Luecke vor Loesch  */
    tb_button_box("Loesch.",   9, 7*106, y, 106, 56);
    
    /* Zeile 2 */    
    tb_button_box("Druck",     11, 2*106 + 13, y + 56, 80, 45);
    tb_button_box("Index",    'i', 3*106 + 13, y + 56, 80, 45); 
    tb_button_box("klein",    'k', 4*106 + 13, y + 56, 80, 45);
    tb_button_box("gross",    'g', 5*106 + 13, y + 56, 80, 45);
#ifdef __ANDROID__    
    tb_button_box("Zoom",      24, 6*106 + 13, y + 56, 80, 45);
#endif
    tb_button_box("PROJEKT",  10, 7*106, y + 56, 106, 56);
    
     /* Scroll-Buttons am rechten Rand, ueber der Leiste */
    tb_button_box("hoch", 20, 0 * 106 + 13, y +56, 80, 45);
    tb_button_box("ab",   21, 1 * 106 + 13, y +56, 80, 45);
   
             
    /* Zelle 7: LUECKE reserviert fuer 'z' Zoom (Funktion spaeter) */
}

void projekt_info(void) {
    bildschirm = 1;
    if (!font) {
        fprintf(stderr, "Fehler: Keine Schriftart verfuegbar\n");
        return;
    }
	struktogramm_zeichnen(&s, &r);   /* NEU: Diagramm UNTERM Menü */
    tb_reset();
    tb_farbe_setzen(200, 235, 205); // Pastell-grün
    RenderText("STRUKTOGRAMM:", 10, 10, BLACK, font);

    /* 4 grosse Zellen a 212 breit, eine Zeile */
    int y = leiste_y(0);           /* s.u. Anmerkung zu 212er-Zelle */
#ifdef __ANDROID__
    y = WINDOW_HEIGHT - TB_ZELLE_H - 10;   /* nur EINE Zeile: randnah unten */
     /* Weisses Band hinter der Menuezeile (21.12.): Diagramm bleibt
       sichtbar, Buttons liegen nicht auf Struktogramm-Linien    */
    {
        SDL_Rect band = { 0, y - 6, WINDOW_WIDTH, TB_ZELLE_H + 16 };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &band);
    }
#endif
    tb_button_box("bearbeiten", 6,   0 * 212, y, 212 - 8, TB_ZELLE_H);
    tb_button_box("laden",      7, 1 * 212, y, 212 - 8, TB_ZELLE_H);
    tb_button_box("sichern",    8, 2 * 212, y, 212 - 8, TB_ZELLE_H);
    tb_button_box("ENDE",       1, 3 * 212, y, 212 - 8, TB_ZELLE_H);
}

void schleife_info(void) {
    bildschirm = 4;                      /* Lebenszyklus-Merker */
    hidemenue();
    tb_reset();
	tb_farbe_setzen(250, 240, 195);  // Pastell-gelb
    RenderText("SCHLEIFEN STRUKTUR", 10, 10, BLACK, font);

    int y = leiste_y(0);
    tb_button_box("Vorbedingung",   1,     0, y, 280 - 8, TB_ZELLE_H);
    tb_button_box("Nachbedingung",  2,   280, y, 280 - 8, TB_ZELLE_H);
    tb_button_box("ohne Bedingung", 3, 2 * 280, y, 280 - 8, TB_ZELLE_H);
}

void alternativen_info(void) {
    bildschirm = 3;
    hidemenue();
    tb_reset();
    tb_farbe_setzen(245, 215, 205);  
    RenderText("ALTERNATIVE STRUKTUR", 10, 10, BLACK, font);

    int y = leiste_y(0);
    tb_button_box("bed. Verarbeitung",  1,     0, y, 280 - 8, TB_ZELLE_H);
    tb_button_box("einf. Alternative",  2,   280, y, 280 - 8, TB_ZELLE_H);
    tb_button_box("mehrf. Alternative", 3, 2 * 280, y, 280 - 8, TB_ZELLE_H);
}

void alternativen_info_alt(void) {
    bildschirm = 3;
    hidemenue();
    tb_reset();
    tb_farbe_setzen(210, 225, 240);  
    {
        int x = 10, w = 0, h = 0;
        tb_button("F1: bedingte Verarbeitung", 1, x, 10);
        TTF_SizeText(font, "F1: bedingte Verarbeitung", &w, &h); x += w + 24;
        tb_button("F2: einf. Alternative", 2, x, 10);
        TTF_SizeText(font, "F2: einf. Alternative", &w, &h); x += w + 24;
        tb_button("F3: mehrf. Alternative", 3, x, 10);
    }
    RenderText("ALTERNATIVE STRUKTUR", 10, 30, BLACK, font);
}

// ======================
// Struktogramm-Funktionen
// ======================
/* max_spalte: groesste Anzahl belegter Spaltenelemente der Ebene a */
int max_spalte(int a, schachtelungstype *r)
{
    int c, max;
    max = (*r)[a][0][1];
    for (c = 1; c <= 10; c++) {
        if ((*r)[a][0][c] > max) {
            max = (*r)[a][0][c];
        }
    }
    return max;
}

/* get_tiefe existiert bereits weiter oben - nicht doppelt */

/* breite_berechnen: Breite und xrechts aller Elemente in
   Bloecken - 1:1 aus dem Pascal-Original (iterativ ueber
   alle Tiefen, Reihen, Spalten)                                 */
void breite_berechnen(strukturfeld *s, schachtelungstype *r)
{
    int a, b, c;
    int max_reihe, nr_kind, nr_wurzel;

    for (a = 0; a <= last_tiefe; a++) {
        max_reihe = max_spalte(a, r);
        for (b = 1; b <= max_reihe; b++) {
            for (c = 1; c <= (*r)[a][1][0]; c++) {
                nr_kind = (*r)[a][b][c];
                nr_wurzel = (*r)[a][0][0];
                if (nr_kind != 0) {
                    nr_kind = abs(nr_kind);

                    /* Standard: Kind bekommt 1/staemme der
                       Wurzelbreite, gleiche rechte Kante        */
                    (*s)[nr_kind].breite =
                        (*s)[nr_wurzel].breite / (*r)[a][1][0];
                    (*s)[nr_kind].xrechts = (*s)[nr_wurzel].xrechts;

                    /* art 4 (bed. Verarb.): Kind bleibt LINKS,
                       der schmale NEIN-Streifen (60 px, wie in
                       bed_verarb_zeichnen) gehoert dem Kind nicht */
                    if ((*s)[nr_wurzel].art == 4) {
                        (*s)[nr_kind].breite =
                            (*s)[nr_wurzel].breite - 60;
                        (*s)[nr_kind].xrechts = (*s)[nr_wurzel].xrechts - 60;
                    }

                    /* Schleifen (9,10,11): Rumpf mit Einzug
                       links -50 (Dieters Original-Einzug)    */
                    if ((*s)[nr_wurzel].art == 9 ||
                        (*s)[nr_wurzel].art == 10 ||
                        (*s)[nr_wurzel].art == 11) {
                        (*s)[nr_kind].breite =
                            (*s)[nr_wurzel].breite - 50;
                    }

                    /* Alternativen/Parallel (5,6,7): Kind in
                       Spalte c von links, Spaltenbreite        */
                    if ((*s)[nr_wurzel].art == 5 ||
                        (*s)[nr_wurzel].art == 6 ||
                        (*s)[nr_wurzel].art == 7) {
                        (*s)[nr_kind].xrechts =
                            (*s)[nr_wurzel].xrechts
                            - (*s)[nr_wurzel].breite
                            + c * (*s)[nr_wurzel].breite / (*r)[a][1][0];
                    }
                }
            }
        }
    }
}

/* hoehe_berechnen: Hoehe und yoben fuer alle Strukturen -
   1:1 aus dem Pascal-Original (iterativ mit hoehe_ok/y_ok-
   Abhaklisten, weil Block-Hoehen von inneren Bloecken
   abhaengen und erst konvergieren muessen)               */
void hoehe_berechnen(strukturfeld *s, schachtelungstype *r)
{
    int tiefe, max_reihe, hoehe, max_hoehe, nr, a, b, c, n, d;
    int hoehe_ok[MAX_TIEFE + 1];
    int abbruch;

    /* --- Teil 1: Elemente mit nur einfachen Verarbeitungen --- */
    for (n = 0; n <= last_tiefe; n++) {
        hoehe_ok[n] = 1;                   /* abhaken           */
    }
    for (a = 0; a <= last_tiefe; a++) {
        max_hoehe = 0;
        max_reihe = max_spalte(a, r);

        /* Voreinstellungen wie bisher (art 1/7 = 100,          */
        /* art 4/5/6/9/10 = ZEILE_H, art 11 = 2*ZEILE_H)        */
        if ((*s)[(*r)[a][0][0]].art == 1 ||
            (*s)[(*r)[a][0][0]].art == 7) {
            (*s)[(*r)[a][0][0]].hoehe = 100;
        }
        if ((*s)[(*r)[a][0][0]].art == 4 ||
            (*s)[(*r)[a][0][0]].art == 5 ||
            (*s)[(*r)[a][0][0]].art == 6 ||
            (*s)[(*r)[a][0][0]].art == 9 ||
            (*s)[(*r)[a][0][0]].art == 10) {
            (*s)[(*r)[a][0][0]].hoehe = ZEILE_H;
        }
        if ((*s)[(*r)[a][0][0]].art == 11) {
            (*s)[(*r)[a][0][0]].hoehe = 2 * ZEILE_H;
        }

        for (c = 1; c <= (*r)[a][1][0]; c++) {
            hoehe = 0;
            for (b = 1; b <= max_reihe; b++) {
                if ((*r)[a][b][c] < 0) {
                    hoehe_ok[a] = 0;      /* Block -> nicht abhaken */
                }
                if ((*r)[a][b][c] > 0 && hoehe_ok[a]) {
                    hoehe += (*s)[(*r)[a][b][c]].hoehe;
                    if (max_hoehe < hoehe) {
                        max_hoehe = hoehe;
                    }
                }
            }
        }
        (*s)[(*r)[a][0][0]].hoehe =
            (*s)[(*r)[a][0][0]].hoehe + max_hoehe;
    }

    /* --- Teil 2: Ebenen mit Blockverweisen - iterieren, bis
           wirklich alle abgehakt sind                             */
    tiefe = 0;
    do {
        max_reihe = max_spalte(tiefe, r);
        if (!hoehe_ok[tiefe]) {           /* nicht abgehakt      */
            int alle_ok = 1;              /* UND ueber ALLE Kinder */

            max_hoehe = 0;
            nr = abs((*r)[tiefe][0][0]);
            if ((*s)[nr].art == 1 || (*s)[nr].art == 7) {
                (*s)[nr].hoehe = 100;
            }
            if ((*s)[nr].art == 4 || (*s)[nr].art == 5 ||
                (*s)[nr].art == 6 || (*s)[nr].art == 9 ||
                (*s)[nr].art == 10) {
                (*s)[nr].hoehe = ZEILE_H;
            }
            if ((*s)[nr].art == 11) {     /* Kopf + Fuss: 2 Zeilen */
                (*s)[nr].hoehe = 2 * ZEILE_H;
            }

            /* Hoehen einsammeln - KEINE Flaggen mehr im Scan!  */
            for (c = 1; c <= (*r)[tiefe][1][0]; c++) {
                hoehe = 0;
                for (b = 1; b <= max_reihe; b++) {
                    nr = abs((*r)[tiefe][b][c]);
                    if ((*r)[tiefe][b][c] != 0) {
                        hoehe += (*s)[nr].hoehe;
                    }
                    if (max_hoehe < hoehe) {
                        max_hoehe = hoehe;
                    }
                }
            }
            (*s)[abs((*r)[tiefe][0][0])].hoehe =
                (*s)[abs((*r)[tiefe][0][0])].hoehe + max_hoehe;

            /* ERST JETZT abhaken: einmal, als UND ueber alle
               Block-Kinder der Ebene - ein nicht fertiges Kind
               kann nicht mehr von einem fertigen ueberschrieben
               werden (Bug 28.11.: -Kind ok ueberschrieb die 0
               vom -Kind, Par-in-Par blieb zu klein)            */
            for (b = 1; b <= max_reihe; b++) {
                for (c = 1; c <= (*r)[tiefe][1][0]; c++) {
                    if ((*r)[tiefe][b][c] < 0) {
                        d = get_tiefe(abs((*r)[tiefe][b][c]), r);
                        if (!hoehe_ok[d]) {
                            alle_ok = 0;
                        }
                    }
                }
            }
            hoehe_ok[tiefe] = alle_ok;

        }

        abbruch = 1;
        for (n = 0; n <= last_tiefe; n++) {   /* Ebene 0 mitpruefen! */
            abbruch = abbruch && hoehe_ok[n];
        }
        tiefe++;
        if (tiefe == last_tiefe + 1) {
            tiefe = 0;
        }
    } while (!abbruch);
}

void yoben_berechnen(strukturfeld *s, schachtelungstype *r)
{
    int tiefe, b, c, n, nr, abbruch;
    int y_ok[MAX_TIEFE + 1];

    /* yoben der Elemente IN Bloecken - laeuft NACH layout_kette!
       ANGEPASST AN SDL: y waechst NACH UNTEN, yoben = untere
       Kante. Ebene 0 gehoert layout_kette - hier nur Ebene >= 1 */
    tiefe = 0;
    for (n = 1; n <= MAX_TIEFE; n++) {
        y_ok[n] = 0;
    }
    do {
        /* Ebene 0 gehoert layout_kette - dort KEINE yoben setzen!
           Aber der Abhak-Check (negative Eintraege) MUSS auch auf
           Ebene 0 laufen, sonst wird y_ok der Block-Ebenen nie
           gesetzt und die Schleife haengt endlos               */
        if (tiefe > 0 && y_ok[tiefe] && (*r)[tiefe][0][0] != 0) {
            nr = abs((*r)[tiefe][0][0]);
            /* yoben-Voreinstellungen: erste Reihe UNTER dem Kopf.
               SDL: y waechst abwaerts, yoben = untere Kante.
               Kopf sitzt OBEN im Block (50 px), also liegt die
               Unterkante der ersten Reihe bei:
               Block-Oberkante + Kopf + eigene Hoehe            */
                          
               
		/* art 4/5/6/9/11: Kopf OBEN (ZEILE_H) */
		if ((*s)[nr].art == 4 || (*s)[nr].art == 5 ||
			(*s)[nr].art == 6 || (*s)[nr].art == 9 ||
			(*s)[nr].art == 11) {
			for (c = 1; c <= MAX_PAR; c++) {
				if ((*r)[tiefe][1][c] != 0) {
					(*s)[abs((*r)[tiefe][1][c])].yoben =
						(*s)[nr].yoben - (*s)[nr].hoehe + ZEILE_H
						+ (*s)[abs((*r)[tiefe][1][c])].hoehe;
				}
			}
		}

		/* art 7: 50er Kopfband oben */
		if ((*s)[nr].art == 7) {
			for (c = 1; c <= MAX_PAR; c++) {
				if ((*r)[tiefe][1][c] != 0) {
					(*s)[abs((*r)[tiefe][1][c])].yoben =
					(*s)[nr].yoben - (*s)[nr].hoehe + 50
					+ (*s)[abs((*r)[tiefe][1][c])].hoehe;
				}
			}
		}

		/* art 10: Kopf UNTEN, kein Abzug */
		if ((*s)[nr].art == 10) {
			for (c = 1; c <= MAX_PAR; c++) {
				if ((*r)[tiefe][1][c] != 0) {
					(*s)[abs((*r)[tiefe][1][c])].yoben =
					(*s)[nr].yoben - (*s)[nr].hoehe
					+ (*s)[abs((*r)[tiefe][1][c])].hoehe;
				}
			}
		}             
            
        }
        if ((*r)[tiefe][0][0] == 0) {     /* Ebene unbenutzt      */
            y_ok[tiefe] = 1;
        }

        /* weitere Reihen: STAPELN MIT EIGENER HOEHE!
           Bug 04.10.: alte Formel 'yoben = Vorgaenger-yoben +
           Vorgaenger-hoehe' kollabierte mit dem 0-hohen Strich
           (Reihe 2 bekam die Unterkante des Strichs -> rutschte
           in den Kopf). Richtig: Unterkante = Vorgaenger-
           Unterkante + EIGENE Hoehe (bei gleichhohen Elementen
           identisch, bei variablen Hoehen der entscheidende
           Unterschied)                                          */
        if (tiefe > 0) {
            for (b = 1; b <= MAX_SER; b++) {
                for (c = 1; c <= 10; c++) {
                    if (b != 1 && (*r)[tiefe][b][c] != 0) {
                        (*s)[abs((*r)[tiefe][b][c])].yoben =
                            (*s)[abs((*r)[tiefe][b - 1][c])].yoben
                            + (*s)[abs((*r)[tiefe][b][c])].hoehe;
                    }
                    if ((*r)[tiefe][b][c] < 0) {   /* Blockverweis    */
                        int d = get_tiefe(abs((*r)[tiefe][b][c]), r);
                        y_ok[d] = 1;                /* abhaken         */
                    }
                }
            }
        } else {
            /* Ebene 0: nur Abhak-Check der Blockverweise        */
            for (b = 1; b <= MAX_SER; b++) {
                for (c = 1; c <= 10; c++) {
                    if ((*r)[tiefe][b][c] < 0) {
                        int d = get_tiefe(abs((*r)[tiefe][b][c]), r);
                        y_ok[d] = 1;
                    }
                }
            }
        }

        abbruch = 1;
        for (n = 0; n <= MAX_TIEFE; n++) {
            abbruch = abbruch && y_ok[n];
        }
        tiefe++;
        if (tiefe == MAX_TIEFE + 1) {
            tiefe = 0;
        }
    } while (!abbruch);
}
void layout_kette(strukturfeld *s, schachtelungstype *r)
{
    int par, b, nr;

    /* y = LAUFENDE OBERKANTE (nicht Unterkante!).
       Bug 04.10.: alte Formel 'yoben = y; y += hoehe' addierte
       die HOEHE DES VORGAENGERS - das funktioniert nur bei
       gleichhohen Elementen. Beim Alternativ-Block (hoehe 162)
       lag seine Oberkante dann 50px UEBER dem Vorgaenger und
       unter ihm klaffte ein Loch. Richtig mit variablen Hoehen:
       y ist die naechste FREIE Oberkante; Unterkante (yoben) =
       Oberkante + eigene Hoehe.                              */
    int y = MARGIN + 100 - ZEILE_H;   /* Oberkante Element 1: 144 */

    for (par = 1; par <= 10; par++) {
        y = MARGIN + 100 - ZEILE_H;
        for (b = 1; b <= MAX_SER; b++) {
            nr = (*r)[0][b][par];
            if (nr == 0) break;           /* Spalte zu Ende       */
            nr = abs(nr);
            if ((*s)[nr].art == 0) continue;
            (*s)[nr].yoben = y + (*s)[nr].hoehe;   /* Unterkante */
            y = (*s)[nr].yoben;                     /* naechste
                                                      Oberkante  */
        }
    }
}

void rahmen_zeichnen(strukturfeld *s)
{
    SDL_Rect rahmen;
    int rand = 2;                  /* Abstand Rahmen zu Rechtecken */
    int y_top, y_bot;

    /* Geometrie der Wurzel (Nr. 0) ZENTRAL hier berechnen -
       dann kann sie mit der Kette nie auseinanderlaufen:
       umschliesst alle Verarbeitungen 1..last_nr.
       HOEHEN sind variabel -> aus yoben-Werten ableiten        */
    if (last_nr > 0) {
        /* Rahmen muss ALLE Elemente umschliessen - auch die
           Kinder in Bloecken, die tiefer liegen als das letzte
           Kettenelement. Deshalb Minimum/Maximum ueber alle
           Elemente 1..last_nr suchen                          */
        int i;
        y_top = 0x7FFFFFFF;
        y_bot = 0;
        for (i = 1; i <= last_nr; i++) {
            if ((*s)[i].art == 0 || (*s)[i].yoben == 0) continue;
            if ((*s)[i].yoben - (*s)[i].hoehe < y_top) {
                y_top = (*s)[i].yoben - (*s)[i].hoehe;
            }
            if ((*s)[i].yoben > y_bot) {
                y_bot = (*s)[i].yoben;
            }
        }
        if (y_top == 0x7FFFFFFF) return;   /* nichts zu zeichnen  */

        rahmen.x = (*s)[1].xrechts - (*s)[1].breite - rand;
        rahmen.y = y_top - rand;
        rahmen.w = (*s)[1].breite + 2 * rand;
        rahmen.h = y_bot - y_top + 2 * rand;

        /* NICHT zurueckschreiben nach (*s)[0]!! Das war ein
           Rueckkopplungs-Bug: breite_berechnen laesst die Kinder
           die Wurzel-Geometrie erben - wenn der Rahmen seine
           eigene Aufblendung (breite+4, xrechts+2) in s[0]
           speichert, waechst die Wurzel bei jedem Redraw um
           2px (Texte rutschten nach links). Pascal veraendert
           struktur[0] NIE - der Rahmen ist reine Anzeige.
           s[0].breite/xrechts stehen fest aus init().          */

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderDrawRect(renderer, &rahmen);

        /* Kopfzeile des Struktogramms: leer lassen (kein Text),
           Original schreibt hier ggf. den Namen des UPs          */
    }
}

void struktogramm_zeichnen(strukturfeld *s, schachtelungstype *r)
{
    int art;
    int idx;                        /* LOKALE Schleifenvariable!
                                       KEIN lfd_nr mehr - das ist
                                       global und wird von Dialogen
                                       (dialog_einlesen -> Redraw)
                                       sonst versehentlich zerstoert */
                                       

    /* ZUERST Breiten, dann Hoehen der Bloecke (Original:
       breite_berechnen + hoehe_berechnen in bearbeiten vor
       jedem Zeichnen), dann Position der linearen Kette
       (Ebene 0, gesteuert ueber die Tabelle), DANN yoben der
       Block-Kinder (braucht die Blockposition!), dann Rahmen */
    breite_berechnen(s, r);
    hoehe_berechnen(s, r);
    layout_kette(s, r);
    yoben_berechnen(s, r);

    /* KEIN yoffset-Einfluss mehr hier (Umstellung 17.10. auf
       SDL_RenderSetViewport): die Geometrie in s[] bleibt
       WAHR (unverschoben), das Scrolling macht der Viewport
       beim Aufrufer - damit bleibt auch der BMP-Export immer
       komplett und unabhaengig vom Scroll-Stand          */

    rahmen_zeichnen(s);

    /* WICHTIG: bis last_nr zeichnen (nicht get_last_nr!),
       sonst wird die Wurzel ohne Text uebersprungen            */
    for (idx = 1; idx <= last_nr; idx++) {
        art = (*s)[idx].art;
        if (art == 0) continue;             /* unbenetztes Element */

        switch (art) {
            case 1:  /* Wurzel: Rahmen zeichnet struktogramm_zeichnen
                        bereits am Anfang - hier nichts zu tun     */
                     break;
           case 2:  verarbeitung_zeichnen(s, idx);       break;
            case 3:  unterprogramm_zeichnen(s, idx);    break;
            case 4:  bed_verarb_zeichnen(s, idx);      break;
            case 5:  einf_alternative_zeichnen(s, idx);  break;
            case 6:  mehrf_alternative_zeichnen(s, idx); break;
            case 7:  parallelverarb_zeichnen(s, idx);  break;
            case 8:  abbruchanw_zeichnen(s, idx);      break;
            case 9:  schleife_vorbeding_zeichnen(s, idx); break;
            case 10: schleife_nachbeding_zeichnen(s, idx); break;
            case 11: wiederholung_zeichnen(s, idx);    break;
            case 12: strich_zeichnen(s, idx);         break;
            default: break;                  /* art unbekannt -> nichts */
        }
    }
}
