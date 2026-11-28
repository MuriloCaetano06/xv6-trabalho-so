#include "kernel/types.h"
#include "kernel/sysmem.h"
#include "user/user.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
//testes da syscall sysinfo

int failures = 0;

int main(void);

void
testmessage(int result, char name[])
{
  if (result) {
    printf("PASS: %s\n", name);
  } else {
    printf("FAIL: %s\n", name);
    failures++;
  }
}

uint64
lerfree()
{
  sysmem meminfo;
  if (sysinfo(&meminfo) < 0) {
    fprintf(2, "sysinfotest: falha ao buscar sysinfo\n");
    exit(1);
  }
  return meminfo.freemem;
}

void
testconsis()
{
  printf(
    "Teste 1:Sucesso e Consistência. \nEspera-se valores iguais ao rodar consecutivamente.\n");
  sysmem meminfo[2];
  for (int i = 0; i < 2; i++) {
    if (sysinfo(&meminfo[i]) < 0) {
      fprintf(2, "sysinfotest: falha ao buscar sysinfo\n");
      exit(1);
    }
  }
  for (int i = 0; i < 2; i++) {
    printf("Allocable memory: %ld bytes\n", meminfo[i].allocmem);
    printf("Free memory: %ld bytes\n", meminfo[i].freemem);
  }
  testmessage(meminfo[0].allocmem == meminfo[1].allocmem &&
                meminfo[0].freemem == meminfo[1].freemem,
              "Memória consistente");
  testmessage(meminfo[0].freemem % PGSIZE == 0, "freemem múltiplo de 4096");
  testmessage(meminfo[0].freemem <= meminfo[0].allocmem, "freemem <= allocmem");
}

void
testponteiros()
{
  printf(
    "\nTeste 2: Ponteiros inválidos.\nEspera-se retorno -1 em todos e o kernel continuar funcionando.\n");

  testmessage(sysinfo((void *)0) == -1, "ponteiro nulo");
  testmessage(sysinfo((void *)0x80000000UL) == -1,
              "endereço do kernel (0x80000000)");
  testmessage(sysinfo((void *)MAXVA) == -1, "MAXVA");
  testmessage(sysinfo((void *)~0UL) == -1, "endereço 0xFFFFFFFFFFFFFFFF");
  testmessage(sysinfo((void *)TRAMPOLINE) == -1, "trampoline (sem PTE_U)");
  testmessage(sysinfo((void *)TRAPFRAME) == -1, "trapframe (sem PTE_U)");
  testmessage(sysinfo((void *)main) == -1,
              "texto do programa (somente leitura)");

  // Alinha o fim do heap a uma página para controlar a fronteira.
  uint64 cur = (uint64)sbrk(0);
  if (cur % PGSIZE)
    sbrk(PGSIZE - cur % PGSIZE);
  uint64 top = (uint64)sbrk(0);

  // sizeof(sysmem) == 16: 8 bytes caem na última página válida, 8 fora.
  testmessage(sysinfo((void *)(top - 8)) == -1,
              "buffer cruzando o fim do heap");
  testmessage(sysinfo((void *)top) == -1, "logo acima de sz (não mapeado)");
  testmessage(sysinfo((void *)(top + 100 * PGSIZE)) == -1, "bem acima de sz");

  sysmem meminfo;
  testmessage(sysinfo(&meminfo) == 0,
              "sysinfo válido após ponteiros inválidos");
}

