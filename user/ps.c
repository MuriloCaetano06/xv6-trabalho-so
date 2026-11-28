#include "user/user.h"
#include "kernel/param.h"
#include "kernel/procinfo.h"

void
printprocinfo(struct procinfo *procinfo)
{
  printf("%d\t%d\t%s\t%lu\t%s\n", procinfo->pid, procinfo->ppid,
         procinfo->state, procinfo->memsz, procinfo->name);
}

int
main(void)
{
  struct procinfo buffer[NPROC];

  // função retorna o número de processos obtidos
  int nprocs = getprocs(buffer, NPROC);

  // verificação de erros na função
  if (nprocs < 0) {
    fprintf(2, "ps: error to get process information\n");
    exit(1);
  }
  if (nprocs > NPROC) {
    fprintf(2, "ps: invalid response\n");
    exit(1);
  }
  printf("PID\tPPID\tSTATE\t\tMEM\tNAME\n");
  for (int i = 0; i < nprocs; i++)
    printprocinfo(&buffer[i]);
  exit(0);
}