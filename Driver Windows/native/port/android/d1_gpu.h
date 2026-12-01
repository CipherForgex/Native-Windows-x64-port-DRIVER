#ifndef D1_GPU_H
#define D1_GPU_H
#ifdef __cplusplus
extern "C" {
#endif
#include "d1_port.h"

void *d1_gpu_host(const void *pointer);
void *d1_gpu_from_address(uint64_t address);
D1Address d1_gpu_address(uint64_t address);
void d1_gpu_set_link(void *primitive, D1Address next);
D1Address d1_gpu_get_link(const void *primitive);
void d1_gpu_add(void *ordering_entry, void *primitive);

/* Both forms occur in the original code: a pointer to an OT entry and its
   32-bit game address. Select by C type without truncating host pointers. */
#define D1_GPU_HOST(value) _Generic((value), \
    int: d1_gpu_from_address, unsigned int: d1_gpu_from_address, \
    long: d1_gpu_from_address, unsigned long: d1_gpu_from_address, \
    long long: d1_gpu_from_address, unsigned long long: d1_gpu_from_address, \
    default: d1_gpu_host)(value)
#define D1_GPU_ADDRESS(value) _Generic((value), \
    int: d1_gpu_address, unsigned int: d1_gpu_address, \
    long: d1_gpu_address, unsigned long: d1_gpu_address, \
    long long: d1_gpu_address, unsigned long long: d1_gpu_address, \
    default: d1_require_encoding)(value)
#ifdef __cplusplus
}
#endif
#endif
