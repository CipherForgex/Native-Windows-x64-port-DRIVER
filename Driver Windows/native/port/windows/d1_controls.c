#include "d1_port.h"
#include "frontend.h"
#include <stdio.h>
extern void func_000514E0(void);
extern void func_001C19C4(void);
extern void func_001C1BD4(MENU_TEXT *);
extern void func_001C11E4(void);
extern void func_001C2114(int, MENU_TEXT *, int);
extern unsigned short D_00097538;
void PC_WindowsControls(void) {
    static const char *lines[] = {
        "Windows Controls",
        "W / UP       Accelerate",
        "S / DOWN     Brake / Reverse",
        "A / D        Steer Left / Right",
        "SPACE        Handbrake",
        "LEFT SHIFT   Burnout",
        "ESC          Pause / Resume",
        "Menus: WASD or Arrow Keys",
        "ENTER: Confirm   BACKSPACE: Back",
        "Press ENTER or BACKSPACE to return"
    };
    MENU_TEXT rows[11] = {0};
    int i;
    for (i = 0; i < 10; ++i) {
        rows[i].x = 40; rows[i].y = 90 + i * 32;
        rows[i].font = 0; rows[i].text = D1_ENCODE(lines[i]);
        rows[i].col.r = rows[i].col.g = rows[i].col.b = 255;
    }
    func_001C2114(0, rows, 1);
    fprintf(stderr, "[controls] Windows keyboard screen opened\n");
    /* Consume the opening press; the game input routine tracks rising edges. */
    func_000514E0();
    do {
        func_001C19C4();
        func_001C1BD4(rows);
        func_001C11E4();
        func_000514E0();
    } while (!(D_00097538 & 0x50));
    func_001C2114(0, rows, 0);
    fprintf(stderr, "[controls] Windows keyboard screen closed\n");
}