void
testefeito()
{
  printf("\nTeste 3: Efeito de alocação e liberação.\n");
  int n = 10;

  // eager
  uint64 mem0 = lerfree();
  char *p = sbrk(n * PGSIZE);
  testmessage(p != SBRK_ERROR, "sbrk eager com sucesso");
  uint64 mem1 = lerfree();
  printf("eager: antes=%ld depois=%ld queda=%ld bytes\n", mem0, mem1,
         mem0 - mem1);
  testmessage(mem0 - mem1 >= (uint64)n * PGSIZE,
              "sbrk eager reduz freemem em >= n páginas");

  sbrk(-n * PGSIZE);
  uint64 mem2 = lerfree();
  printf("liberação: freemem=%ld (inicial=%ld)\n", mem2, mem0);
  testmessage(mem2 == mem0, "sbrk negativo restaura freemem");

  // lazy
  mem0 = lerfree();
  p = sbrklazy(n * PGSIZE);
  testmessage(p != SBRK_ERROR, "sbrklazy com sucesso");
  mem1 = lerfree();
  testmessage(mem1 == mem0, "sbrklazy sem tocar não altera freemem");

  for (int i = 0; i < n; i++) {
    p[i * PGSIZE] = 1; // dispara vmfault, que aloca a página
  }
  mem2 = lerfree();
  printf("lazy: antes=%ld após tocar=%ld queda=%ld bytes\n", mem0, mem2,
         mem0 - mem2);
  testmessage(mem0 - mem2 >= (uint64)n * PGSIZE,
              "sbrklazy tocado reduz freemem em >= n páginas");

  sbrk(-n * PGSIZE);
  testmessage(lerfree() == mem0, "liberar região lazy restaura freemem");
}

void
testfork()
{
  printf(
    "\nTeste 4: fork/exit sem vazamento.\nEspera-se freemem igual ao original após os wait.\n");

  uint64 mem0 = lerfree();
  int ok = 1;
  for (int i = 0; i < 20; i++) {
    int pid = fork();
    //fork falhou
    if (pid < 0) {
      ok = 0;
      break;
    }
    //é processo filho
    if (pid == 0) {
      if (sbrk(50 * PGSIZE) == SBRK_ERROR)
        exit(1);
      exit(0);
    }
    int st;
    //pai espera o filho, filho escreve código de saida em st
    wait(&st);
    if (st != 0)
      ok = 0;
  }
  testmessage(ok, "20 filhos alocaram e terminaram com sucesso");
  uint64 mem1 = lerfree();
  printf("antes=%ld depois=%ld\n", mem0, mem1);
  testmessage(mem1 == mem0, "freemem volta ao valor original");
}

void
testconcorrencia()
{
  printf(
    "\nTeste 5: Concorrência (8 filhos).\nEspera-se nenhuma leitura inconsistente e freemem igual ao inicial.\n(Teste pode demorar alguns segundos.)\n");
  //numero de filhos
  int nchl = 8;

  uint64 mem0 = lerfree();
  int iniciados = 0;

  for (int i = 0; i < nchl; i++) {
    int pid = fork();
    if (pid < 0)
      break;
    if (pid == 0) {
      for (int j = 0; j < 200; j++) {
        sysmem meminfo;
        if (sbrk(PGSIZE) == SBRK_ERROR)
          exit(2);
        if (sysinfo(&meminfo) < 0)
          exit(3);
        // Invariantes válidos em qualquer interleaving:
        // múltiplo de página, <= allocmem e <= mem0
        // (o pai não libera nada enquanto os filhos rodam).
        if (meminfo.freemem % PGSIZE != 0 ||
            meminfo.freemem > meminfo.allocmem || meminfo.freemem > mem0)
          exit(4);
        if (sbrk(-PGSIZE) == SBRK_ERROR)
          exit(5);
      }
      exit(0);
    }
    iniciados++;
  }

  int ruins = 0;
  for (int i = 0; i < iniciados; i++) {
    int st;
    wait(&st);
    if (st != 0) {
      printf("filho terminou com código %d\n", st);
      ruins++;
    }
  }
  testmessage(iniciados == nchl, "todos os filhos foram criados");
  testmessage(ruins == 0, "nenhum filho viu leitura inconsistente");
  uint64 mem1 = lerfree();
  printf("antes=%ld depois=%ld\n", mem0, mem1);
  testmessage(mem1 == mem0, "freemem igual ao inicial após todos os wait");
}

int
main(void)
{
  testconsis();
  testponteiros();
  testefeito();
  testfork();
  testconcorrencia();

  printf("\n%s: %d falha(s)\n", failures ? "RESULTADO FAIL" : "RESULTADO OK",
         failures);
  exit(failures != 0);
}
