/* FAKEMATCH: verified compiler-specific MIPS32 register/scheduling hints.
 * The exact-reference branch uses only empty assembly templates. Its HI helpers
 * project the defined high word of a signed 64-bit C product: for the reviewed
 * GCC 2.7.2 CDK backend, a DI "x" input occupies HI/LO and an SI "h" output
 * aliases HI. Multiplication and transfers are emitted by the compiler.
 * This is not recovered original source. See matching-evidence/round2/
 * mulhi-projection-review.json for the backend evidence.
 * Native builds use the ordinary C division implementation below. No BIOS,
 * runtime CPU interpreter, or original instruction templates are introduced.
 */
extern int D_0008BA0C[];
extern long long D_00097374;
extern int D_0009770C;
extern int D_00097724;
extern int D_00097738;
extern int D_0009773C;
extern int D_00097748;
extern int D_0009774C;
extern int car_data[];
extern int (*D_0009D8F4[])[60];
extern int D_0009E714[];
extern int func_000641C0();
extern void func_00061EDC();
typedef struct {
    char pad0[0x48];
    int x;
    int z;
    int cx;
    int cz;
    char pad58[0x75C - 0x58];
    int px;
    int py;
    int pz;
}
OBJ;

#if defined(__mips__) && defined(__psx__) && __GNUC__ == 2 && \
    !defined(__mips64) && !defined(__mips64__) && !defined(PSX_PC)
