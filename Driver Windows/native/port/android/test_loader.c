#include <dlfcn.h>
#include <stdio.h>
int main(int argc,char **argv) {
 if(argc!=3) return 2;
 void *library=dlopen(argv[1],RTLD_NOW);
 if(!library){fprintf(stderr,"%s\n",dlerror());return 3;}
 int (*validate)(const char*)=(int(*)(const char*))dlsym(library,"d1_validate_data");
 if(!validate)return 4;
 return validate(argv[2]);
}
