/* Exercise the shipped ARM64 pursuit routine in an isolated process.
 * Usage: LD_LIBRARY_PATH=<library-dir> ./test_pursuit <library-dir>/libdriver.so
 * Loads the real routine through dlopen; no game lifecycle or save data is used.
 */
#include "d1_address.h"
#include <dlfcn.h>
#include <inttypes.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { GUARD = 32, OBJECT_SIZE = 0x794, HEAD_OFFSET = 0x758,
       STATE_OFFSET = 0x790, NODE_ADDRESS = 0x100000 };
typedef struct {
    uint32_t next, reserved;
    int32_t x, z, pad[2];
    int16_t road, tail;
} PathNode;
_Static_assert(sizeof(PathNode) == 0x1c, "PS1 path node size");
_Static_assert(offsetof(PathNode, road) == 0x18, "PS1 road offset");

typedef void (*Pursuit)(void *, int, int *);
typedef void (*AddressInit)(D1AddressSpace *);
typedef int (*AddressMap)(D1AddressSpace *, D1Address, void *, size_t);

static void *symbol(void *library, const char *name)
{
    void *result = dlsym(library, name);
    if (!result) {
        fprintf(stderr, "Missing symbol %s: %s\n", name, dlerror());
        exit(2);
    }
    return result;
}

static void store32(void *destination, uint32_t value)
{
    memcpy(destination, &value, sizeof(value));
}

static int exercise(Pursuit pursuit, unsigned char *allocation,
                    PathNode *nodes, int *same_road, const char *name,
                    int distance, int empty, int expected_x, int expected_z,
                    int expected_same_road)
{
    unsigned char expected[GUARD + OBJECT_SIZE + GUARD];
    unsigned char expected_nodes[GUARD + 3 * sizeof(PathNode) + GUARD];
    struct { int before[2], value[4], after[2]; } output;
    unsigned char *object = allocation + GUARD;
    memset(allocation, 0xa5, sizeof(expected));
    store32(object + HEAD_OFFSET, empty ? 0 : NODE_ADDRESS);
    store32(object + STATE_OFFSET, 0x12345678);
    memcpy(expected, allocation, sizeof(expected));
    memcpy(expected_nodes, (unsigned char *)nodes - GUARD, sizeof(expected_nodes));
    if (empty) store32(expected + GUARD + STATE_OFFSET, 0);
    for (size_t i = 0; i < sizeof(output) / sizeof(int); ++i)
        ((int *)&output)[i] = 0x5a5a5a5a;
    *same_road = 99;

    pursuit(object, distance, output.value);

    int ok = memcmp(expected, allocation, sizeof(expected)) == 0 &&
             memcmp(expected_nodes, (unsigned char *)nodes - GUARD, sizeof(expected_nodes)) == 0 &&
             output.before[0] == 0x5a5a5a5a && output.before[1] == 0x5a5a5a5a &&
             output.after[0] == 0x5a5a5a5a && output.after[1] == 0x5a5a5a5a &&
             output.value[1] == 0x5a5a5a5a && output.value[3] == 0x5a5a5a5a &&
             output.value[0] == expected_x && output.value[2] == expected_z &&
             *same_road == expected_same_road;
    printf("%s: %s (distance=%d, x=%d, z=%d, road=%d)\n",
           ok ? "PASS" : "FAIL", name, distance,
           output.value[0], output.value[2], *same_road);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s /path/to/libdriver.so\n", argv[0]);
        return 2;
    }
    void *library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!library) { fprintf(stderr, "dlopen: %s\n", dlerror()); return 2; }
    Pursuit pursuit = (Pursuit)symbol(library, "func_00064DEC");
    AddressInit initialize = (AddressInit)symbol(library, "d1_address_init");
    AddressMap map = (AddressMap)symbol(library, "d1_address_map");
    D1AddressSpace *space = symbol(library, "d1_game_addresses");
    int *target = symbol(library, "D_000C4C6C");
    int *same_road = symbol(library, "D_00097710");
    unsigned char *allocation = malloc(GUARD + OBJECT_SIZE + GUARD);
    unsigned char *node_allocation = malloc(GUARD + 3 * sizeof(PathNode) + GUARD);
    PathNode *nodes = node_allocation ? (PathNode *)(node_allocation + GUARD) : NULL;
    if (!allocation || !nodes || sizeof(void *) != 8 ||
        (uintptr_t)(allocation + GUARD) <= UINT32_MAX) {
        fprintf(stderr, "Regression requires a full-width ARM64 object pointer\n");
        return 2;
    }
    printf("Native object pointer: 0x%" PRIxPTR " (not address-mapped)\n",
           (uintptr_t)(allocation + GUARD));
    memset(node_allocation, 0xc3, GUARD + 3 * sizeof(PathNode) + GUARD);
    initialize(space);
    if (!map(space, NODE_ADDRESS, nodes, 3 * sizeof(*nodes))) {
        fprintf(stderr, "Could not map synthetic path nodes\n");
        return 2;
    }
    nodes[0] = (PathNode){NODE_ADDRESS + sizeof(*nodes), 0, 100, 200, {0}, 7, 0};
    nodes[1] = (PathNode){NODE_ADDRESS + 2 * sizeof(*nodes), 0, 1100, 200, {0}, 7, 0};
    nodes[2] = (PathNode){0, 0, 1100, 2200, {0}, 7, 0};
    target[0] = 2100; target[1] = 0; target[2] = 2200;
    int passed = 0, total = 0;
#define CHECK(name, distance, empty, x, z, road) \
    do { ++total; passed += exercise(pursuit, allocation, nodes, same_road, \
                                    name, distance, empty, x, z, road); } while (0)
    CHECK("empty path resets state without writing output", 400, 1,
          0x5a5a5a5a, 0x5a5a5a5a, 99);
    CHECK("negative distance clamps to first node", -50, 0, 100, 200, 1);
    CHECK("zero distance", 0, 0, 100, 200, 1);
    CHECK("first segment midpoint", 500, 0, 600, 200, 1);
    CHECK("exact segment boundary", 1000, 0, 1100, 200, 0);
    CHECK("later segment interpolation", 1500, 0, 1100, 700, 0);
    CHECK("last unit before path end", 2999, 0, 1100, 2199, 0);
    CHECK("fallback target interpolation", 3500, 0, 1600, 2200, 0);
    CHECK("fallback target reached", 4000, 0, 2100, 2200, 0);
    nodes[0].x = 1000; nodes[0].z = 1000;
    nodes[1].x = 0; nodes[1].z = 1000;
    nodes[2].x = 0; nodes[2].z = -1000;
    CHECK("negative x direction", 500, 0, 500, 1000, 1);
    CHECK("negative z on later segment", 1500, 0, 0, 500, 0);
    nodes[0].x = 100; nodes[0].z = 200;
    nodes[1].x = 1100; nodes[1].z = 1200;
    nodes[2].x = 2100; nodes[2].z = 1200;
    CHECK("diagonal approximate distance", 703, 0, 600, 700, 1);
    nodes[2].road = 8;
    CHECK("mixed road tags", 703, 0, 600, 700, 0);
#undef CHECK
    printf("Pursuit ABI regression: %d/%d passed\n", passed, total);
    free(node_allocation);
    free(allocation);
    dlclose(library);
    return passed == total ? 0 : 1;
}
