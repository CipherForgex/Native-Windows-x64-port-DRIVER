#include "d1_keyboard.h"
#include <SDL_scancode.h>
/* 0: frontend, 1: driving, 2: pause menu. */
static int input_mode;
int PC_SetDrivingInput(int mode) {
    int old = input_mode;
    input_mode = mode;
    return old;
}
unsigned short PC_WindowsKeyboard(const unsigned char *k) {
    unsigned b = 0;
    if (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]) b |= 0x80;
    if (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) b |= 0x20;
    if (input_mode == 1) {
        if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) b |= 0x4000;
        if (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN]) b |= 0x8000;
        if (k[SDL_SCANCODE_SPACE]) b |= 0x2000;
        if (k[SDL_SCANCODE_LSHIFT]) b |= 0x1000;
        if ((k[SDL_SCANCODE_RETURN] && !k[SDL_SCANCODE_LALT] && !k[SDL_SCANCODE_RALT]) || k[SDL_SCANCODE_ESCAPE]) b |= 8;
    } else {
        if (k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP]) b |= 0x10;
        if (k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN]) b |= 0x40;
        if ((k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER]) && !k[SDL_SCANCODE_LALT] && !k[SDL_SCANCODE_RALT]) b |= 0x4000;
        if (k[SDL_SCANCODE_BACKSPACE]) b |= 0x1000;
        if (k[SDL_SCANCODE_ESCAPE]) b |= input_mode == 2 ? 8 : 0x1000;
    }
    /* Preserve the original port's face-button shortcuts. */
    if (k[SDL_SCANCODE_C]) b |= 0x4000;
    if (k[SDL_SCANCODE_X]) b |= 0x8000;
    if (k[SDL_SCANCODE_V]) b |= 0x2000;
    if (k[SDL_SCANCODE_Z]) b |= 0x1000;
    if (k[SDL_SCANCODE_Q]) b |= 0x400;
    if (k[SDL_SCANCODE_E]) b |= 0x800;
    if (k[SDL_SCANCODE_R]) b |= 0x100;
    if (k[SDL_SCANCODE_F]) b |= 0x200;
    if (k[SDL_SCANCODE_TAB]) b |= 1;
    return (unsigned short)~b;
}
