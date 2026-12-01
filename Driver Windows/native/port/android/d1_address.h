#ifndef D1_ADDRESS_H
#define D1_ADDRESS_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
#include <stdint.h>

/* An address in the game's data, never a truncated host pointer. */
typedef uint32_t D1Address;
typedef void (*D1Function)(void);
enum { D1_MAX_REGIONS = 128, D1_MAX_FUNCTIONS = 4096 };
typedef struct {
    D1Address address;
    uint32_t size;
    unsigned char *host;
} D1Region;
typedef struct { D1Address address; D1Function function; } D1FunctionEntry;
typedef struct {
    D1Region regions[D1_MAX_REGIONS];
    size_t region_count;
    D1FunctionEntry functions[D1_MAX_FUNCTIONS];
    size_t function_count;
} D1AddressSpace;

void d1_address_init(D1AddressSpace *space);
int d1_address_map(D1AddressSpace *space, D1Address address, void *host, size_t size);
void *d1_address_decode(const D1AddressSpace *space, D1Address address, size_t size);
int d1_address_encode(const D1AddressSpace *space, const void *host, size_t size, D1Address *out);
int d1_function_map(D1AddressSpace *space, D1Address address, D1Function function);
D1Function d1_function_decode(const D1AddressSpace *space, D1Address address);
/* Bytes on disc are little-endian, regardless of host alignment. */
D1Address d1_address_load(const void *bytes);
void d1_address_store(void *bytes, D1Address address);
#ifdef __cplusplus
}
#endif
#endif
