#include "joypad.h"

void joypadInit(Joypad *joypad) {
    joypad->start = 1;
    joypad->select = 1;

    joypad->a = 1;
    joypad->b = 1;

    joypad->up = 1;
    joypad->down = 1;
    joypad->left = 1; 
    joypad->right = 1;
}

void keyDown(Joypad *joypad, SDL_Keycode key) {
    switch (key) {
        case SDLK_RETURN:
            joypad->start = 0;
            break;
        case SDLK_BACKSPACE:
            joypad->select = 0;
            break;

        case SDLK_x:
            joypad->a = 0;
            break;
        case SDLK_z:
            joypad->b = 0;
            break;

        case SDLK_UP:
            joypad->up = 0;
            break;
        case SDLK_DOWN:
            joypad->down = 0;
            break;
        case SDLK_LEFT:
            joypad->left = 0;
            break;
        case SDLK_RIGHT:
            joypad->right = 0;
            break;
    }
}

void keyUp(Joypad *joypad, SDL_Keycode key) {
    switch (key) {
        case SDLK_RETURN:
            joypad->start = 1;
            break;
        case SDLK_BACKSPACE:
            joypad->select = 1;
            break;

        case SDLK_x:
            joypad->a = 1;
            break;
        case SDLK_z:
            joypad->b = 1;
            break;

        case SDLK_UP:
            joypad->up = 1;
            break;
        case SDLK_DOWN:
            joypad->down = 1;
            break;
        case SDLK_LEFT:
            joypad->left = 1;
            break;
        case SDLK_RIGHT:
            joypad->right = 1;
            break;
    }
}

uint8_t joypadRead(Joypad *joypad, uint8_t value) {
    if ((value & 0x20) == 0) { // select buttons
        return (value & 0xF0) | (joypad->start << 3) | (joypad->select << 2) | (joypad->b << 1) | (joypad->a << 0);
    }
    else if ((value & 0x10) == 0) { // select d-pad
        return (value & 0xF0) | (joypad->down << 3) | (joypad->up << 2) | (joypad->left << 1) | (joypad->right << 0);
    }
    else {
        return (value & 0xF0) | 0x0F;
    }
}