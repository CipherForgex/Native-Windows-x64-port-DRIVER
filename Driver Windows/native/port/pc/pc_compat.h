/* Driver 1 PC port - force-included (-include) into every game file of the PC build.
 * The original console build never sees this file: everything PC-only in src/ sits behind #ifdef PSX_PC,
 * so `make` stays byte-identical. */
#ifndef PC_COMPAT_H
#define PC_COMPAT_H
#define PSX_PC 1
#ifdef D1_WINDOWS
#include "d1_keyboard.h"
#endif
#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)

#ifdef _WIN32
#include <stdlib.h>
static inline int setenv(const char *name, const char *value, int overwrite) {
    if (!overwrite && getenv(name)) return 0;
    return _putenv_s(name, value);
}
#endif

/* common.h typedefs this too; gnu11 allows the repeat. gte.h (PsyCross inline_c.h) needs it in files without common.h */
typedef unsigned int uint;

/* Emulated original console memory (A's audit, pilot/PORT1.md): the 1 KB scratchpad at 0x1F800000 and the 2 MB main RAM
 * (offset = physical address) are plain arrays, so hard-coded original console addresses and the 24-bit OT links stay valid.
 * Per-file copies in src/ are #ifndef PC_SCRATCH / PC_RAM and step aside for these. */
extern unsigned char pc_scratchpad[];
extern unsigned char pc_psxram[];
#ifdef D1_ADDRESS32
#include "d1_port.h"
#include "d1_gpu.h"
/* These values are stored in legacy int fields. Resolve them at access sites. */
#define PC_SCRATCH(a) ((D1Address)(a))
#define PC_RAM(a) ((D1Address)(a) & 0x1fffffu)
#else
#define PC_SCRATCH(a) ((int)(pc_scratchpad + ((a) - 0x1F800000)))
#define PC_RAM(a) ((int)(pc_psxram + ((unsigned int)(a) & 0x1FFFFF)))
#endif

/* A original console busy-wait on a flag the CD/MDEC interrupt sets (`while (flag) ;`) calls this on PC: it runs the pending
 * CD stream / MDEC callbacks there (port/pc/pc_main.c), which is where the interrupt would have come. */
extern void PC_WaitService(void);
#endif
