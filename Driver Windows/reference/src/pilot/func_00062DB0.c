/* FAKEMATCH: MIPS compiler register-allocation hints, 2026-12-01.
 * Empty constraints emit no instructions. They preserve the original allocator's
 * choices for the slot offset and map-coordinate temporaries. Android/PC builds
 * use ordinary C locals and omit these compiler-only hints.
 */
#if defined(__mips__) && !defined(PSX_PC)
#define D1_MATCH_REG(reg) __asm__(reg)
#define D1_MATCH_KEEP(value) __asm__("" : "=r"(value) : "0"(value))
#else
#define D1_MATCH_REG(reg)
#define D1_MATCH_KEEP(value) ((void)0)
#endif
typedef struct {
    char pad0[0xC8];
    int x;          /* 0xC8 */
    char pad1[4];
    int z;          /* 0xD0 */
    char pad2[0xF8 - 0xD4];
    int ang;        /* 0xF8 */
    char pad3[0x108 - 0xFC];
    int len;        /* 0x108 */
    char pad4[396 - 0x10C];
} CAR;
typedef struct {
    unsigned char b0;
    unsigned char active;
    char pad[3];
    unsigned char id;
    char pad2[80 - 6];
} SLOT;
typedef struct {
    int pad[2];
    int x;
    int z;
} CAM;
typedef struct { unsigned char c[4]; } CELL;
typedef struct {
    int id;
    int pad[0x13];
    int x;      /* 0x50 */
    int z;      /* 0x54 */
} MAP;

extern long long D_00098950;
extern CAR D_0009B230[];
extern CAM D_0009E714;
extern short rcossin_tbl[];
extern CELL D_000C039C[];

static inline int add750(int v) { return v + 750; }
#define FIX(a) (((a) + 2048) >> 12)

void func_00062DB0(MAP *m)
{
    int i;
    short *tb;
    int pass;
    int d;
    int len;
    int x, z;
    int px;
    int ns, c;
    int stepx, stepz;
    int dx;
    int z0;
    int dz;
    int idx;
    unsigned char bits;
    int pos[2];
    CAR *car;
    SLOT *s;
    int k;
    register int offset D1_MATCH_REG("$3");
    SLOT *base;

    for (i = 0; i < 22; i++) {
        k = (unsigned char)i;
        { register int force D1_MATCH_REG("$5")=k; D1_MATCH_KEEP(force); k=force; }
        car = &D_0009B230[k];
offset=k*80;s=(SLOT *)((char *)&D_00098950+offset);
        if (s->active == 0)
            continue;
        if (s->id == m->id + 1)
            continue;
        ns = -rcossin_tbl[(car->ang & 0xFFF) * 2];
        stepx = FIX(ns * 750);
        z0 = add750(D_0009E714.z) - car->z;
        c = rcossin_tbl[(car->ang & 0xFFF) * 2 + 1];
        len = car->len * 20 + 450;
        px = car->x + D_0009E714.x;
        stepz = FIX(c * 750);
        dx = c * 180;
        dz = c * -900 - ns * 180;
        pos[0] = px + FIX(ns * -900 - dx);
        pos[1] = z0 + FIX(dz);
        for (pass = 0; pass < 2; pass++) {
            if (pass) {
                pos[0] = px + FIX(c * 180 + ns * -900);
                pos[1] = z0 + FIX(ns * 180 - c * 900);
            }
            for (d = -900; d < len; d += 750) {
                x = (pos[0] + 0x7270E0) / 750;
                z = (pos[1] + 0x7270E0) / 750;
                { register int force D1_MATCH_REG("$4") = x; D1_MATCH_KEEP(force); x=force; }
                { register int force D1_MATCH_REG("$5") = z; D1_MATCH_KEEP(force); z=force; }
                x -= m->x * 2;
                x -= 9936;
                z -= m->z * 2;
                z -= 9936;
                if ((unsigned)x < 128 && (unsigned)z < 128) {
                    idx = (x >> 1) + ((z >> 1) << 6);
                    switch ((z & 1) << 1 | (x & 1)) {
                    case 0:
                    default:
                        bits = 0x22;
                        break;
                    case 1:
                        bits = 0x24;
                        break;
                    case 2:
                        bits = 0x28;
                        break;
                    case 3:
                        bits = 0x30;
                        break;
                    }
                    D_000C039C[idx].c[3] = bits | D_000C039C[idx].c[3];
                }
                pos[0] += stepx;
                pos[1] += stepz;
            }
        }
    }
}



