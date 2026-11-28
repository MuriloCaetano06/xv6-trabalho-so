#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "procinfo.h"
#include "vm.h"
#include "sysmem.h"
#include "sysdata.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

// TODO: implementar as funções abaixo (utilizadas em modo KERNEL!)

uint64
sys_uname(void) // Implementação da chamada de sistema uname
{
  uint64 addr;

  argaddr(0, &addr);

  struct sysdata info = {.sysname = SYSNAME,
                         .sysversion = "xv6-riscv (commit " XV6_COMMIT ")",
                         .sysarq = SYSARCH};

  if (copyout(
        myproc()->pagetable,
        myproc()
          ->sz, // Copia os dados do espaço de kernel para o espaço de usuário
        addr, (char *)&info, sizeof(info)) < 0) // no caso de erro, retorna -1
    return -1;

  return 0;
}

uint64
sys_getprocs(void)
{
  uint64 addr;
  // argaddr obtém o endereço de memória do buffer
  argaddr(0, &addr);

  int max;
  // argint obtém a quantidade máxima de processos suportados para exibição
  argint(1, &max);
  // verificação de eventuais erros na definição de max
  if (max < 0 || max > NPROC)
    return -1;
  if (max == 0)
    return 0;

  struct procinfo *buffer;
  // aloca uma página, em espaco de kernel, para o buffer
  buffer = (struct procinfo *)kalloc();
  // verifica se o buffer foi alocado corretamente
  if (!buffer)
    return -1;

  // chamada de sistema, que retorna a quantidade de processos no vetor de processos do sistema
  int nprocs = getprocs(buffer, max);

  // myproc() retorna um ponteiro para o processo atual, que será utilizado para a transferência de dados
  struct proc *proc = myproc();
  // copyout copia os dados do buffer da camada de kernel para o buffer de usuário, utilizando a tabela de páginas do processo
  // caso ocorra algum erro no processo, o buffer é liberado e a função retorna -1
  if (copyout(proc->pagetable, proc->sz, addr, (char *)buffer,
              nprocs * sizeof(*buffer)) < 0) {
    kfree(buffer);
    return -1;
  }
  // ao final da execução da função, o buffer também deve ser liberado
  kfree(buffer);
  return nprocs;
}

uint64
sys_sysinfo(void)
{
  sysmem meminfo = {free_mem(), allocable_mem()};

  uint64 uaddr;
  //Coloca o primeiro argumento passado pelo usuário, no caso,
  //o endereço no qual o usuário espera receber o retorno, em uaddr.
  argaddr(0, &uaddr);

  if (copyout(myproc()->pagetable, myproc()->sz, uaddr, (char *)&meminfo,
              sizeof(meminfo)) < 0) {
    return -1;
  }
  return 0;
}
