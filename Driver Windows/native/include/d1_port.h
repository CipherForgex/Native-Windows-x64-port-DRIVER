#ifndef D1_PORT_H
#define D1_PORT_H
#ifdef __cplusplus
extern "C" {
#endif
#ifdef D1_ADDRESS32
#include "d1_address.h"
extern D1AddressSpace d1_game_addresses;
void *d1_require_address(D1Address address);
D1Address d1_require_encoding(const void *pointer);
D1Function d1_require_function(D1Address address);
D1Address d1_encode_function(D1Function function);
void *d1_store_pointer(D1Address *field, const void *pointer);
void *d1_host_pointer(const void *pointer);
D1Address d1_legacy_address(uint64_t value);
void *d1_decode_integer(uint64_t value);
void *d1_store_integer(D1Address *field, uint64_t value);
void *d1_advance_pointer(D1Address *field, int64_t bytes, int post);
/* Existing code mixes encoded addresses and native pointers at API boundaries.
 * Select by type, rather than guessing from numeric address ranges. */
#define D1_SELECT(value, integer_function, pointer_function) _Generic((value), \
    int: integer_function, unsigned int: integer_function, \
    long: integer_function, unsigned long: integer_function, \
    long long: integer_function, unsigned long long: integer_function, \
    default: pointer_function)
#define D1_RESOLVE(value) D1_SELECT(value, d1_decode_integer, d1_host_pointer)(value)
#define D1_PTR(T, address) ((T *)D1_RESOLVE(address))
#define D1_CAST_PTR(T, address) ((T)D1_RESOLVE(address))
#define D1_ENCODE(pointer) D1_SELECT(pointer, d1_legacy_address, d1_require_encoding)(pointer)
#define D1_FUNCTION_ENCODE(function) d1_encode_function((D1Function)(function))
#define D1_FUNCTION_PTR(T, address) ((T)d1_require_function(address))
#define D1_STORE_FUNCTION(field, function) ((field) = D1_FUNCTION_ENCODE(function))
#define D1_STORE_PTR(field, pointer) D1_SELECT(pointer, d1_store_integer, d1_store_pointer)(&(field), (pointer))
#define D1_ADVANCE_PTR(T, field, count, post) ((T)d1_advance_pointer(&(field), (int64_t)(count) * (int64_t)sizeof(*(T)0), (post)))
#define D1_LOAD_PTR(T, storage) ((T)d1_require_address(d1_address_load(storage)))
#define D1_HOST_BITS(pointer) ((uintptr_t)(pointer))
#define D1_MENU_VOID(name, address) ((D1Address)(address))
#define D1_MENU_INT(name, address) ((D1Address)(address))
#define D1_CALL_VOID(field) ((void (*)(void))d1_require_function(field))()
#define D1_CALL_INT(field) ((int (*)(void))d1_require_function(field))()
#else
#define D1_PTR(T, address) ((T *)(address))
#define D1_CAST_PTR(T, address) ((T)(address))
#define D1_ENCODE(pointer) ((unsigned int)(pointer))
#define D1_FUNCTION_ENCODE(function) ((unsigned int)(function))
#define D1_FUNCTION_PTR(T, address) ((T)(address))
#define D1_STORE_FUNCTION(field, function) ((field) = (function))
#define D1_STORE_PTR(field, pointer) ((field) = (pointer))
#define D1_ADVANCE_PTR(T, field, count, post) ((post) ? ((field) += (count), (field) - (count)) : ((field) += (count)))
#define D1_LOAD_PTR(T, storage) (*(T *)(storage))
#define D1_HOST_BITS(pointer) ((unsigned int)(pointer))
#define D1_MENU_VOID(name, address) ((void (*)())name)
#define D1_MENU_INT(name, address) ((int (*)())name)
#define D1_CALL_VOID(field) (field)()
#define D1_CALL_INT(field) (field)()
#endif
#ifdef D1_ADDRESS32
#include "d1_address.h"
#define D1_PTR_TYPE(T) D1Address
#define D1_PTR_VALUE(T) D1Address
#define D1_LONG int32_t
#define D1_ULONG uint32_t
#define D1_FN_FIELD(T, name) D1Address name
#else
#define D1_PTR_TYPE(T) T *
#define D1_PTR_VALUE(T) __typeof__((T)0)
#define D1_LONG long
#define D1_ULONG unsigned long
#define D1_FN_FIELD(T, name) T (*name)()
#endif

#ifdef __cplusplus
}
#endif
#endif
