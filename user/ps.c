#include "user/user.h"
#include "kernel/param.h"
#include "kernel/proc.h"

void
printprocinfo(struct procinfo* procinfo) 
{
  printf("PID\tPPID\tSTATE\tMEM\tNAME\n");
  printf("%d\t%d\t%s\t%lu\t%s\n", procinfo->pid, procinfo->ppid, procinfo->state, procinfo->memsz, procinfo->name);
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