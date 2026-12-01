#include "d1_address.h"
#include <string.h>

static D1Address canonical(D1Address address)
{
    /* original console cached/uncached aliases. Other high values are not RAM aliases. */
    if ((address & 0xe0000000u) == 0x80000000u ||
        (address & 0xe0000000u) == 0xa0000000u)
        return address & 0x1fffffffu;
    return address;
}

void d1_address_init(D1AddressSpace *space) { memset(space, 0, sizeof(*space)); }

int d1_address_map(D1AddressSpace *space, D1Address address, void *host, size_t size)
{
    address = canonical(address);
    if (!host || !size || size > UINT32_MAX ||
        (uint64_t)address + size > UINT64_C(0x100000000) ||
        (uintptr_t)host > UINTPTR_MAX - size || space->region_count == D1_MAX_REGIONS)
        return 0;
    for (size_t i = 0; i < space->region_count; ++i) {
        const D1Region *r = &space->regions[i];
        if ((uint64_t)address < (uint64_t)r->address + r->size &&
            (uint64_t)r->address < (uint64_t)address + size) return 0;
        if ((uintptr_t)host < (uintptr_t)r->host + r->size &&
            (uintptr_t)r->host < (uintptr_t)host + size) return 0;
    }
    space->regions[space->region_count++] = (D1Region){address, (uint32_t)size, host};
    return 1;
}

void *d1_address_decode(const D1AddressSpace *space, D1Address address, size_t size)
{
    if (!address) return NULL; /* Kernel address zero is accessed explicitly as RAM, not a pointer. */
    address = canonical(address);
    for (size_t i = 0; i < space->region_count; ++i) {
        const D1Region *r = &space->regions[i];
        if (address < r->address) continue;
        uint64_t offset = (uint64_t)address - r->address;
        if (offset <= r->size && size <= r->size - offset) return r->host + offset;
    }
    return NULL;
}

int d1_address_encode(const D1AddressSpace *space, const void *host, size_t size, D1Address *out)
{
    if (!out) return 0;
    if (!host) { if (size) return 0; *out = 0; return 1; }
    uintptr_t pointer = (uintptr_t)host;
    for (size_t i = 0; i < space->region_count; ++i) {
        const D1Region *r = &space->regions[i];
        if (pointer < (uintptr_t)r->host) continue;
        uintptr_t offset = pointer - (uintptr_t)r->host;
        if (offset <= r->size && size <= r->size - offset &&
            (uint64_t)r->address + offset <= UINT32_MAX) {
            *out = r->address + (uint32_t)offset;
            if (!*out) *out = 0x80000000u; /* Distinguish RAM byte zero from NULL. */
            return 1;
        }
    }
    return 0;
}

int d1_function_map(D1AddressSpace *space, D1Address address, D1Function function)
{
    address = canonical(address);
    if (!address || !function) return 0;
    for (size_t i = 0; i < space->function_count; ++i) {
        D1FunctionEntry *entry = &space->functions[i];
        if (entry->address == address) { entry->function = function; return 1; }
    }
    if (space->function_count == D1_MAX_FUNCTIONS) return 0;
    space->functions[space->function_count++] = (D1FunctionEntry){address, function};
    return 1;
}

D1Function d1_function_decode(const D1AddressSpace *space, D1Address address)
{
    address = canonical(address);
    for (size_t i = 0; i < space->function_count; ++i)
        if (space->functions[i].address == address) return space->functions[i].function;
    return NULL;
}

D1Address d1_address_load(const void *bytes)
{
    const uint8_t *p = bytes;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void d1_address_store(void *bytes, D1Address address)
{
    uint8_t *p = bytes;
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(address >> (i * 8));
}
