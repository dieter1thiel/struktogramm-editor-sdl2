// main.c
#include <SDL.h>
#include <SDL_ttf.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "struktogramm.h"
#include "globals.h"

#ifdef __ANDROID__
	#include <android/log.h>
    #define main SDL_main        /* Android: SDL-Einstiegspunkt  */
#endif

// ======================
// Globale Variablen
// (JEDE nur EINMAL - extern-Deklarationen stehen in globals.h)
// ======================
SDL_Window *window = NULL;
SDL_Renderer *renderer = NULL;
TTF_Font *font = NULL;
TTF_Font *font_hi = NULL;     /* Supersampling-Font, nur Android belegt ihn */
int fenster_hoehe = WINDOW_HEIGHT;   /* logische Hoehe, geraeteadaptiv */
int text_groesse = 24;            /* Schriftgroesse in Pixel */
int y_offset = 0;
int choice = 0;
int akt_tiefe = 0;
int lfd_nr = 0;
int last_nr = 0;
int last_tiefe = 0;               /* vorher in der Pascal-VAR-Zeile */
int ser = 1, par = 1;             /* Einfuegeposition (Tabelle) */
int nach_laden_bearbeiten = 0;    /* Laden -> direkt Bearbeiten */
int ftaste = 0;
int index_sichtbar = 1;           /* Indexzahlen an (1) / aus (0) */
int strich_next = 0;
/* main.c, bei den anderen globalen Definitionen: */
int   zoom_aktiv = 0;      /* 0 = normal, 1 = Lesemodus 1,5x          */
float zoom_faktor = (float)WINDOW_WIDTH / (WINDOW_WIDTH - 2 * MARGIN);


strukturfeld s;                   /* die war schon unverdoppelt */
schachtelungstype r;

// =========================================== 
//Definitionen fuer den Typ der Verarbeitung:
// ===========================================
//(art 1) - Rahmen
//(art 2) - einfache Verarbeitung 
//(art 3) - Unterprogramm 
//(art 4) - Bedingte Verarbeitung 
//(art 5) - Einfache Alternative 
//(art 6) - Mehrfache Alternative 
//(art 7) - Parallelverarbeitung 
//(art 8) - Abbruchanweisung 
//(art 9) - Vorbedingte Schleife 
//(art 10) - Nachbedingte Schleife 
//(art 11) - Wiederholung ohne Bedingung 
//(art 12) - Strich 


void alles_zuruecksetzen(strukturfeld *s, schachtelungstype *r)
{
    int i, t;
    last_nr = 0;
    last_tiefe = 0;
    akt_tiefe = 0;
    lfd_nr = 0;
    ser = 0; par = 0;
    choice = 0;
    zoom_aktiv = 0;
    y_offset = 0;
    
    strich_next = MAX_STRUKTUR;   /* siehe unten - Static muss raus! */

    for (i = 0; i < MAX_STRUKTUR; i++) {          /* s[] komplett leeren */
        (*s)[i].art = 0;
        (*s)[i].hoehe = 0;
        (*s)[i].nr[0] = '\0';
        (*s)[i].text[0] = '\0';
        /* ggf. breite/xrechts/yoben mit nullen, je nach struct */
    }
    for (t = 0; t <= MAX_TIEFE; t++) {             /* r[] alle Ebenen */
        null_feld(t, r);
    }
        /* --- Startverarbeitung: immer EINE einfache Verarb an Platz 1,
           sonst lassen sich Blockstrukturen nicht oeffnen (Dieter
           1.12.: Abweisung nervt bei leerem Struktogramm)      */
    (*s)[1].art = 2;
    (*s)[1].hoehe = ZEILE_H;
    sprintf((*s)[1].nr, "%d", 1);
	strcpy((*s)[1].text, "Initialisierung");
    (*r)[0][0][0] = 0;               /* Wurzel bleibt Element 0 (art 1) */
    (*r)[0][1][0] = 1;               /* lineare Kette: EINE Spalte      */
    (*r)[0][1][1] = 1;               /* erstes Kettenglied = Element 1  */
    (*r)[0][0][1] = 1;               /* eine Reihe                      */

    last_nr = 1;
}


