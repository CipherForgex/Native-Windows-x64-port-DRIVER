#include "d1_port.h"
#include <stdio.h>
#include <stdlib.h>

D1AddressSpace d1_game_addresses;

void *d1_host_pointer(const void *pointer) { return (void *)pointer; }
D1Address d1_legacy_address(uint64_t value)
{
    if (value > UINT32_MAX && value < UINT64_C(0xffffffff80000000)) {
        fprintf(stderr, "Driver: integer does not fit a legacy address\n");
        abort();
    }
    return (D1Address)value;
}
void *d1_decode_integer(uint64_t value) { return d1_require_address(d1_legacy_address(value)); }
void *d1_store_integer(D1Address *field, uint64_t value)
{
    *field = d1_legacy_address(value);
    return d1_require_address(*field);
}

D1Address d1_encode_function(D1Function function)
{
    if (!function) return 0;
    for (size_t i = 0; i < d1_game_addresses.function_count; ++i)
        if (d1_game_addresses.functions[i].function == function)
            return d1_game_addresses.functions[i].address;
    D1Address address = 0x10000000u;
    while (d1_function_decode(&d1_game_addresses, address)) address += 4;
    if (!d1_function_map(&d1_game_addresses, address, function)) abort();
    return address;
}

void *d1_store_pointer(D1Address *field, const void *pointer)
{
    *field = d1_require_encoding(pointer);
    return (void *)pointer;
}

void *d1_advance_pointer(D1Address *field, int64_t bytes, int post)
{
    D1Address old = *field;
    int64_t next = (int64_t)old + bytes;
    if (next < 0 || next > UINT32_MAX) abort();
    void *next_pointer = d1_require_address((D1Address)next);
    void *old_pointer = d1_require_address(old);
    *field = (D1Address)next;
    return post ? old_pointer : next_pointer;
}

void *d1_require_address(D1Address address)
{
    if (!address) return NULL;
    void *pointer = d1_address_decode(&d1_game_addresses, address, 0);
    if (!pointer) {
        fprintf(stderr, "Driver: unmapped game address 0x%08x\n", address);
        abort();
    }
    return pointer;
}

D1Address d1_require_encoding(const void *pointer)
{
    D1Address address;
    if (!d1_address_encode(&d1_game_addresses, pointer, 0, &address)) {
        fprintf(stderr, "Driver: unregistered native allocation %p\n", pointer);
        abort();
    }
    return address;
}

D1Function d1_require_function(D1Address address)
{
    D1Function function = d1_function_decode(&d1_game_addresses, address);
    if (!function) {
        fprintf(stderr, "Driver: unmapped callback 0x%08x\n", address);
        abort();
    }
    return function;
}