static inline int high_top_z(long long prod,int ax,int bx) {
    int high;
    __asm__("":"=h"(high):"x"(prod),"r"(ax),"r"(bx));
    {
        register int result __asm__("$10")=high;
        __asm__("":"=r"(result):"0"(result));
        return result;
    }
}
static inline int div_top_z(int v,int ax,int bx) {
    int high=high_top_z((long long)v*0x057619F1,ax,bx);
    int scaled=high>>5;
    {
        register int f __asm__("$3")=scaled;
        __asm__("":"=r"(f):"0"(f));
        scaled=f;
    }
    return scaled-(v>>31);
}
static inline int high_top_x(long long prod,int sign) {
    int high;
    __asm__("":"=h"(high):"x"(prod),"r"(sign));
    {
        register int result __asm__("$5")=high;
        __asm__("":"=r"(result):"0"(result));
        return result;
    }
}
static inline int div_top_x(int v) {
    int high=high_top_x((long long)v*0x057619F1,v>>31);
    int sign=v>>31;
    int scaled;
    __asm__("":"=r"(sign):"0"(sign));
    scaled=high>>5;
    {
        register int f __asm__("$3")=scaled;
        __asm__("":"=r"(f):"0"(f));
        scaled=f;
    }
    return scaled-sign;
}
static inline int high_tail_x(long long prod) {
    int high;
    __asm__ volatile("":"=h"(high):"x"(prod));
    {
        register int result __asm__("$4")=high;
        __asm__("":"=r"(result):"0"(result));
        return result;
    }
}
static inline int div_tail_x(int v) {
    int high=high_tail_x((long long)v*0x057619F1);
    return (high>>5)-(v>>31);
}
static inline int high_tail_z(long long prod) {
    int high;
    __asm__ volatile("":"=h"(high):"x"(prod));
    {
        register int result __asm__("$8")=high;
        __asm__("":"=r"(result):"0"(result));
        return result;
    }
}
static inline int div_tail_z(int v) {
    int high=high_tail_z((long long)v*0x057619F1);
    return (high>>5)-(v>>31);
}
static inline int high_prev_x(long long prod) {
    int high;
    __asm__ volatile("":"=h"(high):"x"(prod));
    {
        register int result __asm__("$6")=high;
        __asm__("":"=r"(result):"0"(result));
        return result;
    }
}
static inline int div_prev_x(int v) {
    int high=high_prev_x((long long)v*0x057619F1);
    return (high>>5)-(v>>31);
}
static inline int high_prev_z(long long prod,int cx,int cz,OBJ *obj) {
    int high;
    __asm__ volatile("":"=h"(high):"x"(prod));
    {
        register int cb __asm__("$5")=cz;
        register OBJ * cc __asm__("$6")=obj;
        register int result __asm__("$3")=high;
        __asm__ ("":"=r"(result):"0"(result),"r"(cb),"r"(cc));
        return result;
    }
}
static inline int div_prev_z(int v) {
    int high=high_prev_z((long long)v*0x057619F1,0,0,0);
    return (high>>5)-(v>>31);
}
static inline int hi_z(long long prod) {
    int high;
    __asm__ volatile("" : "=h"(high):"x"(prod));
    {
        register int result __asm__("$10")=high;
        __asm__("" : "=r"(result):"0"(result));
        return result;
    }
}
static inline int hi_x(long long prod) {
    int high;
    __asm__ volatile("" : "=h"(high):"x"(prod));
    {
        register int result __asm__("$4")=high;
        __asm__("" : "=r"(result):"0"(result));
        return result;
    }
}
static inline int div60z(int v,int magic) {
    int sign,high,pre;
    sign=v>>31;
    {
        register int f __asm__("v1")=sign;
        __asm__("" : "=r"(f):"0"(f));
        sign=f;
    }
    high=hi_z((long long)v*magic);
    pre=high+v;
    pre>>=5;
    return pre-sign;
}
static inline int div60x(int v,long long xp) {
    int sign,high,pre;
    high=hi_x(xp);
    pre=high+v;
    pre>>=5;
    sign=v>>31;
    {
        register int f __asm__("a0")=sign;
        __asm__("" : "=r"(f):"0"(f));
        sign=f;
    }
    return pre-sign;
}
static inline int GetCellType(int x, int z,int mm) {
    int xoff;
    register int zq __asm__("$2");
    int zoff;
    int xq;
    register int sel __asm__("$2");
    register int zr __asm__("a2");
    register int magic __asm__("a0")=mm;
    long long xp;
    int xs;
    unsigned short *c;
    zq = div60z(z,magic);
    __asm__ volatile ("" : "=r"(zq) : "0"(zq));
    xp=(long long)x*magic;
    __asm__("" : : "x"(xp));
    zr=z-zq*60;
    __asm__ volatile("" : : "r"(zr));
    zoff=zr*240;
    sel=*(int *)&D_00097374-zq;
    __asm__("" : "=r"(sel) : "0"(sel));
    sel <<= 1;
    __asm__("" : "=r"(sel) : "0"(sel));
    sel &= 2;
    __asm__("" : "=r"(sel) : "0"(sel));
    xq=div60x(x,xp);
    xoff = (x-xq*60) * 4;
    c = (unsigned short *)((char *)D_0009D8F4[sel | (xq & 1)] + zoff + xoff);
    {
        int index = ((c[1] & 0x3C00) >> 9) | (c[2] & 1);
        __asm__("" : "=r"(index) : "0"(index));
        return D_0008BA0C[(unsigned short)index];
    }
}
void func_00064360(OBJ *obj, int *dx, int *dz, int force) {
    int tx;
    register int arg1 __asm__("a1");
    register int arg0 __asm__("a0");
    int magic60;
    int cz;
    int cx;
    int px;
    int pz;
    int flag;
    int v;
    int *car;
    register int magic1500 __asm__("$5")=0x057619F1;
    __asm__("":"=r"(magic1500):"0"(magic1500));
    car = car_data;
    {
        int tz=D_0009E714[3];
        register int zz __asm__("$4")=car[52];
        __asm__(""::"r"(zz));
        cz=tz-(zz-750);
    }
    {
        register int ax __asm__("$4")=car[50];
        int bx=D_0009E714[2],hz,hx,zs,xs,t;
        __asm__("":"=r"(ax):"0"(ax));
        hz=high_top_z((long long)cz*magic1500,ax,bx);
        cx=ax+bx;
        {
            register int mm __asm__("$4")=(int)0x88888889U;
            __asm__("":"=r"(mm):"0"(mm));
            magic60=mm;
        }
        zs=cz>>31;
        hx=high_top_x((long long)cx*magic1500,zs);
        __asm__("":"=r"(hz):"0"(hz),"r"(hx));
        t=hz>>5;
        {
            register int f __asm__("$3")=t;
            __asm__("":"=r"(f):"0"(f));
            t=f;
        }
        cz=t-zs;
        xs=cx>>31;
        {
            register int f __asm__("$2")=xs;
            __asm__("":"=r"(f):"0"(f));
            xs=f;
        }
        t=hx>>5;
        {
            register int f __asm__("$3")=t;
            __asm__("":"=r"(f):"0"(f));
            t=f;
        }
        cx=t-xs;
    }
    v = GetCellType(cx, cz, magic60);
    flag = 0;
    obj->x = D_00097738;
    obj->z = D_0009773C;
    if (force == 0) {
        if (D_0009770C > 0 && (D_00097724 == 0 || v != 0x1000)) {
            D_00097724 = 1;
            D_00097738 = obj->x = car[50];
            D_0009773C = obj->z = car[52];
        }
        else {
            __asm__ volatile("" : : "r"(flag));
            flag = 1;
        }
        if (func_000641C0(obj)) {
            __asm__ volatile("" : : "r"(flag));
            flag = 1;
        }
    }
    else {
        obj->x = car[50];
        obj->z = car[52];
    }
    if(flag) {
        int hx,hz,zv;
        register int zb __asm__("v0"),q __asm__("v0"),sign __asm__("v1");
        long long xp,zp;
        cx=obj->x+D_0009E714[2];
        xp=(long long)cx*0x057619F1;
        zb=D_0009E714[3];
        zv=obj->z;
        hx=high_tail_x(xp);
        zb+=750;
        cz=zb-zv;
        zp=(long long)cz*0x057619F1;
        sign=cx>>31;
        q=hx>>5;
        q-=sign;
        cx=q;
        sign=cz>>31;
        obj->cx=cx;
        hz=high_tail_z(zp);
        q=hz>>5;
        q-=sign;
        cz=q;
        obj->cz=cz;
    }
    else {
        int hx,hz,zv;
        register int zb __asm__("v0"),q __asm__("v0"),sign __asm__("v1");
        long long xp,zp;
        cx=obj->x+D_0009E714[2];
        xp=(long long)cx*0x057619F1;
        zb=D_0009E714[3];
        zv=obj->z;
        hx=high_tail_x(xp);
        zb+=750;
        cz=zb-zv;
        zp=(long long)cz*0x057619F1;
        sign=cx>>31;
        q=hx>>5;
        q-=sign;
        cx=q;
        sign=cz>>31;
        obj->cx=cx;
        hz=high_tail_z(zp);
        q=hz>>5;
        q-=sign;
        cz=q;
        obj->cz=cz;
    }
    {
        register int xr __asm__("$5");
        int zr,zb,zv,hz;
        register int hx __asm__("a2");
        long long xp,zp;
        arg0=0x057619F1;
        xr=obj->px;
        xr+=D_0009E714[2];
        xp=(long long)xr*arg0;
        zb=D_0009E714[3];
        zv=obj->pz;
        hx=high_prev_x(xp);
        zb+=750;
        zr=zb-zv;
        zp=(long long)zr*arg0;
        __asm__ volatile(""::"x"(zp));
        D_00097748=cx;
        D_0009774C=cz;
        __asm__("":"=r"(xr):"0"(xr),"m"(D_00097748),"m"(D_0009774C));
        xr>>=31;
        arg0=cx;
        px=hx>>5;
        px-=xr;
        arg1=cz;
        zr>>=31;
        hz=high_prev_z(zp,arg0,arg1,obj);
        pz=(hz>>5)-zr;
    }
    {
        register int force __asm__("$18")=cx;
        __asm__("" : "=r"(force) : "0"(force));
        cx=force;
    }
    {
        register int force __asm__("$19")=cz;
        __asm__("" : "=r"(force) : "0"(force));
        cz=force;
    }
    func_00061EDC(arg0,arg1,obj);
    *dx = cx - px;
    *dz = cz - pz;
}

