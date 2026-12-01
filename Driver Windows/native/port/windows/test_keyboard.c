#include "d1_keyboard.h"
#include <SDL_scancode.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned char keys[SDL_NUM_SCANCODES];
static unsigned press(int key) {
    memset(keys, 0, sizeof(keys)); keys[key] = 1;
    return (unsigned short)~PC_WindowsKeyboard(keys);
}
int main(void) {
    PC_SetDrivingInput(0);
    assert(press(SDL_SCANCODE_W) == 0x10);
    assert(press(SDL_SCANCODE_S) == 0x40);
    assert(press(SDL_SCANCODE_RETURN) == 0x4000);
    assert(press(SDL_SCANCODE_BACKSPACE) == 0x1000);
    assert(press(SDL_SCANCODE_ESCAPE) == 0x1000);
    assert(press(SDL_SCANCODE_SPACE) == 0);
    assert(PC_SetDrivingInput(1) == 0);
    assert(press(SDL_SCANCODE_W) == 0x4000);
    assert(press(SDL_SCANCODE_S) == 0x8000);
    assert(press(SDL_SCANCODE_UP) == 0x4000);
    assert(press(SDL_SCANCODE_SPACE) == 0x2000);
    assert(press(SDL_SCANCODE_LSHIFT) == 0x1000);
    assert(press(SDL_SCANCODE_ESCAPE) == 8);
    press(SDL_SCANCODE_W); keys[SDL_SCANCODE_A] = 1;
    assert((unsigned short)~PC_WindowsKeyboard(keys) == 0x4080);
    assert(PC_SetDrivingInput(2) == 1);
    assert(press(SDL_SCANCODE_W) == 0x10);
    assert(press(SDL_SCANCODE_RETURN) == 0x4000);
    assert(press(SDL_SCANCODE_ESCAPE) == 8);
    PC_SetDrivingInput(1);
    assert(press(SDL_SCANCODE_W) == 0x4000);
    press(SDL_SCANCODE_RETURN); keys[SDL_SCANCODE_LALT] = 1;
    assert((unsigned short)~PC_WindowsKeyboard(keys) == 0);
    PC_SetDrivingInput(0);
    assert((unsigned short)~PC_WindowsKeyboard(keys) == 0);
    assert(press(SDL_SCANCODE_KP_ENTER) == 0x4000);
    puts("Windows driving, menu and pause keyboard mappings passed.");
    return 0;
}
