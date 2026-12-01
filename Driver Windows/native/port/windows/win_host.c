#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0602
#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include "d1_port.h"
extern unsigned char pc_psxram[0x200000], pc_scratchpad[4096];
void d1_map_windows_image(void) {
    unsigned char *base=(unsigned char *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER *dos=(IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS64 *nt=(IMAGE_NT_HEADERS64 *)(base+dos->e_lfanew);
    IMAGE_SECTION_HEADER *section=IMAGE_FIRST_SECTION(nt);
    uint32_t data=0x400000;
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;i++,section++) {
        if(!(section->Characteristics & IMAGE_SCN_MEM_READ)) continue;
        uintptr_t lo=(uintptr_t)(base+section->VirtualAddress),end=lo+section->Misc.VirtualSize;
        while(lo<end) {
            uintptr_t stop=end;
            struct {uintptr_t lo,hi;} excluded[]={
                {(uintptr_t)pc_psxram,(uintptr_t)pc_psxram+sizeof(pc_psxram)},
                {(uintptr_t)pc_scratchpad,(uintptr_t)pc_scratchpad+sizeof(pc_scratchpad)}};
            int skip=0;
            for(unsigned j=0;j<2;j++) {
                if(lo>=excluded[j].lo && lo<excluded[j].hi) {lo=excluded[j].hi;skip=1;break;}
                if(excluded[j].lo>lo && excluded[j].lo<stop)stop=excluded[j].lo;
            }
            if(skip)continue;
            int writable=(section->Characteristics & IMAGE_SCN_MEM_WRITE)!=0;
            uint32_t address=writable?data:0x20000000+(uint32_t)(lo-(uintptr_t)base);
            if(!d1_address_map(&d1_game_addresses,address,(void *)lo,stop-lo))abort();
            if(writable)data=(data+(uint32_t)(stop-lo)+4095)&~4095u;
            lo=stop;
        }
    }
}
void d1_map_windows_stack(void) {
    ULONG_PTR low,high;
    GetCurrentThreadStackLimits(&low,&high);
    if(high-low>0x200000 || !d1_address_map(&d1_game_addresses,0x200000,(void *)low,high-low))abort();
}
int d1_executable_path(char *path,unsigned size) {
    DWORD n=GetModuleFileNameA(NULL,path,size);
    if(!n || n>=size)return -1;
    for(DWORD i=0;i<n;i++)if(path[i]=='\\')path[i]='/';
    return (int)n;
}
int d1_replace_file(const char *from,const char *to) {
    return MoveFileExA(from,to,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)?0:-1;
}
