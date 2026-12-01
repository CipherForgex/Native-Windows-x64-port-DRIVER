#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
unsigned char pc_psxram[0x200000],pc_scratchpad[4096];
extern void func_00077E48(void),func_00077E98(void);
extern int func_00078F68(int,char *,int),func_000789B8(int,char *,void *,int,int);
extern int func_00078798(int,char *,void *,int,int),func_00078E4C(int,int *,int *);
extern int func_00078BD8(int,char *,void *,int *,int,int);
int main(int argc,char **argv) {
    assert(argc==2);
    FILE *old=fopen(argv[1],"rb");
    if(old){fclose(old);fprintf(stderr,"Refusing to overwrite existing test card\n");return 2;}
    assert(!_putenv_s("D1_MCARD",argv[1]));
    func_00077E48();
    assert(!func_00078F68(0,"WINDOWS-TEST-A",1));
    assert(!func_00078F68(0,"WINDOWS-TEST-B",1));
    unsigned char written[128],readback[128];int result,command;
    for(int pass=0;pass<2;pass++) {
        for(int i=0;i<128;i++)written[i]=(unsigned char)(i+pass*31);
        assert(func_000789B8(0,"WINDOWS-TEST-A",written,0,128));
        assert(func_00078E4C(1,&command,&result)==1 && result==0);
        assert(func_00078798(0,"WINDOWS-TEST-A",readback,0,128));
        assert(func_00078E4C(1,&command,&result)==1 && result==0);
        assert(!memcmp(written,readback,128));
    }
    unsigned char dir[96];memset(dir,0xa5,sizeof dir);int count=0;
    assert(!func_00078BD8(0,"*",dir,&count,0,2) && count==2);
    assert(!strcmp((char *)dir,"WINDOWS-TEST-A"));
    assert(!strcmp((char *)dir+40,"WINDOWS-TEST-B"));
    for(int i=80;i<96;i++)assert(dir[i]==0xa5);
    FILE *f=fopen(argv[1],"rb");assert(f);
    assert(!fseek(f,8192,SEEK_SET));assert(fread(readback,1,128,f)==128);
    assert(!memcmp(written,readback,128));
    assert(!fseek(f,0,SEEK_END));assert(ftell(f)==131072);fclose(f);
    func_00077E98();assert(!remove(argv[1]));
    puts("PASS: Windows save creation, replacement, disk contents and 40-byte directory stride");
}
