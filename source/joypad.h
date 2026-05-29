#ifndef JOYPAD_H
#define JOYPAD_H

#include <stdbool.h>
#include <SDL.h>

typedef struct joypad Joypad;

struct joypad {
    int start;
    int select;

    int a;
    int b;

    int up;
    int down;
    int left;
    int right;
};

void joypadInit(Joypad *joypad);
void keyDown(Joypad *joypad, SDL_Keycode key);
void keyUp(Joypad *joypad, SDL_Keycode key);
uint8_t joypadRead(Joypad *joypad, uint8_t value);

#endif