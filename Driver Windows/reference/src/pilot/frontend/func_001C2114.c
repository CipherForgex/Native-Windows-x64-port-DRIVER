/* FAKEMATCH: the nonzero-mode rectangle helper fixes its two masks to the
 * original call-clobbered registers, preventing GCC 2.7.2 from hoisting them
 * across callbacks. These are compiler register hints, not emitted assembly.
 * Native ports omit the register bindings. Full FRONTEND.BIN link verified. */
#ifndef PSX_PC
#define MATCH_MASK_REG(name) __asm__(name)
#else
#define MATCH_MASK_REG(name)
#endif
typedef struct { unsigned addr:24; unsigned len:8; } P_TAG;
typedef struct { unsigned int tag; unsigned char r0, g0, b0, code; short x0, y0, x1, y1, x2, y2, x3, y3; } PF4;
typedef struct { unsigned int *p; unsigned int **ot; } DB;
typedef struct { unsigned char r, g, b, cd; } CVEC;
typedef struct { short a, b; char c, d; short e; int f; int g; } E_001C1BD4;
extern int D_001CDE88, D_001CDE8C, D_001CDE5C;
extern DB *current;
extern void memset();
extern void SetDispMask();
extern void func_001C11E4();
extern void func_001C18AC();
extern void func_001C19C4();
extern void func_001C49C8();
extern void func_001C5EE0();
extern void func_000E7350();
extern void func_000E6F14();
extern void func_000E6F98();

static inline void func_001C2014(int x, int y, CVEC *c, int w, int h, int z)
{
    char pad[32];
    PF4 *p;
    x += D_001CDE88;
    y += D_001CDE8C;
    p = (PF4 *)current->p;
    ((unsigned char *)p)[3] = 5;
    p->y0 = y;
    p->y1 = y;
    ((unsigned char *)p)[7] = 0x29;
    p->x0 = x;
    p->x1 = x + w;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->r0 = c->r;
    p->g0 = c->g;
    p->b0 = c->b;
    ((P_TAG *)p)->addr = ((P_TAG *)current->ot[z])->addr;
    ((P_TAG *)current->ot[z])->addr = (unsigned)p;
    current->p += 6;
}

typedef union { P_TAG b; unsigned word; } P_WORD;
static inline void func_alternate(int x, int y, CVEC *c, int w, int h, int z)
{
    char pad[32];
    register unsigned mask MATCH_MASK_REG("a3") = 0xFFFFFF;
    register unsigned upper MATCH_MASK_REG("t1") = 0xFF000000;
    PF4 *p;
    x += D_001CDE88;
    y += D_001CDE8C;
    p = (PF4 *)current->p;
    ((unsigned char *)p)[3] = 5;
    p->y0 = y;
    p->y1 = y;
    ((unsigned char *)p)[7] = 0x29;
    p->x0 = x;
    p->x1 = x + w;
    p->x2 = x;
    p->y2 = y + h;
    p->x3 = x + w;
    p->y3 = y + h;
    p->r0 = c->r;
    p->g0 = c->g;
    p->b0 = c->b;
    ((P_WORD *)p)->word = (((P_WORD *)p)->word & upper) | (((P_WORD *)current->ot[z])->word & mask);
    ((P_WORD *)current->ot[z])->word = (((P_WORD *)current->ot[z])->word & upper) | ((unsigned)p & mask);
    current->p += 6;
}

static inline void func_001C1BD4(E_001C1BD4 *p)
{
    E_001C1BD4 *q = p;
    func_000E7350();
    while (q->f != 0) {
        func_000E6F14(q->a, q->b, q->c, q->d, &q->g);
        func_000E6F98(q->f);
        q++;
    }
}

void func_001C2114(int unused, E_001C1BD4 *tbl, int mode)
{
    CVEC col;
    int h;
    int done;
    int i;

    memset(&col, 0, 4);
    done = 0;
    h = 1;
    if (mode == 0) {
        do {
            func_001C2014(0, 0, &col, 320, h, 1);
            func_001C2014(0, 512 - h, &col, 320, h, 1);
            h += 48;
            if (h >= 256) done = 1;
            func_001C11E4();
        } while (!done);
        SetDispMask(0);
    } else {
        h = 256;
        i = 0;
        SetDispMask(0);
        do {
            if (i == 2) SetDispMask(1);
            switch (D_001CDE5C) {
            case 1:
                func_001C18AC();
                break;
            case 2:
                func_001C19C4();
                func_001C49C8();
                break;
            case 3:
                func_001C19C4();
                func_001C5EE0();
                break;
            case 4:
            case 5:
            case 6:
                func_001C19C4();
                break;
            }
            func_alternate(0, 0, &col, 320, h, 1);
            func_alternate(0, 512 - h, &col, 320, h, 1);
            if (tbl) func_001C1BD4(tbl);
            if (i >= 3) h -= 48;
            i++;
            if (h <= 0) done = 1;
            func_001C11E4();
        } while (!done);
    }
}
