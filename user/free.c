#include "kernel/types.h"
#include "user/user.h"

int main(void){
  uint64 freemem = sysinfo();

  printf("Free memory: %d bytes\n", (int)freemem);
  
  exit(0);
}
