/* Driver 1 PC port - process entry, emulated original console memory, small platform services.
 *
 * original console memory model (see port/README.md):
 *   pc_psxram   the 2 MB original console main RAM. It is an absolute linker symbol at address 0 (pc_syms.ld) and the
 *               pages 0x10000-0x1FFFFF are mapped here at startup, so PC_RAM(a) == physical original console address:
 *               hard-coded buffers (0xD0200, 0x1C0000 ...), the .bss symbols the linker places at their original console
 *               addresses, and the 24-bit OT links (the prim layout is the original console one) all agree with no
 *               translation. 0x0-0xFFFF (original console kernel area) stays unmapped (vm.mmap_min_addr).
 *   pc_scratchpad  the 1 KB scratchpad (0x1F800000), a plain array (PC_SCRATCH).
 * The exe itself is linked at 4 MB (port/CMakeLists.txt), so its globals are below 16 MB too, and the game
 * runs on a stack inside the exe's .bss: primitives in game globals or on the stack can be linked into an OT.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <link.h>
#include <android/log.h>
#include <jni.h>
#include <stdatomic.h>
#include "d1_port.h"
#include <limits.h>
#include <errno.h>
#include <signal.h>

#include <pthread.h>

#include "common.h"            /* PsyQ types (DISPENV, RECT16) */
#include "PsyX/PsyX_public.h"
#include <SDL.h>

unsigned char pc_psxram[0x200000];          /* = 0, port/pc/pc_syms.ld */
unsigned char pc_scratchpad[4096] __attribute__((aligned(16)));   /* original console: 1 KB; the rest catches overruns */
/* stands in for original console kernel RAM 0x0-0xFFFF where the game dereferences NULL (the original console just reads/writes the kernel's
 * garbage area there; on PC page 0 can't be mapped): used explicitly at those sites (iview.c) */
unsigned char pc_lowram[0x10000] __attribute__((aligned(16)));

extern void d1_main(void);                 /* src/main.c: the game's main() */
extern int PC_CdFileSize(const char *name);

static char s_datadir[PATH_MAX];
static unsigned char s_game_stack[1 << 20] __attribute__((aligned(4096)));   /* below 16 MB, see above */


const char *PC_DataDir(void)
{
    return s_datadir;
}

void PC_Break(const char *file, int line)
{
    /* original console: `break 1024` (a debugger trap) in an endless loop - the game's own assert */
    fprintf(stderr, "[driver1] game assert (PS1 break) at %s:%d\n", file, line);
    fflush(stdout);
    abort();
}

/* Map ELF segments while keeping the original RAM and scratchpad address spaces separate. */
static int map_module(struct dl_phdr_info *info, size_t size, void *unused)
{
    uintptr_t marker = (uintptr_t)&map_module;
    int ours = 0;
    for (int i=0;i<info->dlpi_phnum;i++) {
        const ElfW(Phdr) *p=&info->dlpi_phdr[i];
        uintptr_t lo=info->dlpi_addr+p->p_vaddr;
        if(p->p_type==PT_LOAD && marker>=lo && marker<lo+p->p_memsz) ours=1;
    }
    if(!ours) return 0;
    uint32_t virtual_data=0x400000;
    for(int i=0;i<info->dlpi_phnum;i++) {
        const ElfW(Phdr) *p=&info->dlpi_phdr[i];
        if(p->p_type!=PT_LOAD || !p->p_memsz) continue;
        uintptr_t lo=info->dlpi_addr+p->p_vaddr, end=lo+p->p_memsz;

        while(lo<end) {
            uintptr_t stop=end;
            struct {uintptr_t lo,hi;} excluded[]={
                {(uintptr_t)pc_psxram,(uintptr_t)pc_psxram+sizeof(pc_psxram)},
                {(uintptr_t)pc_scratchpad,(uintptr_t)pc_scratchpad+sizeof(pc_scratchpad)},
                {(uintptr_t)s_game_stack,(uintptr_t)s_game_stack+sizeof(s_game_stack)}};
            int skip=0;
            for(int j=0;j<3;j++) {
                if(lo>=excluded[j].lo && lo<excluded[j].hi) {lo=excluded[j].hi;skip=1;break;}
                if(excluded[j].lo>lo && excluded[j].lo<stop) stop=excluded[j].lo;
            }
            if(skip) continue;
            uint32_t virtual_address=(p->p_flags&PF_W)?virtual_data:0x20000000+(lo-info->dlpi_addr);
            if(!d1_address_map(&d1_game_addresses,virtual_address,(void*)lo,stop-lo)) abort();
            if(p->p_flags&PF_W) virtual_data=(virtual_data+(stop-lo)+4095)&~4095u;
            lo=stop;
        }
    }
    return 1;
}
static void map_psxram(void)
{
    d1_address_init(&d1_game_addresses);
    if(!d1_address_map(&d1_game_addresses,0,pc_psxram,sizeof(pc_psxram)) ||
       !d1_address_map(&d1_game_addresses,0x1f800000,pc_scratchpad,sizeof(pc_scratchpad)) ||
       !d1_address_map(&d1_game_addresses,0x200000,s_game_stack,sizeof(s_game_stack)) ||
       !dl_iterate_phdr(map_module,0)) abort();
}

