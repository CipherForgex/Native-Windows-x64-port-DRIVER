#ifndef D1_KEYBOARD_H
#define D1_KEYBOARD_H
#ifdef __cplusplus
extern "C" {
#endif
int PC_SetDrivingInput(int mode);
unsigned short PC_WindowsKeyboard(const unsigned char *keys);
#ifdef __cplusplus
}
#endif
#endif
