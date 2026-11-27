#include "kernel/types.h"
#include "kernel/sysdata.h"
#include "user/user.h"

int main(void){
  sysdata meminfo;
  if(sysinfo(&meminfo) < 0){
    fprintf(2, "free: falha ao buscar sysinfo\n");
    exit (1);
  }

  printf("Allocable memory: %ld bytes\n", meminfo.allocmem);
  printf("Free memory: %ld bytes\n", meminfo.freemem);

  exit(0);
}