// ======================
// Hauptfunktion bearbeiten
// ======================
void bearbeiten(strukturfeld *s, schachtelungstype *r) {

    
    
    /* NUR initialisieren, wenn noch KEIN Struktogramm da ist!
       (Bug 13.10.: das bedingungslose Reset ausradierte nach
       dem Laden das gerade geladene Struktogramm -> F6 zeigte
       immer ein leeres Bild)                                  */
    if (last_nr == 0 && (*s)[1].art == 0) {
        (*s)[0].art = 1;                  /* 1 = rahmen            */

        (*r)[0][1][1] = 0;
        (*r)[0][0][1] = 1;

        last_nr      = 0;
        last_tiefe   = 0;
        akt_tiefe    = 0;
    }	
    
    do { 		

        ClearDevice(WHITE);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

        scroll_viewport_setzen();          /* statt des lv/sx/sy- */
                                          /* Blocks             */
        struktogramm_zeichnen(s, r);
        rahmen_zeichnen(s);

        scroll_viewport_zurueck();        /* statt SetLogicalSize */
        hidemenue();
        bearbeiten_info();
        SDL_RenderPresent(renderer);



        choice = wahl();

        switch (choice) {
            case 1:  // F1
				text_eingeben(s, r, 0);
				//struktogramm_zeichnen(s);   /* redundant - zeichnet am
				 //   Schleifenende der Neuzeichnen-Block mit korrekter
				 //   Hoehe (sonst h=0 im ersten Frame) */
                /* text_einlesen entfaellt - durch dialog_einlesen ersetzt */
                break;
            case 2:  // F2
                verarbeitung_eingeben(s, r, 0);
#ifdef DEBUG
                printf("vor Zeichnen\n");
#endif
                //verarbeitung_zeichnen(s);               
                break;
            case 3:  // F3
				struktur_ausgeben(s);
				monitor(s,r);
				break;
            case 4:  // F4
                alternativen_eingeben(s, r,1);
                break;
            case 5:  // F5
                Parallelverarb_eingeben(s, r,1);
                break;
            case 7:  // F7
                schleife_eingeben(s, r,1);
                break;
            case 8:  // F8
                up_v_tausch(s, r, 0);
                break;
            case 9:  // F9
                loeschen(s, r, 0);
                break;
            case 11:  // F11 - Drucken
                drucken(s, r);
                break; 
            case 20:   /* Scroll-Button "hoch" - wie UP_ARROW */
                y_offset_plus(s);
                break;
            case 21:   /* Scroll-Button "ab" - wie DOWN_ARROW */
                y_offset_minus(s);
                break;              
            case 24:   /* Zoombox: Lesemodus an/aus */
                zoom_aktiv = !zoom_aktiv;
                y_offset = 0;          /* sauberer Start vertikal */
                break;
            case 72:  // UP_ARROW
                y_offset_plus(s);
                break;
            case 80:  // DOWN_ARROW
                y_offset_minus(s);
                break;
            case 'g':  /* G - GROSSE Schrift */
				text_groesse = 16;
				if (font) TTF_CloseFont(font);
				#ifdef __ANDROID__
					font = TTF_OpenFont("DejaVuSans.ttf", text_groesse);
					if (font_hi) TTF_CloseFont(font_hi);
						font_hi = TTF_OpenFont("DejaVuSans.ttf", 2 * text_groesse);  /* 32 pt */
				#else
					font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", text_groesse);
				#endif
				break;
			case 'k':  /* K - KLEINE Schrift */
				text_groesse = 12;
				if (font) TTF_CloseFont(font);
				#ifdef __ANDROID__
					font = TTF_OpenFont("DejaVuSans.ttf", text_groesse);
					if (font_hi) TTF_CloseFont(font_hi);
					font_hi = TTF_OpenFont("DejaVuSans.ttf", 2 * text_groesse);  /* 24 pt */
				#else
					font = TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", text_groesse);
				#endif
				break; 

            case 'i':  // i - Indexzahlen ein/aus (Toggle)
                if (index_sichtbar) {
                    zahlen_loeschen(s);
                    index_sichtbar = 0;
                } else {
                    zahlen_einfuegen(s);
                    index_sichtbar = 1;
                }
                break;   
                
        }

        /* --- Aktion ausgefuehrt -> zurueck zum Schleifenanfang,
               dort wird komplett neu gezeichnet und presented.
               KEIN zusaetzlicher Block hier - der Clear am Anfang
               wuerde das Bild ohnehin gleich wieder loeschen. --- */
#ifdef DEBUG
		printf("Choice: %d\n", choice);
#endif
    } while (choice != 10);  
}
/* ---------- STARTBILD (Splash) ----------
   Zeigt startbild.bmp zentriert im Fenster, im Fussbereich
   den Titel. Beliebige Taste -> weiter. Fehlt die Datei oder
   schlaegt das Laden fehl: KEIN Fehler, direkt weiter      */
