// katce_input.h
#ifndef KATCE_INPUT_H
#define KATCE_INPUT_H

#include "SDL.h"
#include <stdbool.h>

// Wartet auf einen Tastendruck
void ReadKey();

// Überprüft, ob eine Taste gedrückt ist
bool IsKeyPressed(SDL_Keycode key);

// Gibt die aktuelle Mausposition zurück
void GetMousePosition(int *x, int *y);

// Gibt den Status der Maustasten zurück
Uint32 GetMouseButtons();

#endif // KATCE_INPUT_H
