/* FAKEMATCH: GCC 2.7.2 register and scheduling constraints preserve the original
 * late right-edge constant and dead y-0x80 calculation. Every asm template is
 * empty: no original machine instructions are inserted. The constraints are
 * disabled for PSX_PC/native builds, which use ordinary C behavior.
 */
#ifndef PSX_PC
#define FACE_REG(name) __asm__(name)
#define FACE_KEEP(v) __asm__ volatile("" : : "r"(v))
#define FACE_MASK(v) __asm__("" : "=r"(v) : "0"(v))
#define FACE_FIELDS(p, r, code, low) \
    __asm__("" : "=m"((p)->tag) : "m"((p)->tag), "r"(r), "r"(code), "r"(low))
#else
#define FACE_REG(name)
#define FACE_KEEP(v) ((void)0)
#define FACE_MASK(v) ((void)0)
#define FACE_FIELDS(p, r, code, low) ((void)0)
#endif
/* Credits: draw face picture n at height y (copy of the template POLY_FT4 D_001E2790[n]) */
typedef struct { unsigned addr:24; unsigned len:8; } P_TAG;
typedef union { P_TAG b; unsigned word; } WORD;
typedef struct { char *primptr; unsigned long *ot; } DB;
typedef struct {
    unsigned long tag;
    unsigned char r0, g0, b0, code;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short pad1;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short pad2;
} POLY_FT4;

extern DB *current;
extern POLY_FT4 D_001E2790[];
extern int D_001F3810[];
extern void func_001E0BE8(int x, int y, int face, int shade);
extern void func_001E0B0C(int x, int y);

int func_001E0F1C(int face, int y)
{
    POLY_FT4 *p;
    int ty;
    int shade;
    int x;
    int c;
    register int r FACE_REG("v1");
    register int code FACE_REG("v0");
    register unsigned low FACE_REG("a1");
    register unsigned high;

    if (y + 0x48 < 0x30)
        return 0;
    ty = y - 0x80;
    FACE_KEEP(ty);
    shade = 0xB0 - y;
    if (shade < 0)
        shade = 0;
    else if (shade > 0x28)
        shade = 0x28;
    if (D_001F3810[face] == 9)
        func_001E0BE8(0x15E, y, face, shade);

    x = 0x15E;

    c = 0x80;
    p = (POLY_FT4 *)current->primptr;
    *p = D_001E2790[face];
    low = 0xFFFFFF;
    high = 0xFF000000;

    FACE_MASK(low);
    code = 9;
    ((P_TAG *)p)->len = code;
    code = 0x2E;
    r = 0x1AE;
    FACE_FIELDS(p, r, code, low);
    p->code = code;
    p->y3 = p->y2 = y + 0x40;
    p->r0 = c;
    p->g0 = c;
    p->b0 = c;
    p->x0 = x;
    p->y0 = y;
    p->x1 = r;
    p->y1 = y;
    p->x2 = x;
    p->x3 = r;
    ((WORD *)p)->word = (((WORD *)p)->word & high) | (((WORD *)&current->ot[3])->word & low);
    ((WORD *)&current->ot[3])->word = (((WORD *)&current->ot[3])->word & high) | ((unsigned long)p & low);
    current->primptr += sizeof(POLY_FT4);
    func_001E0B0C(0x15E, y);
    return 1;
}

#undef FACE_REG
#undef FACE_KEEP
#undef FACE_MASK
#undef FACE_FIELDS