void startbild(void)
{
    SDL_Surface *bild = SDL_LoadBMP("startbild.bmp");
    SDL_Texture *textur;
    SDL_Event e;

    if (bild == NULL) {
        return;                     /* kein Bild -> sofort weiter */
    }
    textur = SDL_CreateTextureFromSurface(renderer, bild);
    SDL_FreeSurface(bild);
    if (textur == NULL) {
        return;
    }

        /* WEISSER GRUND + KOPFBAND oben mit Titel (Dieter 19.10.:
       Beschriftung gehoert OBEN, Bild darunter)                 */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    {
        SDL_Rect kopf = { 0, 0, WINDOW_WIDTH, 70 };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &kopf);
        RenderText("Struktogramm-Editor", 10, 20, BLACK, font);
        RenderText("Beliebige Taste druecken ...", 
                   WINDOW_WIDTH - 330, 20, BLACK, font);
        RenderText("RETRO-V1.0 von Atari ST - 1989", 10, 70, BLACK, font);
        RenderText("Autor: Dieter Thiel, Meschede 1989, Diplomarbeit", 10, 90, BLACK, font);
        RenderText("Build: " __DATE__ " " __TIME__, 10, 110, BLACK, font);
    }

    /* Bild im BEREICH UNTERHALB des Kopfbands, zentriert
       und skaliert (Seitenverhaeltnis bleibt)                  */
    {
        int tw, th;
        SDL_QueryTexture(textur, NULL, NULL, &tw, &th);
        int raum_h = WINDOW_HEIGHT - 70;   /* Platz unterm Kopf  */
        float skal = 1.0f;
        if (tw > WINDOW_WIDTH || th > raum_h) {
            float sx = (float)WINDOW_WIDTH / tw;
            float sy = (float)raum_h / th;
            skal = (sx < sy) ? sx : sy;
        }
        tw = (int)(tw * skal);
        th = (int)(th * skal);
        {
            SDL_Rect ziel = { (WINDOW_WIDTH - tw) / 2,
                             70 + (raum_h - th) / 2,
                             tw, th };
            SDL_RenderCopy(renderer, textur, NULL, &ziel);
        }
    }
    SDL_RenderPresent(renderer);
    SDL_DestroyTexture(textur);

   /* Warten auf beliebige Taste (oder Fenster schliessen)   */
    {
        int weiter = 0;
        while (!weiter) {
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_KEYDOWN || e.type == SDL_QUIT ||
                    e.type == SDL_FINGERDOWN || e.type == SDL_MOUSEBUTTONDOWN) {
                    weiter = 1;
                }
            }
            SDL_Delay(10);
        }
    }   
}

