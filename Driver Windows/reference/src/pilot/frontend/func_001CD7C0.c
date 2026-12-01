typedef struct { int a, b; char *s; int c; } T_001CF710;
extern T_001CF710 D_001CF710[];
extern int D_00096C90, D_00096C94, D_000967EC, D_00096784;
extern unsigned char D_000A801D;
extern char *D_001CF85C, *D_001CF860;
extern char D_001D32F0[], D_001D32F4[];
extern int sprintf();

/* FAKEMATCH: the empty read/write constraint keeps the base-pointer copy that
 * GCC 2.7.2 otherwise propagates away. It emits no instruction itself and
 * preserves e's value. This reconstruction hint is omitted in native ports. */
#ifndef PSX_PC
#define PRESERVE_MENU_BASE(e) __asm__ volatile("" : "+r"(e))
#else
#define PRESERVE_MENU_BASE(e) ((void)0)
#endif
static inline void sel(T_001CF710 *e, int on)
{
    if (on)
        { PRESERVE_MENU_BASE(e); e[8].s = D_001CF85C;  }
    else
        { PRESERVE_MENU_BASE(e); e[8].s = D_001CF860;  }
}

void func_001CD7C0(void)
{
    T_001CF710 *p;
    sprintf(D_001D32F0, "%d", D_00096C94 / 100 + 100);
    sprintf(D_001D32F4, "%d", D_00096C90 / 100 + 100);
    p = D_001CF710;
    p[4].s = D_001D32F0;
    p[2].s = D_001D32F4;
    if (D_000A801D & 4) {
        sel(p, D_000967EC);
    } else {
        D_000967EC = 0;
        D_001CF710[8].s = D_001CF860;
    }
    p = D_001CF710;
    if (D_00096784)
        p[6].s = D_001CF85C;
    else
        p[6].s = D_001CF860;
}
