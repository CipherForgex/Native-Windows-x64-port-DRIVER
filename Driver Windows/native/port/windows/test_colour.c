#include <assert.h>
#include <stdio.h>
typedef struct { unsigned char r,g,b,pad; int value,flags; } BAND;
typedef struct { unsigned char r,g,b; } COL;
extern void SetColourByValue(BAND *,int,COL *);
int d1_test_colour(void) {
    /* A zero-valued guard reproduces the x64 padding that caused 0/0. */
    BAND stops[]={{0,0,0,0,0,0},{0,255,0,0,0,0},{255,0,0,0,4096,0}};
    COL c;
    SetColourByValue(stops+1,0,&c);
    assert(c.r==0 && c.g==255 && c.b==0);
    SetColourByValue(stops+1,2048,&c);
    assert(c.r==127 && c.g==127 && c.b==0);
    SetColourByValue(stops+1,4096,&c);
    assert(c.r==255 && c.g==0 && c.b==0);
    puts("PASS: actual game colour interpolation at first, middle and final stops");
    return 0;
}
