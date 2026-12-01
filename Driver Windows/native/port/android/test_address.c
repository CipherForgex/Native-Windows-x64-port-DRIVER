#include "d1_address.h"
#include "structs.h"
#include "mcard.h"
#include "d1_gpu.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int called;
static void callback(void) { ++called; }
static void replacement(void) { called += 10; }
extern void ClearMem(unsigned char *p, int n);

int main(void)
{
    static D1AddressSpace space;
    unsigned char *ram = calloc(1, 0x200000);
    unsigned char *scratch = calloc(1, 4096);
    unsigned char *graphics = calloc(1, 4096);
    D1Address address = 0;
    assert(ram && scratch && graphics);
    assert(sizeof(void *) == 8);
    d1_address_init(&space);
    assert(d1_address_map(&space, 0, ram, 0x200000));
    assert(d1_address_map(&space, 0x1f800000, scratch, 4096));
    assert(d1_address_map(&space, 0x00400000, graphics, 4096));
    assert(!d1_address_map(&space, 0x1000, graphics, 100));
    assert(!d1_address_map(&space, 0x00800000, ram + 10, 100));
    assert(!d1_address_map(&space, 0xfffffff0, graphics, 64));
    assert(!d1_address_decode(&space, 0, 0));
    assert(d1_address_decode(&space, 0x10000, 4) == ram + 0x10000);
    assert(d1_address_decode(&space, 0x80010000, 4) == ram + 0x10000);
    assert(d1_address_decode(&space, 0xa0010000, 4) == ram + 0x10000);
    assert(d1_address_decode(&space, 0x1fffff, 1) == ram + 0x1fffff);
    assert(!d1_address_decode(&space, 0x1fffff, 2));
    assert(!d1_address_decode(&space, 0x10000, SIZE_MAX));
    assert(!d1_address_decode(&space, 0x300000, 4));
    assert(d1_address_encode(&space, ram + 0x12345, 4, &address));
    assert(address == 0x12345);
    assert(d1_address_encode(&space, ram, 1, &address));
    assert(address == 0x80000000u && d1_address_decode(&space, address, 1) == ram);
    assert(d1_address_encode(&space, scratch + 32, 4, &address));
    assert(address == 0x1f800020);
    assert(d1_address_decode(&space, address, 4) == scratch + 32);
    assert(d1_address_encode(&space, graphics + 64, 4, &address));
    assert(address == 0x400040 && address <= 0xffffff);
    assert(!d1_address_encode(&space, ram + 0x1fffff, 2, &address));
    assert(!d1_address_encode(&space, &address, 4, &address));
    assert(d1_address_encode(&space, NULL, 0, &address) && address == 0);
    assert(!d1_address_encode(&space, NULL, 4, &address));
    unsigned char bytes[6] = {0xa5, 0, 0, 0, 0, 0x5a};
    d1_address_store(bytes + 1, 0x1f800123);
    assert(bytes[0] == 0xa5 && bytes[5] == 0x5a);
    assert(bytes[1] == 0x23 && bytes[2] == 1 && bytes[3] == 0x80 && bytes[4] == 0x1f);
    assert(d1_address_load(bytes + 1) == 0x1f800123);
    assert(d1_function_map(&space, 0x1c0020, callback));
    assert(!d1_function_decode(&space, 0x1c0024));
    d1_function_decode(&space, 0x801c0020)();
    assert(called == 1);
    assert(d1_function_map(&space, 0x1c0020, replacement));
    d1_function_decode(&space, 0x1c0020)();
    assert(called == 11 && space.function_count == 1);
    /* A real mission's script pointer can reference full-width native memory
       while the field in its legacy record remains precisely four bytes. */
    MISSION mission = {0};
    assert(d1_address_encode(&space, ram + 0x10000, sizeof(int), &mission.pc));
    *(int *)d1_address_decode(&space, mission.pc, sizeof(int)) = 42;
    assert(*(int *)(ram + 0x10000) == 42);
    d1_address_init(&d1_game_addresses);
    assert(d1_address_map(&d1_game_addresses, 0, ram, 0x200000));
    assert(d1_address_map(&d1_game_addresses, 0x400000, graphics, 4096));
    D1_STORE_PTR(mission.pc, (int *)(ram + 0x10000));
    int *old = D1_ADVANCE_PTR(int *, mission.pc, 1, 1);
    assert(old == (int *)(ram + 0x10000) && mission.pc == 0x10004);
    assert(D1_ADVANCE_PTR(int *, mission.pc, -1, 0) == old);
    assert(mission.pc == 0x10000);
    assert(D1_CAST_PTR(int *, old) == old);
    assert(D1_CAST_PTR(int *, 0x10000u) == old);
    assert(D1_ENCODE(0x10000u) == 0x10000u);
    assert(D1_ENCODE(old) == 0x10000u);
    assert(D1_STORE_PTR(mission.pc, 0x10000u) == old);
    assert(D1_FUNCTION_ENCODE(callback) == D1_FUNCTION_ENCODE(callback));
    /* A legacy pointer occupies four bytes even beside a nonzero next pointer. */
    unsigned char pair[8];
    d1_address_store(pair,0x10000);d1_address_store(pair+4,0x400080);
    assert(D1_LOAD_PTR(int *,pair)==old);
    assert(D1_LOAD_PTR(void *,pair+4)==graphics+0x80);
    uint32_t *ot = (uint32_t *)graphics;
    void *first = graphics + 0x80, *second = graphics + 0x100;
    d1_address_store(ot, 0x00ffffff);
    d1_address_store(first, 0x06000000);
    d1_address_store(second, 0x09000000);
    d1_gpu_add(D1_GPU_HOST(ot), D1_GPU_HOST(first));
    d1_gpu_add(D1_GPU_HOST(0x400000u), D1_GPU_HOST(second));
    assert(d1_gpu_get_link(ot) == 0x400100);
    assert(d1_gpu_get_link(second) == 0x400080);
    assert(d1_gpu_get_link(first) == 0xffffff);
    assert(d1_address_load(first) >> 24 == 6 && d1_address_load(second) >> 24 == 9);
    assert(D1_GPU_ADDRESS(first) == 0x400080);
    assert(D1_GPU_ADDRESS(-1) == UINT32_MAX);
    assert(d1_function_map(&d1_game_addresses, 0x1c0020, callback));
    MENU_ITEM item = {0}; item.enter = 0x1c0020;
    D1_CALL_VOID(item.enter);
    assert(called == 12);
    for (int offset = 8; offset < 12; ++offset) {
        for (int size = 0; size < 20; ++size) {
            unsigned char guard[40]; memset(guard, 0xa5, sizeof(guard));
            ClearMem(guard + offset, size);
            for (int i = 0; i < 40; ++i)
                assert(guard[i] == (i >= offset && i < offset + size ? 0 : 0xa5));
        }
    }
    puts("PASS: 24-bit graphics chains, typed pointer stores/advances, native callbacks, game ClearMem");
    printf("PASS: native 64-bit address translation, bounds, aliases, callbacks and original game layouts\n");
    printf("pointer=%zu MISSION=%zu PEDESTRIAN=%zu PURSUER=%zu MENU_ITEM=%zu\n",
           sizeof(void *), sizeof(MISSION), sizeof(PEDESTRIAN), sizeof(PURSUER), sizeof(MENU_ITEM));
    free(graphics); free(scratch); free(ram);
    return 0;
}
