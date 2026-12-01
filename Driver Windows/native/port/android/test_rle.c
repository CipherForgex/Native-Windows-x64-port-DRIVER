/* Regression: translated RLE must translate register addresses on ARM64.
 * Fixture covers minimum/maximum literal and run counts and exact output limits.
 * Link with asm_rle.c and d1_address_runtime, not the full game/renderer. */
#include "asm_pc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

MipsRegs R;

enum { OUTPUT_BYTES=0x8000, GUARD_BYTES=16, INPUT_CAPACITY=0x10000 };

int main(void)
{
    unsigned char *input=malloc(INPUT_CAPACITY);
    unsigned char *guarded=malloc(OUTPUT_BYTES+2*GUARD_BYTES);
    unsigned char *expected=malloc(OUTPUT_BYTES);
    assert(input && guarded && expected);
    assert(sizeof(void *)==8);
    d1_address_init(&d1_game_addresses);
    assert(d1_address_map(&d1_game_addresses,0x100000,input,INPUT_CAPACITY));
    assert(d1_address_map(&d1_game_addresses,0x120000,guarded,OUTPUT_BYTES+2*GUARD_BYTES));

    for (unsigned alignment=0; alignment<4; ++alignment) {
        unsigned char *encoded=input+alignment;
        size_t n=0, written=0;
        memset(input,0x6e,INPUT_CAPACITY);
        memset(guarded,0xa5,OUTPUT_BYTES+2*GUARD_BYTES);
        /* 125 fixed 262-byte output groups = 32750 bytes. */
        for (unsigned group=0; group<125; ++group) {
            encoded[n++]=0; encoded[n++]=0x19;
            expected[OUTPUT_BYTES-1-written++]=0x19;
            encoded[n++]=0xff; encoded[n++]=0x7b;
            for (unsigned i=0;i<3;++i) expected[OUTPUT_BYTES-1-written++]=0x7b;
            encoded[n++]=0x7f;
            for (unsigned i=0;i<128;++i) {
                encoded[n++]=(unsigned char)i;
                expected[OUTPUT_BYTES-1-written++]=(unsigned char)i;
            }
            encoded[n++]=0x80; encoded[n++]=0xc3;
            for (unsigned i=0;i<130;++i) expected[OUTPUT_BYTES-1-written++]=0xc3;
        }
        /* A final literal packet ends exactly at dst[0]. */
        encoded[n++]=17;
        for (unsigned i=0;i<18;++i) {
            encoded[n++]=(unsigned char)(0xe0+i);
            expected[OUTPUT_BYTES-1-written++]=(unsigned char)(0xe0+i);
        }
        assert(written==OUTPUT_BYTES && n<INPUT_CAPACITY-4);
        unsigned char *destination=guarded+GUARD_BYTES;
        void *end=func_00035B5C(destination,encoded);
        assert(end==encoded+n);
        assert(memcmp(destination,expected,OUTPUT_BYTES)==0);
        for (unsigned i=0;i<GUARD_BYTES;++i) {
            assert(guarded[i]==0xa5);
            assert(guarded[GUARD_BYTES+OUTPUT_BYTES+i]==0xa5);
        }
        assert(encoded[n]==0x6e);
    }
    free(expected);free(guarded);free(input);
    puts("PASS: native translated RLE, signed run counts, literal counts, reverse output, guards, source return and 4 alignments");
    return 0;
}