#else
/* Portable native implementation: signed integer division truncates to zero. */
static inline int GetCellType(int x, int z) {
    int zq, zoff, sel, xq, xoff;
    unsigned short *c;
    zq = z / 60;
    zoff = (z % 60) * 240;
    xq = x / 60;
    sel = (((unsigned int)*(int *)&D_00097374 - (unsigned int)zq) << 1) & 2;
    xoff = (x % 60) * 4;
    c = (unsigned short *)((char *)D_0009D8F4[sel | (xq & 1)] + zoff + xoff);
    return D_0008BA0C[(unsigned short)(((c[1] & 0x3C00) >> 9) | (c[2] & 1))];
}
void func_00064360(OBJ *obj, int *dx, int *dz, int force) {
    int tz;
    int cz;
    int cx;
    int px;
    int pz;
    int flag;
    int v;
    int *car;
    car = car_data;
    tz = D_0009E714[3] - (car[52] - 750);
    tz /= 1500;
    cx = car[50] + D_0009E714[2];
    cx /= 1500;
    v = GetCellType(cx, tz);
    flag = 0;
    obj->x = D_00097738;
    obj->z = D_0009773C;
    if (force == 0) {
        if (D_0009770C > 0 && (D_00097724 == 0 || v != 0x1000)) {
            D_00097724 = 1;
            D_00097738 = obj->x = car[50];
            D_0009773C = obj->z = car[52];
        }
        else {
            flag = 1;
        }
        if (func_000641C0(obj)) flag = 1;
    }
    else {
        obj->x = car[50];
        obj->z = car[52];
    }
    if (flag) {
        cx = obj->x + D_0009E714[2];
        cz = D_0009E714[3] - (obj->z - 750);
        cx = obj->cx = cx / 1500;
        cz = obj->cz = cz / 1500;
    }
    else {
        cx = obj->x + D_0009E714[2];
        cz = D_0009E714[3] - (obj->z - 750);
        cx = obj->cx = cx / 1500;
        cz = obj->cz = cz / 1500;
    }
    px = (obj->px + D_0009E714[2]) / 1500;
    pz = (D_0009E714[3] - (obj->pz - 750)) / 1500;
    D_00097748 = cx;
    D_0009774C = cz;
    func_00061EDC(cx, cz, obj);
    *dx = cx - px;
    *dz = cz - pz;
}

#endif
