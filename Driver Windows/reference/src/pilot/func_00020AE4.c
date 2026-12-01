/* FAKEMATCH: compiler-only register/liveness hints reproduce PsyQ GCC 2.7.2
 * scheduling. Every asm template is empty: all executable instructions come
 * from C arithmetic, loads and control flow. The hints disappear on native
 * builds. unsigned long carries pointers on PSX ILP32 and Android ARM64 LP64.
 * Matched with original compiler; full linked-byte proof is required.
 */
#if defined(__mips__) && !defined(PSX_PC)
#define D1_MATCH_REG(reg) __asm__(reg)
#define D1_MATCH_KEEP(v) __asm__("" : "=r"(v) : "0"(v))
#define D1_MATCH_KEEP_DEP(v, dep) __asm__("" : "=r"(v) : "0"(v), "r"(dep))
#define D1_MATCH_KEEP_DEP_VOL(v, dep) __asm__ volatile("" : "=r"(v) : "0"(v), "r"(dep))
#define D1_MATCH_READ(v) __asm__ volatile("" : : "r"(v))
#define D1_MATCH_READ2(a, b) __asm__ volatile("" : : "r"(a), "r"(b))
#else
#define D1_MATCH_REG(reg)
#define D1_MATCH_KEEP(v) ((void)0)
#define D1_MATCH_KEEP_DEP(v, dep) ((void)0)
#define D1_MATCH_KEEP_DEP_VOL(v, dep) ((void)0)
#define D1_MATCH_READ(v) ((void)0)
#define D1_MATCH_READ2(a, b) ((void)0)
#endif
typedef struct {
    short x0;
    short junction;
    short x4;
    unsigned char x6;
    unsigned char x7;
    int x8;
    int xC;
} CELLINFO;
typedef struct {
    short a;
    short id;
    int b;
} JENTRY;
typedef struct {
    int x0;
    int x4;
    JENTRY e[4];
    int x28;
} JUNCTION;
extern int D_000967A8;
extern int D_0009E714[];
extern short (*D_0009E724[])[60];
extern long long D_00097374;
extern JUNCTION *D_00097040;
extern CELLINFO *D_00097044;
static inline int q60(int v) {
    return v / 60;
}
/* Expose the pre-sign quotient for the original register allocation. */
static inline int preq60(int v){
    int sign=v>>31;
    int pre=v/60+sign;
    {
        register int f D1_MATCH_REG("$2")=pre;
        D1_MATCH_KEEP(f);
        pre=f;
    }
    return pre-sign;
}
static inline short GetCell(int x,int z)
{
    int xc,zc,lx,lz,m;
    int rowBase;
    short *cp;
    xc=preq60(x);
    rowBase=*(int *)&D_00097374;
    zc=preq60(z);
    {
        register int f D1_MATCH_REG("a2")=xc;
        D1_MATCH_KEEP_DEP(f, zc);
        xc=f;
    }
    m=xc*60;
    {
        register int f D1_MATCH_REG("v0")=m;
        D1_MATCH_KEEP(f);
        m=f;
    }
    lx=x-m;
    m=zc*60;
    {
        register int f D1_MATCH_REG("v0")=m;
        D1_MATCH_KEEP(f);
        m=f;
    }
    lz=z-m;
    {
        register int f D1_MATCH_REG("a3")=lz;
        D1_MATCH_KEEP(f);
        lz=f;
    }
    zc=rowBase-zc;
    {
        register int f D1_MATCH_REG("a1")=zc;
        D1_MATCH_KEEP(f);
        zc=f;
    }
    {
        short (**slot)[60];
        short *p,*row;
        slot=&D_0009E724[(xc&1)+((zc&1)<<1)];
        lx*=2;
        p=(short*)*slot;
        row=(short*)((unsigned long)(lz*120)+(unsigned long)p);
        cp=(short*)((unsigned long)lx+(unsigned long)row);
        D1_MATCH_READ(p);
        D1_MATCH_READ2(xc, zc);
    }
    return *cp;
}
int func_00020AE4(int x, int z)
{
    register int count D1_MATCH_REG("$11");
    register unsigned char dir D1_MATCH_REG("$12");
    int cx, cz, t, i;
    short cell;
    JUNCTION *j;
    CELLINFO *ci;
    {
        register int f D1_MATCH_REG("$12")=0;
        D1_MATCH_KEEP(f);
        dir=f;
        count=f;
    }
    if (D_000967A8 == 0)
    return -1;
    cx = (x + D_0009E714[2]) / 1500;
    t = D_0009E714[3] + 750;
    cz = (t - z) / 1500;
    if (cx < 0 || cx >= D_0009E714[0] || cz < 0 || cz >= D_0009E714[1])
    return -1;
    {
        short *cp;
        int xc,zc,lx,lz,m,g;
        xc=preq60(cx);
        zc=preq60(cz);
        {
            register int f D1_MATCH_REG("$6")=xc;
            D1_MATCH_KEEP_DEP(f, zc);
            xc=f;
        }
        m=xc*60;
        {
            register int f D1_MATCH_REG("$2")=m;
            D1_MATCH_KEEP(f);
            m=f;
        }
        lx=cx-m;
        {
            register int f D1_MATCH_REG("$4")=lx;
            D1_MATCH_KEEP(f);
            lx=f;
        }
        m=zc*60;
        {
            register int f D1_MATCH_REG("$2")=m;
            D1_MATCH_KEEP(f);
            m=f;
        }
        lz=cz-m;
        {
            register int f D1_MATCH_REG("$5")=zc;
            register int g D1_MATCH_REG("$6")=xc;
            D1_MATCH_KEEP_DEP_VOL(f, g);
            zc=f;
        }
        {
            register int f D1_MATCH_REG("$7")=lz;
            D1_MATCH_KEEP(f);
            lz=f;
        }
        g=*(int *)&D_00097374;
        D1_MATCH_READ(m);
        zc=g-zc;
        {
            short *row;
            {
                short *p=(short*)D_0009E724[(xc&1)+((zc&1)<<1)];
                row=(short*)((unsigned long)(lz*120)+(unsigned long)p);
            }
            {
                register short *f D1_MATCH_REG("$2")=row;
                D1_MATCH_KEEP(f);
                row=f;
            }
            cp=(short*)((unsigned long)(lx*2)+(unsigned long)row);
            {
                register short *f D1_MATCH_REG("$4")=cp;
                D1_MATCH_KEEP(f);
                cp=f;
            }
        }
        D1_MATCH_READ2(xc, zc);
        cell = *cp;
        if (*cp & 0xC000)
        return *cp;
    }
    j=(JUNCTION*)((unsigned long)(D_00097044[cell].junction*44)+(unsigned long)D_00097040);
    for (i = 0; i < 4; i++)
    {
        if (j->e[i].id == cell)
        break;
        dir ^= 1;
    }
    while (cell == GetCell(cx, cz))
    {
        count++;
        if (dir)
        cz++;
        else
        cx++;
    }
    ci=(CELLINFO*)((unsigned long)((int)cell*16)+(unsigned long)D_00097044);
    count = ci->x6 - count;
    if (ci->x7 & (unsigned)(1 << count))
    return dir != 0;
    {
        int f=dir;
        D1_MATCH_READ(dir);
        if(f)return 3;
    }
    return 2;
}

#undef D1_MATCH_REG
#undef D1_MATCH_KEEP
#undef D1_MATCH_KEEP_DEP
#undef D1_MATCH_KEEP_DEP_VOL
#undef D1_MATCH_READ
#undef D1_MATCH_READ2
