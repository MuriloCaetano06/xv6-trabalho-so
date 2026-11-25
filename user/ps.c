#include "user/user.h"
#include "kernel/param.h"
#include "kernel/proc.h"

void
printprocinfo(struct procinfo* pinfo) {
  printf("PID\tPPID\tSTATE\tMEMSZ\tNAME\n");
  printf("%d\t%d\t%s\t%lu\t%s\n", pinfo->pid, pinfo->ppid, pinfo->state, pinfo->memsz, pinfo->name);
}

int
main (void) 
{
  struct procinfo buffer[NPROC];
  int nprocs = getprocs(buffer, NPROC);
  for (int i = 0; i < nprocs; i++)
    printprocinfo(&buffer[i]);
  exit(0);
}