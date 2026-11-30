#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/procinfo.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
#include "user/user.h"

int failures = 0;

int main(void);

void
testmessage(int result, const char *name)
{
  if (result) {
    printf("PASS: %s\n", name);
  } else {
    printf("FAIL: %s\n", name);
    failures++;
  }
}

void
testempty(void)
{
  struct procinfo buffer[NPROC];

  printf("Teste 1: limite igual a zero.\n");
  testmessage(getprocs(buffer, 0) == 0, "getprocs retorna zero registros");
}

void
testpointers(void)
{
  printf("\nTeste 2: ponteiros inválidos.\n");
  testmessage(getprocs((void *)0, 1) == -1, "getprocs rejeita ponteiro nulo");
  testmessage(getprocs((void *)KERNBASE, 1) == -1,
              "getprocs rejeita endereço da região do kernel");
  testmessage(getprocs((void *)TRAMPOLINE, 1) == -1,
              "getprocs rejeita endereço do trampoline");
  testmessage(getprocs((void *)TRAPFRAME, 1) == -1,
              "getprocs rejeita endereço do trapframe");
  testmessage(getprocs((void *)main, 1) == -1,
              "getprocs rejeita página sem permissão de escrita");

  uint64 current = (uint64)sbrk(0);
  if (current % PGSIZE)
    sbrk(PGSIZE - current % PGSIZE);
  uint64 top = (uint64)sbrk(0);

  testmessage(getprocs((void *)top, 1) == -1,
              "getprocs rejeita endereço fora da região mapeada");
  testmessage(getprocs((void *)(top - 1), 1) == -1,
              "getprocs rejeita buffer que ultrapassa o fim da região mapeada");
}

void
testvalidpointer(void)
{
  struct procinfo buffer;

  printf("\nTeste 3: ponteiro válido.\n");
  memset(&buffer, 0, sizeof(buffer));
  int result = getprocs(&buffer, 1);
  testmessage(result == 1 && buffer.pid > 0 && buffer.name[0] != '\0' &&
                buffer.state[0] != '\0',
              "getprocs preenche o buffer válido");
}

void
testlimit(void)
{
  struct procinfo buffer[NPROC];
  int control[2];
  if (pipe(control) < 0) {
    fprintf(2, "getprocstest: falha ao criar pipe\n");
    exit(1);
  }

  printf("\nTeste 4: limite acima de NPROC e capacidade proc[NPROC].\n");
  testmessage(getprocs(buffer, NPROC + 1) == -1,
              "getprocs rejeita um limite maior que NPROC");

  int created = 0;
  int fork_failed = 0;
  for (int i = 0; i < NPROC + 1; i++) {
    int pid = fork();
    if (pid < 0) {
      fork_failed = 1;
      break;
    }
    if (pid == 0) {
      char token;
      close(control[1]);
      int n = read(control[0], &token, 1);
      close(control[0]);
      exit(n == 1 ? 0 : 1);
    }
    created++;
  }

  close(control[0]);
  int full_result = getprocs(buffer, NPROC);
  printf("Filhos criados: %d; processos listados: %d; NPROC: %d\n", created,
         full_result, NPROC);

  testmessage(fork_failed, "fork impede ultrapassar a capacidade de processos");
  testmessage(full_result == NPROC,
              "getprocs retorna NPROC registros com proc[NPROC] cheio");

  char token = 'x';
  int released = 0;
  while (released < created && write(control[1], &token, 1) == 1)
    released++;
  close(control[1]);
  testmessage(released == created, "todos os filhos receberam liberação");

  int children_ok = released == created;
  for (int i = 0; i < created; i++) {
    int status;
    if (wait(&status) < 0 || status != 0)
      children_ok = 0;
  }
  testmessage(children_ok, "todos os filhos terminaram e foram recolhidos");
}

int
main(void)
{
  testempty();
  testpointers();
  testvalidpointer();
  testlimit();

  printf("\n%s: %d falha(s)\n", failures ? "RESULTADO FAIL" : "RESULTADO OK",
         failures);
  exit(failures != 0);
}
