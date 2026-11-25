#include "user/user.h"
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/proc.h"

void
printprocinfo(struct procinfo* pinfo) {
  printf("PID\tPPID\tSTATE\tMEMSZ\tNAME\n");
  printf("%d\t%d\t%d\t%lu\t%s\n", pinfo->pid, pinfo->ppid, pinfo->state, pinfo->memsz, pinfo->name);
}

int
main (int argc, char **argv) 
{
  // generate a function on user mode
  struct procinfo* procs = (struct procinfo*) malloc(NPROC * sizeof(struct procinfo));
  int nprocs = getprocs(procs, NPROC);
  for (int i = 0; i < nprocs; i++) {
    printprocinfo(&procs[i]);
  }
  exit(0);
}