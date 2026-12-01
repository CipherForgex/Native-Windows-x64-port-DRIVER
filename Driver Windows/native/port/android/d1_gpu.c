#include "d1_gpu.h"
#include <stdio.h>
#include <stdlib.h>

void *d1_gpu_host(const void *pointer) { return (void *)pointer; }
void *d1_gpu_from_address(uint64_t address) { return d1_require_address(d1_gpu_address(address)); }
D1Address d1_gpu_address(uint64_t address)
{
    /* The original signed -1 and unsigned all-ones are both list terminators. */
    if (address == UINT64_MAX) return UINT32_MAX;
    if (address > UINT32_MAX) { fprintf(stderr, "Driver: oversized GPU address\n"); abort(); }
    return (D1Address)address;
}

static void d1_gpu_require_tag(const void *primitive)
{
    if (!primitive || ((uintptr_t)primitive & 3u)) {
        fprintf(stderr, "Driver: null or unaligned GPU tag address %p\n", primitive);
        abort();
    }
}

void d1_gpu_set_link(void *primitive, D1Address next)
{
    d1_gpu_require_tag(primitive);
    if (next != UINT32_MAX && next > 0xffffffu) {
        fprintf(stderr, "Driver: GPU link outside 24-bit game address range: %08x\n", next);
        abort();
    }
    uint32_t tag = d1_address_load(primitive);
    d1_address_store(primitive, (tag & 0xff000000u) | (next & 0xffffffu));
}
D1Address d1_gpu_get_link(const void *primitive) { d1_gpu_require_tag(primitive); return d1_address_load(primitive) & 0xffffffu; }
void d1_gpu_add(void *ordering_entry, void *primitive)
{
    D1Address address = d1_require_encoding(primitive);
    d1_gpu_set_link(primitive, d1_gpu_get_link(ordering_entry));
    d1_gpu_set_link(ordering_entry, address);
}