static int is_dir(const char *p)
{
    struct stat st;
    char idx[PATH_MAX];
    snprintf(idx, sizeof(idx), "%s/DISC.LBA", p);
    int a=stat(p,&st);int e=errno;int b=access(idx,R_OK);
    printf("[driver1] data path %s stat=%d errno=%d mode=%o index=%d errno=%d\n",p,a,e,a?0:st.st_mode,b,errno);
    return a==0 && S_ISDIR(st.st_mode) && b==0;
}

static void find_datadir(int argc, char **argv)
{
    char exe[PATH_MAX];
    ssize_t n;
    const char *env = getenv("D1_DATA");
    if (env && is_dir(env)) {
        snprintf(s_datadir, sizeof(s_datadir), "%s", env);
        return;
    }
    if (argc > 1 && is_dir(argv[1])) {
        snprintf(s_datadir, sizeof(s_datadir), "%s", argv[1]);
        return;
    }
    if (is_dir("pcdata")) {
        snprintf(s_datadir, sizeof(s_datadir), "pcdata");
        return;
    }
    n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
    if (n > 0) {
        exe[n] = 0;
        *strrchr(exe, '/') = 0;
        snprintf(s_datadir, sizeof(s_datadir), "%s/pcdata", exe);
        if (is_dir(s_datadir))
            return;
    }
    fprintf(stderr, "[driver1] no game data: run port/pc/pc_extract.py, then start with D1_DATA=<dir>, "
                    "the directory as argument, or ./pcdata (port/README.md)\n");
    exit(1);
}

/* ---- original console images in original console RAM ----
 * The original console data the C files don't own (yet) is used where the original console had it: SLUS_008.42 is loaded at 0x10000 at
 * startup and an overlay at its address when the game loads it (its code bytes are dead weight: all code is
 * linked in). The words splat identified as pointers are then rewritten to PC symbols (pc_fixups.s from
 * pc_gendata.py): function pointers in data tables and pointers to C-owned objects. */
extern void d1_apply_fixups(const char *image);
extern void d1_init_all_data(void);
extern void d1_register_functions(void);

static void load_main_image(void)
{
    char path[PATH_MAX];
    unsigned int hdr[8];
    FILE *f;
    snprintf(path, sizeof(path), "%s/SLUS_008.42", s_datadir);
    f = fopen(path, "rb");
    if (!f || fread(hdr, 1, sizeof(hdr), f) != sizeof(hdr) || memcmp(hdr, "PS-X EXE", 8)) {
        fprintf(stderr, "[driver1] %s missing or not a PS-X EXE\n", path);
        exit(1);
    }
    /* header: +0x18 text address, +0x1C text size; the image starts at file offset 0x800 */
    fseek(f, 0x800, SEEK_SET);
    if (hdr[6] != 0x10000 || hdr[7] > sizeof(pc_psxram)-hdr[6] || fread(pc_psxram + hdr[6], 1, hdr[7], f) != hdr[7]) {
        fprintf(stderr, "[driver1] %s: unexpected layout (text 0x%x size 0x%x)\n", path, hdr[6], hdr[7]);
        exit(1);
    }
    fclose(f);
    d1_apply_fixups("main");
}

/* Loadfile() hook. The overlays load for real (their data is used in place, see above), then get their
 * pointer fixups; NFMV.EXE (the FMV player, 0x800FF800) is not loaded - pc_psyq.c's Exec runs NFMV in-process
 * (pc_fmv.c).
 * Returns 1 when it handled the file (*size = bytes), 0 for an ordinary file. */
