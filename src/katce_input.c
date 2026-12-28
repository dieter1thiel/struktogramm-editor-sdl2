// katce_input.c
#include "katce_input.h"
#include <stdio.h>

bool IsKeyPressed(SDL_Keycode key) {
    const Uint8 *state = SDL_GetKeyboardState(NULL);
    return state[SDL_GetScancodeFromKey(key)];
}

void GetMousePosition(int *x, int *y) {
    SDL_GetMouseState(x, y);
}

Uint32 GetMouseButtons() {
    return SDL_GetMouseState(NULL, NULL);
}
