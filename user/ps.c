#include "user/user.h"
#include "kernel/param.h"
#include "kernel/proc.h"

void
printprocinfo(struct procinfo* pinfo) {
  printf("PID\tPPID\tSTATE\tMEMSZ\tNAME\n");
  printf("%d\t%d\t%d\t%lu\t%s\n", pinfo->pid, pinfo->ppid, pinfo->state, pinfo->memsz, pinfo->name);
}

struct procinfo* createbuffer() {
  struct procinfo* buffer = (struct procinfo*)malloc(NPROC * sizeof(struct procinfo));
  if (!buffer) {
    printf("Error: cannot allocate memory for process info buffer.\n");
    exit(1);
  }
  return buffer;
}

int
main (void) 
{
  struct procinfo* buffer = createbuffer();
  int nprocs = getprocs(buffer, NPROC);
  for (int i = 0; i < nprocs; i++)
    printprocinfo(&buffer[i]);
  free(buffer);
  exit(0);
}