int PC_OverlayLoad(const char *name, int addr, int *size)
{
    static const struct { const char *name; const char *fix; } ov[] = {
        { "FRONTEND.BIN", "frontend" }, { "MCARD.BIN", "mcard" },
        { "CRED.BIN", "cred" }, { "IVIEW.BIN", "iview" }, { "NFMV\\NFMV.EXE", NULL },
    };
    extern int CdReadFile(char *file, uint32_t *addr, int nbyte);
    char path[64];
    unsigned i;
    for (i = 0; i < sizeof(ov) / sizeof(ov[0]); i++) {
        if (strcasecmp(name, ov[i].name))
            continue;
        snprintf(path, sizeof(path), "\\DRIVER\\%s;1", name);
        if (!ov[i].fix) {
            *size = PC_CdFileSize(path);
            printf("[driver1] %s not loaded (NFMV runs in-process, port/pc/pc_fmv.c)\n", name);
            return 1;
        }
        *size = CdReadFile(path, (uint32_t *)(pc_psxram + (addr & 0x1FFFFF)), 0);
        d1_apply_fixups(ov[i].fix);
        return 1;
    }
    return 0;
}

/* VSync() is linked with --wrap (port/CMakeLists.txt): the vblank is where the original console game would have taken the
 * CD and MDEC interrupts its waits depend on, so pending streams/transfers complete here. */
extern int __real_VSync(int mode);
extern void PC_CdService(void);
extern void PC_DctService(void);
static void PC_TraceVSync(void *caller) {}

/* The original console shows a frame by itself; PsyCross needs PsyX_EndScene() to present what was drawn (REDRIVER2 calls it
 * from its game code). Driver's frames all end in VSync(), so a drawn scene is presented there. */
extern char begin_scene_flag;                  /* PsyX_main.cpp */
extern DISPENV activeDispEnv;                  /* LIBGPU.C */
extern void PsyX_EndScene(void);
extern int StoreImage(RECT16 *rect, u_long *p);

/* debugging aids (environment): D1_SHOT=n1,n2,.. writes the displayed VRAM area (shot_<n>.ppm) and the window
 * (gl_<n>.ppm, grabbed just before a frame is presented) at those vblank counts; D1_QUIT=n exits after n vblanks.
 * Counts are real vblanks (PsyCross's 60 Hz counter), so they mean the same in the frontend (VSync(0) per frame)
 * and in game (the loop polls VSync(-1)). */
static const char *s_shots;
static int s_quit = -1, s_shot_last;   /* s_shot_last: shots up to this count are done */

static int shot_due(int vbl)           /* the first listed count in (s_shot_last, vbl], or 0 */
{
    const char *p = s_shots;
    int best = 0;
    while (p && *p) {
        int n = atoi(p);
        if (n > s_shot_last && n <= vbl && (!best || n < best))
            best = n;
        p = strchr(p, ',');
        p = p ? p + 1 : NULL;
    }
    return best;
}

static void shot_vram(int n)
{
    RECT16 r = activeDispEnv.disp;
    int rgb24 = activeDispEnv.isrgb24;
    unsigned short *px;
    char name[64];
    FILE *f;
    int i;
    if (rgb24)
        r.w = (r.w * 3 / 2 + 1) & ~1;   /* 24-bit display: w pixels take w*3/2 VRAM halfwords */
    px = malloc(r.w * r.h * 2);
    StoreImage(&r, (u_long *)px);
    snprintf(name, sizeof(name), "shot_%d.ppm", n);
    f = fopen(name, "wb");
    fprintf(f, "P6 %d %d 255\n", rgb24 ? r.w * 2 / 3 : r.w, r.h);
    for (i = 0; i < r.h; i++) {
        if (rgb24) {
            fwrite((unsigned char *)(px + i * r.w), 1, r.w * 2 / 3 * 3, f);
        } else {
            int x;
            for (x = 0; x < r.w; x++) {
                unsigned short c = px[i * r.w + x];
                unsigned char rgb[3] = { (c & 31) << 3, (c >> 5 & 31) << 3, (c >> 10 & 31) << 3 };
                fwrite(rgb, 1, 3, f);
            }
        }
    }
    fclose(f);
    free(px);
    printf("[driver1] vblank %d: %s (%dx%d at %d,%d)\n", n, name, r.w, r.h, r.x, r.y);
}

