#include "types.h"

// Informações necessárias para exibição de processos
struct procinfo {
  char name[16];          // nome do processo
  int pid;                // PID do processo  
  int ppid;               // PID do processo pai
  char state[16];         // estado do processo  
  uint64 memsz;           // memória utilizada pelo processo
};