// Hauptfunktion
int main(int argc, char *argv[])
{
    (void)argc;    /* unbenutzt, aber Teil der vorgeschriebenen Signatur */
    (void)argv;	
    
	memset(s, 0, sizeof(s));       /* <string.h> bzw. <string.h>*/
    memset(r, 0, sizeof(r));

    /* Wurzel-Geometrie wie Pascal-init (struktur[0].breite=1650):
       s[0] ist die WURZEL der Ebene 0 - breite_berechnen laesst
       alle Elemente der linearen Kette diese Werte erben. Ohne
       diese Initialisierung (memset->0) schrumpfen alle Kinder
       auf Breite 0 und wandern aus dem Fenster!               */
    s[0].art     = 1;                       /* Rahmen-Wurzel      */
    s[0].breite  = WINDOW_WIDTH - 2 * MARGIN;
    s[0].xrechts = MARGIN + s[0].breite;
    

	
    // SDL2 und SDL2_ttf initialisieren
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init Error: %s\n", SDL_GetError());
        return 1;
    }

    if (TTF_Init() != 0) {
        fprintf(stderr, "TTF_Init Error: %s\n", TTF_GetError());
        SDL_Quit();
        return 1;
    }

    // Fenster und Renderer erstellen
    #ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "Portrait");
    #else
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");   
	#endif
    window = SDL_CreateWindow(
        "Struktogramm-Editor",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow Error: %s\n", SDL_GetError());
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
	
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        fprintf(stderr, "SDL_CreateRenderer Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");  /* Zoom-Text weicher */



#ifdef __ANDROID__
    {   int ww = 0, wh = 0;
        SDL_GetWindowSize(window, &ww, &wh);
        
        if (ww > 0 && wh > 0) {
            int h = (int)(((long long)WINDOW_WIDTH * wh) / ww);
            if (h > WINDOW_HEIGHT) fenster_hoehe = h;
            
        }   
        LOGI("fenster_hoehe=%d (Fenster %dx%d)", fenster_hoehe, ww, wh);
    }
#endif
    SDL_RenderSetLogicalSize(renderer, WINDOW_WIDTH, fenster_hoehe);

    
	#ifdef __ANDROID__
		font     = LoadFont("DejaVuSans.ttf", 16);
		font_hi  = LoadFont("DejaVuSans.ttf", 32);   /* nur Tablet! */
	#else
		font     = LoadFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 16);
		font_hi  = NULL;                             /* PC: ganz normal */
	#endif
    
        if (!font) {
            fprintf(stderr, "Fehler: Keine Schriftart verfuegbar\n");
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            TTF_Quit();
            SDL_Quit();
            return 1;
    }  
    
     /* BEIDE Double-Buffer initialisieren: RenderClear füllt nur den
       AKTIVEN Backbuffer - nach dem Present ist der andere noch
       uninitialisiert (schwarz beim allerersten Dialog-Draw!) */
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);    
       
    alles_zuruecksetzen(&s,&r);
    startbild();
	ClearDevice(WHITE);
	projekt_info();
	SDL_RenderPresent(renderer);
	
    // Hauptschleife
    do  {
 		ftaste = wahl(); // Tastendruck abfragen
 		ClearDevice(WHITE);
 		SDL_RenderClear(renderer);   
        switch (ftaste) {
			case 6:
                bearbeiten(&s, &r);
                ClearDevice(WHITE);
                //SDL_RenderClear(renderer);
                projekt_info();
                break;      /* KEIN Present hier! Schleifenende presentet */
            case 7:
                laden(&s, &r);
                /* Nach erfolgreichem Laden DIREKT in den
                   Bearbeiten-Modus (Dieter 14.10.) - laden()
                   setzt nach_laden_bearbeiten=1; F10 (choice==10)
                   aus bearbeiten() kehrt normal hierher zurueck */
                if (nach_laden_bearbeiten) {
                    nach_laden_bearbeiten = 0;   /* Flag zuruecksetzen */
                    ClearDevice(WHITE);
                    //SDL_RenderClear(renderer);
                    bearbeiten(&s, &r);
                    /* zurueck aus bearbeiten: Projektmenue zeigen */
                    ClearDevice(WHITE);
                    //SDL_RenderClear(renderer);
                    projekt_info();
                    //SDL_RenderPresent(renderer);
                }
                else {
						ClearDevice(WHITE);
						projekt_info();        /* bei Lade-Fehler Menü neu zeichnen! */
				}
                
                break;   
            case 8:
					sichern(&s, &r);
					ClearDevice(WHITE);
					//SDL_RenderClear(renderer);
					projekt_info();
				break;      /* KEIN Present hier! Schleifenende presentet */

            default:
				projekt_info();
        }
        SDL_RenderPresent(renderer);
        //ftaste = wahl(); // Tastendruck abfragen
       //ClearDevice(WHITE);
    }while((ftaste != 1)&&(ftaste != 97));

    // Aufraeumen
    TTF_CloseFont(font);
    TTF_CloseFont(font_hi);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();

    return 0;
}