static void grab_window(int n)
{
    typedef void (*ReadPixels)(int, int, int, int, unsigned, unsigned, void *);
    static ReadPixels rp;
    int w = 640, h = 480, y;
    unsigned char *px = malloc(w * h * 3);
    char name[64];
    FILE *f;
    if (!rp)
        rp = (ReadPixels)SDL_GL_GetProcAddress("glReadPixels");
    rp(0, 0, w, h, 0x1907 /* GL_RGB */, 0x1401 /* GL_UNSIGNED_BYTE */, px);
    snprintf(name, sizeof(name), "gl_%d.ppm", n);
    f = fopen(name, "wb");
    fprintf(f, "P6 %d %d 255\n", w, h);
    for (y = h - 1; y >= 0; y--)
        fwrite(px + y * w * 3, 1, w * 3, f);
    fclose(f);
    free(px);
}

static void debug_hooks(int vbl, int presenting)
{
    static int init;
    int n;
    if (!init) {
        const char *q = getenv("D1_QUIT");
        init = 1;
        s_shots = getenv("D1_SHOT");
        s_quit = q ? atoi(q) : -1;
    }
    /* wait up to 4 vblanks for a frame to be presented, so the window grab shows that count's frame */
    if (s_shots && (n = shot_due(vbl)) != 0 && (presenting || vbl >= n + 4)) {
        if (presenting)
            grab_window(n);
        shot_vram(n);
        s_shot_last = n;
    }
    if (s_quit >= 0 && vbl >= s_quit) {
        printf("[driver1] D1_QUIT: exit at vblank %d\n", vbl);
        fflush(NULL);
        exit(0);            /* PsyX_Shutdown (atexit) is safe from the game context now */
    }
}

/* The game thread is the process's main thread (the game runs on a ucontext there). PsyCross runs the original console
 * VSyncCallback on its own interrupt thread, and Driver's callback calls VSync(1) itself (xmplay.c timing):
 * that must stay a plain counter read - presenting, CD/MDEC service or the debug hooks there race the game. */
static pthread_t s_game_thread;

int __wrap_VSync(int mode)
{
    static int last_poll = -1;
    int r, now, presenting;
    if (!pthread_equal(pthread_self(), s_game_thread))
        return __real_VSync(mode);
    PC_TraceVSync(__builtin_return_address(0));   /* lockstep trace (pc_trace.c, D1_TRACE) */
    PC_CdService();
    PC_DctService();
    /* present what was drawn since the last frame: the frontend ends each frame with VSync(0), the in-game loop
     * (main.c func_0002360C) with DrawOTag then a VSync(-1) poll until 2 vblanks have passed */
    presenting = begin_scene_flag != 0;
    if (presenting)
        PsyX_WaitPresentVBlank();   /* present on the vblank after the frame was drawn, as a original console flip shows */
    now = __real_VSync(-1);
    if (presenting) {
        debug_hooks(now, 1);
        PsyX_EndScene();
    }
    r = __real_VSync(mode);
    if (mode < 0) {
        /* a busy-wait poll: sleep until the next vblank (at most 4 ms) while the vblank count stands still */
        if (r == last_poll)
            PsyX_Sys_WaitVBlankChange(r, 4);
        last_poll = r;
    }
    debug_hooks(r, 0);
    return r;
}

/* The career ladder's 3D apartment screens (frontend ladconfirm.c x3, ladoptions.c: "Get A New Job", the job
 * confirm, options) loop on DrawSync + func_000513D4 (buffer flip) with no VSync at all: on the original console the flip's
 * PutDispEnv shows the frame and the loop runs GPU-bound. Here nothing would be presented (the screen froze, and
 * D1_QUIT/D1_SHOT never fired). PC: the same pacing as ladder.c's own loop (func_001C9048: poll VSync(-1) until 2
 * vblanks have passed), whose polls present the frame. */
void PC_LadderFrame(void)
{
    static int last;
    while ((unsigned)(VSync(-1) - last) < 2)
        ;
    last = VSync(-1);
}

/* pc_compat.h: a game busy-wait on an interrupt-set flag (spool.c) - the CD/MDEC work it waits for runs here */
void PC_WaitService(void)
{
    PC_CdService();
    PC_DctService();
}

/* ---- pads ----
 * PsyCross fills the PadInitDirect buffers in PsyX_UpdateInput(), which its own code only calls in _DEBUG builds
 * (REDRIVER2 calls it from its pad reader), so the game's pad read (pad.c func_000357F0) calls PC_PadRead first.
 * D1_PAD=<script> replaces pad 1 with scripted presses (headless testing; real input is ignored then):
 *   entries "FROM[-TO]=BTN[+BTN..]" separated by commas, FROM/TO in vblanks (the D1_SHOT clock), a lone FROM
 *   holds for 6 vblanks; BTN: up down left right x o tri sq l1 l2 r1 r2 start select.
 *   e.g. D1_PAD=4100=start,4300=x,5000-9000=x  */
extern void PsyX_UpdateInput(void);

static unsigned pad_bit(const char *b, int n)
{
    static const struct { const char *name; unsigned bit; } t[] = {   /* the PADRAW buttons word, active low */
        { "select", 0x1 }, { "l3", 0x2 }, { "r3", 0x4 }, { "start", 0x8 }, { "up", 0x10 }, { "right", 0x20 },
        { "down", 0x40 }, { "left", 0x80 }, { "l2", 0x100 }, { "r2", 0x200 }, { "l1", 0x400 }, { "r1", 0x800 },
        { "tri", 0x1000 }, { "o", 0x2000 }, { "x", 0x4000 }, { "sq", 0x8000 },
    };
    unsigned i;
    for (i = 0; i < sizeof(t) / sizeof(t[0]); i++)
        if ((int)strlen(t[i].name) == n && !strncasecmp(b, t[i].name, n))
            return t[i].bit;
    fprintf(stderr, "[driver1] D1_PAD: unknown button '%.*s'\n", n, b);
    return 0;
}

static unsigned pad_script_env(const char *env, int vbl)   /* buttons held at this count (active high) */
{
    const char *p = getenv(env);
    unsigned held = 0;
    while (p && *p) {
        char *e;
        int from = strtol(p, &e, 10), to = from + 5;
        unsigned m = 0;
        if (*e == '-')
            to = strtol(e + 1, &e, 10);
        if (*e == '=') {
            const char *b = e + 1;
            for (;;) {
                int n = strcspn(b, "+,");
                m |= pad_bit(b, n);
                b += n;
                if (*b != '+')
                    break;
                b++;
            }
            e = (char *)b;
        }
        if (vbl >= from && vbl <= to)
            held |= m;
        p = strchr(e, ',');
        p = p ? p + 1 : NULL;
    }
    return held;
}

#define pad_script(vbl) pad_script_env("D1_PAD", vbl)

/* D1_PADF=<script>: the same syntax keyed on the SIMULATION step (CameraCnt: 0 at the start of every game,
 * +1 per sim step in main.c func_000230B0 - it stands still in the pause menu and mission cut-scenes, where the
 * vblank-paced frame counter D_00097534 does not) instead of the vblank, for the pad reads of the in-game loop only
 * (main.c func_0002360C -> func_000514E0 -> func_000357F0 -> here); steps with no entry read as nothing pressed.
 * Boot/FMV/loading/pause times differ between machines, sim steps don't: the lockstep comparison drives the
 * emulator with the same script (tools/pc/compare/lrhost.c --padf). Not while a replay plays (D_00096899: the cars
 * replay the recorded pads, the pad drives the replay controls). Menus (and the pause menu) still read D1_PAD /
 * the real pad. */
static int PC_TraceInGameLoop(void *addr) { return 0; }   /* pc_trace.c */
extern int CameraCnt;
extern unsigned char D_00096899;           /* replay playing (main.c) */

static atomic_uint s_touch_buttons;
JNIEXPORT void JNICALL Java_com_lumenstone_driverport_DriverActivity_setTouchButtons(JNIEnv *env,jclass activity,jint mask) {
    atomic_store_explicit(&s_touch_buttons,(unsigned)mask & 0xffffu,memory_order_relaxed);
}
void PC_PadRead(unsigned char *pad)
{
    PsyX_UpdateInput();
    unsigned touch=atomic_load_explicit(&s_touch_buttons,memory_order_relaxed);
    pad[0]=0;pad[1]=0x41;
    pad[2]&=(unsigned char)~touch;pad[3]&=(unsigned char)~(touch>>8);
    if (getenv("D1_PADF") && !D_00096899 && PC_TraceInGameLoop(NULL)) {
        unsigned held = pad_script_env("D1_PADF", CameraCnt);
        pad[0] = 0;
        pad[1] = 0x41;
        pad[2] = ~held & 0xFF;
        pad[3] = ~held >> 8 & 0xFF;
    } else if (getenv("D1_PAD")) {
        unsigned held = pad_script(__real_VSync(-1));
        pad[0] = 0;          /* status: ok */
        pad[1] = 0x41;       /* digital pad */
        pad[2] = ~held & 0xFF;
        pad[3] = ~held >> 8 & 0xFF;
    }
}

static void *game_entry(void *unused)
{
    /* modelpointers (original console .bss 0xA0E20, up to the next object D_000A1AA0: 0x320 slots) is only filled per model
     * as a level loads/spools, never cleared. Until a model is in, its slot keeps the previous level's pointer or,
     * if no level had it since boot, NULL - and the original console reads the kernel's NULL "garbage area" there: the first
     * level init after boot that isn't the attract demo (a career started from the frontend: ladder apartment
     * view, city 4) hits func_0001EEB4's modelpointers[tile][1] read before InitSpooling. PC: slots that are
     * still NULL at boot point at pc_lowram, i.e. the same zero bytes. */
    {
        extern D1Address modelpointers[];
        int i;
        for (i = 0; i < 0x320; i++)
            if (!modelpointers[i])
                modelpointers[i] = D1_ENCODE(pc_lowram);
    }
    s_game_thread = pthread_self();
    SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
    PsyX_Initialise("Driver", 640, 480, 1);
    d1_main();
    fprintf(stderr, "[driver1] game main() returned\n");
    exit(0);
}

int d1_validate_data(const char *path) {
    map_psxram();
    if(!is_dir(path)) return 2;
    snprintf(s_datadir,sizeof(s_datadir),"%s",path);
    d1_register_functions();
    d1_init_all_data();
    load_main_image();
    struct {const char *name;int address;} overlays[]={
        {"FRONTEND.BIN",0x1c0000},{"MCARD.BIN",0xe6600},
        {"CRED.BIN",0x1e0000},{"IVIEW.BIN",0x1e0000}};
    for(int i=0;i<4;i++) {
        int size=0;
        if(!PC_OverlayLoad(overlays[i].name,overlays[i].address,&size)||size<=0)return 3;
        printf("PASS: %s loaded and fixed up (%d bytes)\n",overlays[i].name,size);
    }
    printf("PASS: native startup mappings, data initializers and main executable fixups\n");
    return 0;
}
static void *android_log_thread(void *arg) {
    FILE *f=fdopen((int)(intptr_t)arg,"r"); char line[2048];
    while(fgets(line,sizeof(line),f)) __android_log_write(ANDROID_LOG_INFO,"DriverNative",line);
    fclose(f); return NULL;
}
int SDL_main(int argc, char **argv)
{

    int logs[2];
    if(!pipe(logs)) { dup2(logs[1],1);dup2(logs[1],2);close(logs[1]);pthread_t logger;pthread_create(&logger,NULL,android_log_thread,(void*)(intptr_t)logs[0]);pthread_detach(logger); }
    setvbuf(stdout,NULL,_IOLBF,0);setvbuf(stderr,NULL,_IOLBF,0);
    printf("[driver1] native Android startup\n");
    map_psxram();
    for(int i=0;i<argc;i++)printf("[driver1] argv[%d]=%s\n",i,argv[i]);
    if(argc>2 && !strcmp(argv[2],"--skip-intro"))setenv("D1_FMV","0",1);
    find_datadir(argc, argv);
    chdir(SDL_AndroidGetInternalStoragePath());
    setvbuf(stdout, NULL, _IOLBF, 0);
    printf("[driver1] data: %s\n", s_datadir);
    d1_register_functions();
    d1_init_all_data();
    load_main_image();

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstack(&attr,s_game_stack,sizeof(s_game_stack));
    pthread_t game;
    if(pthread_create(&game,&attr,game_entry,NULL)) abort();
    pthread_attr_destroy(&attr);
    pthread_join(game,NULL);
    return 0;
}
