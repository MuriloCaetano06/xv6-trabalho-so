## 1. Identificação

- **Disciplina / turma:** `IM868 - SISTEMAS OPERACIONAIS`
- **Integrantes (nome e matrícula):** `Murilo Caetano - 20250015850`, `Alexandre Gabriel - 20250006019`, `Samuel Silva - 20250016104`
- **Repositório / commit-base do xv6:** `fa2ddcb7ca87a77af579380a6eafd5aff163b44f`
- **Commit entregue:** `681d8c0859c87f1562fdfd8806082d4fca1f9022` *Detalhe: último commit antes do commit da documentação.*
- **Data da entrega:** `27/11/2026`
- **Declaração de uso de LLM:** ver `USO-LLM.md`

---

## 2. Visão geral das extensões

O trabalho adiciona ao xv6 quatro programas de usuário, cada um apoiado por uma chamada ao sistema.

- **`free`** — syscall `sysinfo` — responsável: `Murilo Caetano` — implementado e testado.
- **`uname`** — syscall `uname` — responsável: `Alexandre Gabriel` — implementado e testado.
- **`hostname`** — syscall `hostname` — responsável: `Alexandre Gabriel` — implementado e testado.
- **`ps`** — syscall `getprocs` — responsável: `Samuel Silva` — implementado e testado.

A numeração e o registro das syscalls (23 a 26) estão em `kernel/syscall.h` e `kernel/syscall.c`; as implementações ficam em `kernel/sysproc.c` (`sys_sysinfo`, `sys_uname`, `sys_getprocs`) e em `kernel/sysfile.c` (`sys_hostname`).

Programas de teste: `sysinfotest` (`sysinfo`), `unametest` (`uname`), `hostnametest` (`hostname`) e `getprocstest` (`getprocs`). O `cmdtest` (responsável: `Murilo Caetano`) testa os comandos `free`, `uname`, `hostname` e `ps` pela linha de comando, via `fork`/`exec` e `pipe` (seção 7.6). O teste geral / regressão é o `generaltest` (seção 7.7).

---

## 3. Arquivos modificados ou criados

### 3.1 Parte `sysinfo` / `free`

- `kernel/sysmem.h` — **novo.** Define `struct sysmem` / `typedef sysmem` (`freemem`, `allocmem`).
- `kernel/kalloc.c` — adiciona `free_mem()` e `allocable_mem()`.
- `kernel/defs.h` — protótipos de `free_mem()` e `allocable_mem()`.
- `kernel/sysproc.c` — implementa `sys_sysinfo()`.
- `user/free.c` — **novo.** Programa `free`.
- `user/sysinfotest.c` — **novo.** Bateria de testes de `sysinfo`.
- `kernel/syscall.h` — `#define SYS_sysinfo 26`.
- `kernel/syscall.c` — `extern uint64 sys_sysinfo(void);` e a entrada `[SYS_sysinfo] = sys_sysinfo` na tabela `syscalls[]`.
- `user/usys.pl` — `entry("sysinfo");`, que gera o stub de usuário em `usys.S`.
- `user/user.h` — declaração `int sysinfo(void *);`.
- `Makefile` — `$U/_free` e `$U/_sysinfotest` adicionados a `UPROGS`.

### 3.2 Parte `uname` / `sysdata`

- `kernel/sysdata.h` — **novo.** Define `struct sysdata`, compartilhada entre kernel e usuário, com os campos `sysname`, `sysversion` e `sysarq` (64 bytes cada). Também define `SYSNAME`, `SYSARCH` e macros para formar a arquitetura a partir de `__riscv_xlen`.
- `kernel/sysdata.c` — **novo.** Arquivo com comentários de apoio; não contém implementação executável nem é incluído nos objetos do kernel.
- `kernel/sysproc.c` — implementa `sys_uname()`: preenche a estrutura com o nome `xv6`, a versão `xv6-riscv (commit <hash>)` e a arquitetura, e copia os dados para o espaço de usuário.
- `kernel/syscall.h` — define `SYS_uname` como chamada 23.
- `kernel/syscall.c` — registra `sys_uname` na tabela de chamadas.
- `user/user.h` — inclui `kernel/sysdata.h` e declara `int uname(struct sysdata *info);`.
- `user/usys.pl` — gera o stub de usuário com `entry("uname")`.
- `user/uname.c` — **novo.** Programa de usuário com opções para exibir nome, versão, arquitetura ou todos os campos.
- `user/unametest.c` — **novo.** Bateria de testes da syscall `uname`.
- `Makefile` — define `XV6_COMMIT` com o hash curto do Git no build (`git rev-parse --short HEAD`; vale `unknown` se não houver repositório Git) e inclui `$U/_uname` e `$U/_unametest` em `UPROGS`.

### 3.3 Parte `hostname`

- `kernel/hostname.h` — **novo.** Define as operações `HOSTNAME_GET` (0) e `HOSTNAME_SET` (1), além do limite `HOSTNAME_MAX` (64 bytes).
- `kernel/sysfile.c` — implementa `sys_hostname()`. Para `SET`, copia a string do usuário com `copyinstr`; para `GET`, lê o nome armazenado e o copia ao usuário com `copyout`. O arquivo `/hostname_data` guarda o valor; o primeiro `GET` inicializa o valor padrão `xv6`.
- `kernel/syscall.h` — define `SYS_hostname` como chamada 24.
- `kernel/syscall.c` — registra `sys_hostname` na tabela de chamadas.
- `user/user.h` — declara `int hostname(char *name, int operation);`.
- `user/usys.pl` — gera o stub de usuário com `entry("hostname")`.
- `user/hostname.c` — **novo.** Programa de usuário para consultar (`hostname get`) ou alterar (`hostname set <name>`) o nome. Redefine localmente `HOSTNAME_GET`, `HOSTNAME_SET` e `HOSTNAME_MAX` em vez de incluir `kernel/hostname.h`; os valores precisam permanecer iguais aos do kernel.
- `user/hostnametest.c` — **novo.** Bateria de testes da syscall `hostname`, incluindo concorrência.
- `Makefile` — inclui `$U/_hostname` e `$U/_hostnametest` em `UPROGS`.

### 3.4 Parte `getprocs` / `ps`

- `kernel/procinfo.h` — **novo.** Define `struct procinfo`, que agrupa os dados exibidos pelo programa de usuário.
- `kernel/proc.c` — inclui `procinfo.h` e adiciona `getstatename()`, `getprocinfo()` e `getprocs()`.
- `kernel/defs.h` — declaração antecipada `struct procinfo;` e protótipo `int getprocs(struct procinfo *buffer, int max);`. `getprocinfo()` e `getstatename()` não têm protótipo em `defs.h`.
- `kernel/sysproc.c` — implementa `sys_getprocs()`.
- `user/ps.c` — **novo.** Programa `ps`.
- `user/getprocstest.c` — **novo.** Bateria de testes de `getprocs`.
- `kernel/syscall.h` — `#define SYS_getprocs 25`.
- `kernel/syscall.c` — `extern uint64 sys_getprocs(void);` e a entrada `[SYS_getprocs] = sys_getprocs` na tabela `syscalls[]`.
- `user/usys.pl` — `entry("getprocs");`, que gera o stub de usuário em `usys.S`.
- `user/user.h` — declara `int getprocs(void *, int);`.
- `Makefile` — inclui `$U/_ps` e `$U/_getprocstest` em `UPROGS`.

### 3.5 Integração (arquivos compartilhados e gerais)

- `Makefile` — além de `XV6_COMMIT` (3.2) e dos programas das seções 3.1 a 3.4, inclui `$U/_cmdtest` e `$U/_generaltest` em `UPROGS`. A linha `$K/virtio_disk.o` ganhou uma `\` ao final (inofensivo, porque a linha seguinte está vazia, mas não pertence a nenhuma extensão e pode ser revertido).
- `kernel/syscall.h` e `kernel/syscall.c` — numeração e registro das quatro syscalls: `SYS_uname` 23, `SYS_hostname` 24, `SYS_getprocs` 25 e `SYS_sysinfo` 26. As entradas antigas de `syscalls[]` foram realinhadas (mudança só de espaçamento).
- `user/user.h` — passou a incluir `kernel/types.h` e `kernel/sysdata.h` no início e declara `uname(struct sysdata *)`, `hostname(char *, int)`, `getprocs(void *, int)` e `sysinfo(void *)`.
- `user/usys.pl` — `entry("uname")`, `entry("hostname")`, `entry("getprocs")` e `entry("sysinfo")`.
- `user/cmdtest.c` — **novo.** Bateria de testes dos comandos `free`, `uname`, `hostname` e `ps`: executa cada programa com `fork`/`exec`, captura `stdout`/`stderr` por `pipe` e confere a saída e o código de saída (seção 7.6). Inclui `kernel/types.h`, `kernel/sysdata.h` (para `SYSARCH`) e `user/user.h`.
- `user/generaltest.c` — **novo.** Executa em sequência as quatro baterias de syscalls, o `cmdtest` e `usertests -q` (seção 7.7).
- `kernel/proc.h` — a única diferença é a remoção da quebra de linha final; sem efeito funcional.
---

## 4. Interfaces implementadas

### 4.1 `sysinfo`

**Declaração em espaço de usuário:**

```c
int sysinfo(void *info);   // como declarado em user/user.h; o argumento esperado é um `sysmem *`
```

**Estrutura (`kernel/sysmem.h`):**

```c
typedef struct sysmem {
    uint64 freemem;   // memória livre, em bytes
    uint64 allocmem;  // memória alocável, em bytes
} sysmem;
```

Por convenção do xv6, quem inclui `sysmem.h` deve antes incluir `types.h`.

**Contrato:**

- **Sucesso:** `info` aponta para um buffer de usuário válido e gravável. Retorna `0` e `*info` é preenchido.
- **Erro:** `info` inválido (nulo, fora do espaço do processo, região do kernel, trampoline/trapframe, página sem permissão de escrita, buffer que ultrapassa o fim da região mapeada). Retorna `-1` e o kernel não falha.

**Semântica dos campos:**

- `freemem`: número de páginas na `freelist` do `kalloc` × `PGSIZE`. Sempre múltiplo de 4096 e `<= allocmem`.
- `allocmem`: `PGROUNDDOWN(PHYSTOP) - PGROUNDUP(end)`, isto é, o tamanho total do pool gerenciado pelo `kalloc`. É constante durante a execução.

**Implementação:**

- `free_mem()` (`kernel/kalloc.c`): adquire `kmem.lock`, percorre a `freelist` contando páginas e libera o lock.
- `sys_sysinfo()` (`kernel/sysproc.c`): monta o `sysmem` no kernel, lê o endereço de destino com `argaddr(0, ...)` e copia para o usuário com `copyout(myproc()->pagetable, myproc()->sz, uaddr, ...)`. Se o `copyout` falhar, devolve `-1`.

**Decisões de projeto:**

- Contagem percorrendo a `freelist` sob lock: o valor é consistente e não altera o caminho de `kalloc`/`kfree`. Custo O(n) por chamada, com n ≈ 32 mil páginas em 128 MB, e o lock fica retido durante a contagem.
- Alternativa não adotada: contador mantido em `kalloc`/`kfree` (O(1), mas modifica as funções mais sensíveis do alocador).
- `allocmem` representa o pool total do `kalloc`, não "livre + usado por processos".
- A validação do ponteiro fica a cargo do `copyout`, sem verificação própria em `sys_sysinfo`.

### 4.2 `uname`

**Declaração em espaço de usuário:**

```c
int uname(struct sysdata *info);
```

**Estrutura (`kernel/sysdata.h`):**

```c
struct sysdata {
  char sysname[64];
  char sysversion[64];
  char sysarq[64];
};
```

**Contrato e implementação:**

- **Sucesso:** retorna `0` e copia a estrutura para o endereço de usuário recebido.
- **Erro:** se `copyout` não conseguir escrever a estrutura no endereço do processo, retorna `-1`.
- `sysname` recebe `xv6`; `sysversion` recebe `xv6-riscv (commit <hash>)`, em que `<hash>` é fornecido pela macro `XV6_COMMIT` definida no `Makefile`; `sysarq` é derivado das macros de compilação RISC-V (`riscv64`, `riscv32` ou `unknown`).
- O comando `uname` exibe `sysname` sem opção; `-s`, `-v` e `-m` exibem campos individuais, e `-a` exibe os três.
- A implementação usa os cinco argumentos de `copyout` desta versão do xv6, incluindo o tamanho do espaço de usuário (`myproc()->sz`).

### 4.3 `hostname`

**Declaração em espaço de usuário:**

```c
int hostname(char *name, int operation);
```

**Operações e limites (`kernel/hostname.h`):**

- `HOSTNAME_GET` (`0`): lê o nome atual e escreve a string terminada em NUL em `name`.
- `HOSTNAME_SET` (`1`): define o nome a partir da string terminada em NUL em `name`.
- `HOSTNAME_MAX` é 64 bytes; portanto, o nome pode ter no máximo 63 caracteres mais o terminador NUL. Nomes vazios não são aceitos.

**Contrato e implementação:**

- **Sucesso:** retorna `0`; **erro:** operação inválida, string inacessível/malformada, nome vazio ou falha ao acessar o arquivo/copyin/copyout retorna `-1`.
- O nome é guardado no arquivo `/hostname_data`. Se ainda não houver valor armazenado, o primeiro `GET` inicializa o arquivo com `xv6`.
- `SET` usa `copyinstr` para copiar até `HOSTNAME_MAX` bytes do usuário; `GET` usa `copyout` para copiar o nome e o NUL final. O buffer passado em `GET` precisa comportar a string resultante.
- A ferramenta `hostname` aceita `hostname get` e `hostname set <name>`; argumentos inválidos ou falha da syscall resultam em código de saída `1`.

### 4.4 `getprocs`

**Declaração em espaço de usuário:**

```c
int getprocs(void *, int);   // como declarado em user/user.h; o 1º argumento é um vetor de `struct procinfo`
```

No kernel, o protótipo é `int getprocs(struct procinfo *buffer, int max);` (`kernel/defs.h`) e a syscall é `sys_getprocs()` (`kernel/sysproc.c`). `buffer` é o vetor de destino e `max` é o número máximo de registros pedidos.

**Estrutura (`kernel/procinfo.h`):**

```c
struct procinfo {
  char name[16];          // nome do processo
  int pid;                // PID do processo  
  int ppid;               // PID do processo pai
  char state[16];         // estado do processo  
  uint64 memsz;           // memória utilizada pelo processo
};
```

**Contrato:**

- **Sucesso:** retorna a quantidade de registros copiados (`>= 0`). `buffer[0..n-1]` recebe um `struct procinfo` por processo cujo estado não é `UNUSED`, na ordem de `proc[]`. Com `max == 0` retorna `0` sem validar nem escrever no buffer.
- **Erro:** retorna `-1` se `max < 0`, se `max > NPROC`, se `kalloc()` falhar ou se o `copyout` falhar (buffer nulo, fora do espaço do processo, região do kernel, trampoline/trapframe, página sem permissão de escrita, buffer que ultrapassa o fim da região mapeada). O kernel não falha.
- O buffer do usuário precisa comportar `max` registros (`max * sizeof(struct procinfo)`; 48 bytes cada com o alinhamento do RISC-V de 64 bits).

**Semântica dos campos:**

- `name`: `proc->name` (até 16 bytes).
- `pid`: `proc->pid`.
- `ppid`: `pid` do pai, ou `0` se o processo não tem pai (`init`).
- `state`: nome do estado preenchido com espaços até 8 caracteres (`USED    `, `SLEEPING`, `RUNNABLE`, `RUNNING `, `ZOMBIE  ` ou `UNKNOWN `).
- `memsz`: `proc->sz`, tamanho em bytes da memória de usuário do processo.

**Implementação:**

- `getprocs()` (`kernel/proc.c`): percorre `proc[NPROC]` e para assim que `max` registros foram copiados. Em cada posição adquire `wait_lock` (que protege o campo `parent`) e depois `proc[i].lock`; se o estado não for `UNUSED`, chama `getprocinfo()` (que usa `getstatename()` para converter o estado) e incrementa o contador; em seguida libera os dois locks. Retorna o contador.
- `sys_getprocs()` (`kernel/sysproc.c`): lê o endereço do buffer com `argaddr(0, ...)` e `max` com `argint(1, ...)`; devolve `-1` se `max < 0` ou `max > NPROC` e `0` se `max == 0`. Aloca uma página do kernel com `kalloc()`, chama `getprocs()`, copia `nprocs * sizeof(*buffer)` bytes com `copyout(proc->pagetable, proc->sz, addr, ...)`, libera a página com `kfree()` e devolve `nprocs`. Se o `copyout` falhar, libera a página e devolve `-1`.

**Decisões de projeto:**

- Retornar a quantidade de processos copiados (em vez de só `0`/`-1`) permite que `ps` saiba quantos registros imprimir.
- `max` é limitado a `NPROC`: com 48 bytes por registro, o vetor completo ocupa 3072 bytes e cabe em uma única página alocada com `kalloc()`.
- Os locks são tomados processo a processo, não para a tabela inteira; o resultado, portanto, não é um retrato atômico (seção 8.3). `wait_lock` é adquirido antes de `proc[i].lock`, a ordem usada em `proc.c`.
- A validação do ponteiro de destino fica a cargo do `copyout`, sem verificação própria em `sys_getprocs`.

---

## 5. Programas de usuário

### 5.1 `free`

Imprime a memória alocável e a memória livre do sistema, em bytes.

```
$ free
Allocable memory: 134070272 bytes
Free memory: 133251072 bytes
```

- Código de saída `0` em sucesso; `1` com a mensagem `free: falha ao buscar sysinfo` se a syscall falhar.
- Não recebe argumentos (argumentos extras são ignorados).

### 5.2 `uname`

Exibe informações do sistema:

```
$ uname
xv6
$ uname -a
xv6 xv6-riscv (commit <hash>) riscv64
```

As opções disponíveis são `-s` (nome), `-v` (versão), `-m` (arquitetura) e `-a` (todos os campos). Sem opção, imprime o mesmo que `-s`. Retorna código `0` em sucesso; argumentos inválidos ou falha da syscall retornam `1`. Com mais de um argumento imprime `Uso: uname [-s|-v|-m|-a]`; com opção desconhecida imprime `Usage: uname [-s|-v|-m|-a]` (as duas mensagens diferem no idioma, no código).

### 5.3 `hostname`

Consulta ou altera o nome do sistema:

```
$ hostname get
xv6
$ hostname set lab-xv6
$ hostname get
lab-xv6
```

O comando `set` aceita nomes não vazios com até 63 caracteres. Retorna código `0` em sucesso e `1` para uso inválido ou falha da syscall.

### 5.4 `ps`

Imprime uma linha por processo existente (estado diferente de `UNUSED`), segundo a interface definida em `struct procinfo`. As colunas são separadas por tabulações:

```
$ ps
PID     PPID    STATE       MEM       NAME
1       0       SLEEPING    16384     init
2       1       SLEEPING    20480     sh
3       2       RUNNING     16384     ps
```

Os valores do exemplo são ilustrativos: PIDs, estados e `MEM` (bytes, vindo de `memsz`) variam a cada execução.

- `ps` chama `getprocs(buffer, NPROC)`. Se o retorno for negativo, imprime `ps: error to get process information` em `stderr` e sai com código `1`. Se o retorno for maior que `NPROC`, imprime `ps: invalid response`, também em `stderr`, e sai com `1`. Como o próprio `ps` é um processo, a lista nunca fica vazia em uso normal.
- Retorna `0` em sucesso.
- Não recebe argumentos (argumentos extras são ignorados).

---

## 6. Compilação e execução

### 6.1 Ferramentas

- **Sistema da VM (distro):** `Ubuntu 26.04.1 LTS` (lsb_release -a)
- **Kernel:** `Linux 7.0.0-44-generic x86_64`
- **`riscv64-linux-gnu-gcc`:** `riscv64-linux-gnu-gcc (Ubuntu 15.2.0-16ubuntu1) 15.2.0` (riscv64-linux-gnu-gcc --version)
- **`riscv64-linux-gnu-ld` (binutils):** `GNU ld (GNU Binutils for Ubuntu) 2.46` (riscv64-linux-gnu-ld --version)
- **`qemu-system-riscv64`:** `QEMU emulator version 10.2.1 (Debian 1:10.2.1+ds-1ubuntu3.3)` (qemu-system-riscv64 --version)
- **`make`:** `GNU Make 4.4.1` (make --version)
- **`perl`** (usado por `user/usys.pl`): `v5.40.1` (perl --version)

### 6.2 Comandos

```
make clean
make qemu
```

`make qemu` compila o kernel e os programas, monta `fs.img` e inicia o QEMU (128 MB, 3 CPUs). Para sair do QEMU: `Ctrl-A` e depois `X`.

### 6.3 Resultado esperado do build

- Compilação sem erros. O build usa `-Wall -Werror`, portanto não há warnings de compilador.
- Dois avisos do linker, herdados do xv6 base e dependentes da versão do binutils, sem relação com as extensões:
  - `warning: kernel/kernel has a LOAD segment with RWX permissions`
  - `warning: user/_forktest has a LOAD segment with RWX permissions`
- Os programas `user/_free`, `user/_sysinfotest`, `user/_uname`, `user/_unametest`, `user/_hostname`, `user/_hostnametest`, `user/_ps`, `user/_getprocstest`, `user/_generaltest` e `user/_cmdtest` aparecem na linha do `mkfs`, na ordem de `UPROGS` (`_ps`, `_getprocstest`, `_free`, `_sysinfotest`, `_uname`, `_unametest`, `_hostname`, `_hostnametest`, `_generaltest`, `_cmdtest`).
- Boot esperado: `xv6 kernel is booting`, `hart 2 starting`, `hart 1 starting`, `init: starting sh` e o prompt `$`.

### 6.4 Verificação de recompilação limpa

- Log capturado (`build.log`) com `make clean` seguido de `make qemu`: compilou do zero, sem erros, boot até o prompt. Realizado no Ubuntu rodando no VirtualBox.

---

## 7. Testes

### 7.1 Como executar

```
$ make qemu
```

No prompt do xv6:

```
$ sysinfotest
$ unametest
$ hostnametest
$ getprocstest
$ cmdtest
```

Cada programa imprime os resultados dos casos e termina com
`RESULTADO OK: 0 falha(s)` quando todos passam; em caso de falha imprime
`RESULTADO FAIL: N falha(s)` (`sysinfotest`, `getprocstest`) ou
`RESULTADO FALHOU: N falha(s)` (`unametest`, `hostnametest`, `cmdtest`). O código de saída
é `0` em sucesso e `1` se houver falhas. `sysinfotest` e `getprocstest` imprimem
`PASS: <descrição>` / `FAIL: <descrição>` sob o título de cada teste; `unametest`,
`hostnametest` e `cmdtest` imprimem `Teste N: PASS - <descrição>` / `Teste N: FAIL - <descrição>`.
O Teste 5 de `sysinfotest` pode demorar alguns segundos.

### 7.2 `sysinfotest` — testes

#### Teste 1 — Sucesso e consistência

- **Esperado:** duas chamadas seguidas retornam valores iguais; `freemem` múltiplo de 4096 e `<= allocmem`.
- **Obtido:** 3 PASS (`allocmem` = 134070272, `freemem` = 133246976).
- **Interpretação:** sem atividade entre as chamadas, os valores são estáveis e os invariantes valem.

#### Teste 2 — Ponteiros inválidos

- **Esperado:** `-1` em todos, sem derrubar o kernel.
- **Obtido:** 11 PASS.
- **Casos cobertos:** ponteiro nulo, `0x80000000`, `MAXVA`, `~0`, trampoline, trapframe, texto do programa (sem escrita), buffer cruzando o fim do heap, endereço logo acima de `sz` e bem acima de `sz`.
- **Interpretação:** o último caso é uma chamada válida feita depois das inválidas, e confirma que o kernel continua funcionando.

#### Teste 3 — Efeito de alocação e liberação

- **Esperado:** queda de pelo menos 10 páginas após alocar; restauração após liberar.
- **Obtido:** 7 PASS; queda de 40960 bytes (10 páginas) tanto no `sbrk` eager quanto no `sbrklazy` após tocar as páginas; `freemem` restaurado nos dois casos.
- **Interpretação:** o `sbrk` eager consome as páginas na hora; o `sbrklazy` não altera `freemem` até as páginas serem tocadas (falha tratada por `vmfault`). A queda exata de 10 páginas indica que nenhuma página extra de tabela foi necessária.

#### Teste 4 — `fork`/`exit` sem vazamento

- **Esperado:** `freemem` igual ao inicial depois de todos os `wait`.
- **Obtido:** 2 PASS; 133246976 → 133246976.
- **Interpretação:** 20 filhos que alocam 50 páginas cada e terminam não deixam vazamento.

#### Teste 5 — Concorrência (8 filhos × 200 ciclos de `sbrk` / `sysinfo` / `sbrk` negativo)

- **Esperado:** nenhum filho vê leitura inconsistente; `freemem` volta ao inicial.
- **Obtido:** 3 PASS; 0 filhos com falha; 133246976 → 133246976.
- **Interpretação:** o lock protege a leitura da `freelist`; as leituras concorrentes respeitam os invariantes.
- **Códigos de saída dos filhos:** 2 (`sbrk` falhou), 3 (`sysinfo` falhou), 4 (invariante violado), 5 (`sbrk` negativo falhou).

#### Resultado global

`RESULTADO OK: 0 falha(s)` (o código tem 26 verificações: 3 + 11 + 7 + 2 + 3).

**Observação:** `free` mostrou `freemem` = 133251072 e `sysinfotest` mostrou 133246976, uma diferença de uma página (4096 bytes). A diferença vem do tamanho dos binários: medindo os segmentos `LOAD` de cada ELF com `riscv64-linux-gnu-readelf -lW`, `user/_free` ocupa 2 páginas e `user/_sysinfotest` ocupa 3. A página a mais do `sysinfotest`, alocada pelo `exec`, reduz `freemem` em exatamente 4096 bytes, o que é o comportamento esperado.

### 7.3 Testes de `uname` (`unametest`)

`unametest` imprime, para cada caso, `Teste N: PASS - <descrição>` ou
`Teste N: FAIL - <descrição>`, seguido do resultado global (formato diferente do `sysinfotest`, que imprime `PASS: <descrição>`).

#### Teste 1 — Retorno e campos do sistema

- **Esperado:** retorno `0`; `sysname` igual a `SYSNAME`, `sysarq` igual a `SYSARCH` e `sysversion` com o prefixo `xv6-riscv (commit `, terminador NUL dentro do campo e fechamento `)`.
- **Obtido:** PASS.
- **Interpretação:** confirma que a syscall copia os três campos esperados para o usuário.

#### Teste 2 — Ponteiro nulo

- **Esperado:** `uname(0)` retorna `-1`, sem derrubar o kernel.
- **Obtido:** PASS.
- **Interpretação:** o endereço nulo é rejeitado pela cópia da estrutura para o usuário.

#### Teste 3 — Endereço no fim da memória do usuário

- **Esperado:** usar o endereço retornado por `sbrk(0)` como destino retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** o teste cobre um destino que começa exatamente depois da memória alocada pelo processo.

#### Teste 4 — Endereço fora da memória do processo

- **Esperado:** usar `0x80000000` como destino retorna `-1`, sem derrubar o kernel.
- **Obtido:** PASS.
- **Interpretação:** confirma a rejeição de um endereço inválido para o espaço de usuário.

#### Teste 5 — Chamada válida após erros

- **Esperado:** uma nova chamada com estrutura válida retorna `0` e preserva o nome do sistema correto.
- **Obtido:** PASS.
- **Interpretação:** confirma que as chamadas inválidas anteriores não impediram uma chamada válida subsequente.

**Concorrência:** não há caso concorrente dedicado; `uname` apenas consulta e copia dados constantes do sistema, sem alterar estado compartilhado.

**Resultado da bateria:** 5 PASS; `RESULTADO OK: 0 falha(s)`.

### 7.4 Testes de `hostname` (`hostnametest`)

`hostnametest` usa o mesmo formato do `unametest`: cada caso
imprime `Teste N: PASS - <descrição>` ou `Teste N: FAIL - <descrição>`, seguido do resultado global.

#### Teste 1 — Consulta do hostname atual

- **Esperado:** `GET` retorna `0` e produz um hostname não vazio terminado em NUL.
- **Obtido:** PASS.
- **Interpretação:** verifica a consulta inicial e guarda o valor para restaurá-lo ao final.

#### Teste 2 — Inicialização do valor padrão

- **Esperado:** após remover `/hostname_data`, `GET` retorna `0` e o valor `xv6`.
- **Obtido:** PASS.
- **Interpretação:** verifica a inicialização do hostname padrão quando o arquivo ainda não contém valor.

#### Teste 3 — Definir e consultar

- **Esperado:** definir `hostname-test` retorna `0`; a consulta seguinte retorna o mesmo valor.
- **Obtido:** PASS.
- **Interpretação:** cobre o caminho normal de `SET` seguido de `GET`.

#### Teste 4 — Limite permitido

- **Esperado:** aceitar e recuperar um nome com exatamente 63 caracteres.
- **Obtido:** PASS.
- **Interpretação:** valida o limite de `HOSTNAME_MAX - 1`, reservando um byte para o NUL.

#### Teste 5 — Nome vazio

- **Esperado:** `SET` com string vazia retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** confirma a rejeição de hostnames vazios.

#### Teste 6 — Nome acima do limite

- **Esperado:** `SET` com 64 caracteres não terminados em NUL dentro do limite da syscall retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** cobre entrada sem terminador NUL entre os primeiros `HOSTNAME_MAX` bytes.

#### Teste 7 — Operação negativa

- **Esperado:** operação `-1` retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** confirma a rejeição de um código de operação negativo.

#### Teste 8 — Operação desconhecida

- **Esperado:** operação diferente de `HOSTNAME_GET` e `HOSTNAME_SET` retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** confirma a validação do argumento de operação.

#### Teste 9 — Ponteiro de entrada inválido

- **Esperado:** `SET` com endereço igual ao fim da memória do usuário retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica a falha ao copiar a string de entrada do usuário.

#### Teste 10 — Ponteiro de saída nulo

- **Esperado:** `GET` com destino nulo retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica a rejeição de destino nulo.

#### Teste 11 — Ponteiro de saída no fim da memória do usuário

- **Esperado:** `GET` com destino igual ao fim da memória do usuário retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica falha de cópia para um endereço fora da região alocada.

#### Teste 12 — Ponteiro de saída fora do processo

- **Esperado:** `GET` com destino `0x80000000` retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica a rejeição de endereço inválido para o espaço de usuário.

#### Teste 13 — Concorrência com valores diferentes

- **Esperado:** três processos filhos definem hostnames diferentes e, após cada gravação, leem um valor pertencente ao conjunto válido; ao final, `GET` retorna um desses valores.
- **Obtido:** PASS.
- **Interpretação:** exercita gravações e consultas concorrentes e verifica que o valor observado permanece válido.

#### Teste 14 — Concorrência gravando o mesmo hostname

- **Esperado:** quatro processos filhos fazem oito gravações cada de `shared-hostname`; todos terminam com sucesso e o valor final consultado é `shared-hostname`.
- **Obtido:** PASS.
- **Interpretação:** verifica múltiplos escritores concorrentes tentando definir o mesmo hostname. O xv6 deste projeto não possui threads de usuário; o caso usa processos criados com `fork`.

#### Teste 15 — Restauração do hostname anterior

- **Esperado:** restaurar o valor salvo no Teste 1 e confirmar que `GET` retorna esse mesmo valor.
- **Obtido:** PASS.
- **Interpretação:** evita deixar o hostname alterado após a execução da bateria.

**Resultado da bateria:** 15 PASS; `RESULTADO OK: 0 falha(s)`.

### 7.5 Testes de `getprocs` (`getprocstest`)

#### Teste 1 — limite igual a zero

- **Esperado:** com `max` igual a zero, `getprocs` retorna zero registros sem preencher o buffer.
- **Obtido:** PASS.
- **Interpretação:** verifica o limite solicitado pelo usuário, não a ausência de processos em execução.
- **Código em saída:** `PASS: getprocs retorna zero registros`

#### Teste 2 — ponteiros inválidos

- **Esperado:** `getprocs` retorna `-1` para ponteiro nulo, endereço da região do kernel, endereço do trampoline, endereço da região do trapframe, página sem permissão de escrita, endereço fora da região mapeada e buffer que começa dentro da região mapeada mas ultrapassa o seu fim, sempre com `max = 1`.
- **Obtido:** PASS nos sete casos de endereço inválido implementados no teste.
- **Interpretação:** a chamada rejeita destinos que não podem receber corretamente os dados em modo usuário.
- **Códigos em saída:** `PASS: getprocs rejeita ponteiro nulo`; `PASS: getprocs rejeita endereço da região do kernel`; `PASS: getprocs rejeita endereço do trampoline`; `PASS: getprocs rejeita endereço do trapframe`; `PASS: getprocs rejeita página sem permissão de escrita`; `PASS: getprocs rejeita endereço fora da região mapeada`; `PASS: getprocs rejeita buffer que ultrapassa o fim da região mapeada`

#### Teste 3 — ponteiro válido

- **Esperado:** `getprocs(&buffer, 1)`, com um ponteiro válido, retorna `1` e o registro é preenchido com `pid` maior que zero, nome não vazio e estado não vazio.
- **Obtido:** PASS.
- **Interpretação:** cobre o caminho de sucesso da cópia de um único `procinfo` para o buffer do processo usuário.
- **Código em saída:** `PASS: getprocs preenche o buffer válido`

#### Teste 4 — limite acima de `NPROC` e capacidade com `proc[NPROC]` cheio

- **Esperado:** `getprocs(buffer, NPROC + 1)` retorna `-1`; ao criar processos filhos até atingir a capacidade, `fork` passa a impedir a criação de novos processos e `getprocs(buffer, NPROC)` retorna `NPROC` registros.
- **Obtido:** PASS em todas as verificações da capacidade implementadas no teste.
- **Interpretação:** confirma o limite máximo do argumento, a criação dos processos filhos até `NPROC`, a interrupção da capacidade por `fork`, a listagem completa e a liberação dos processos criados.
- **Códigos em saída:** `PASS: getprocs rejeita um limite maior que NPROC`; `PASS: fork impede ultrapassar a capacidade de processos`; `PASS: getprocs retorna NPROC registros com proc[NPROC] cheio`; `PASS: todos os filhos receberam liberação`; `PASS: todos os filhos terminaram e foram recolhidos`

**Resultado da bateria:** 14 PASS; `RESULTADO OK: 0 falha(s)`.

### 7.6 Testes dos comandos (`cmdtest`)

Enquanto `sysinfotest`, `unametest`, `hostnametest` e `getprocstest` chamam as syscalls diretamente, o `cmdtest` (`user/cmdtest.c`) testa os **programas de usuário** `free`, `uname`, `hostname` e `ps` como um usuário os executaria no shell. Para cada caso, a função `run()` cria um `pipe`, faz `fork`, redireciona `stdout` e `stderr` do filho para o `pipe`, executa o programa com `exec` e devolve o código de saída lido por `wait`. A saída capturada (até 2047 bytes) fica no vetor global `out` e é conferida com funções próprias de comparação (`starts`, `contains` e `line_is`, esta última exige que a primeira linha seja exatamente o texto esperado).

O formato de saída é o mesmo de `unametest` e `hostnametest`: `Teste N: PASS - <descrição>` ou `Teste N: FAIL - <descrição>`, seguido de `RESULTADO OK: 0 falha(s)` ou `RESULTADO FALHOU: N falha(s)`. O código de saída é `0` em sucesso e `1` se houver falhas. São 19 verificações.

#### Testes 1 a 7 — `uname`

- **Esperado:**
  - sem opção e com `-s`: código `0` e primeira linha `xv6`;
  - `-m`: código `0` e primeira linha igual a `SYSARCH`;
  - `-v`: código `0` e saída começando com `xv6-riscv (commit `;
  - `-a`: código `0`, saída começando com `xv6 xv6-riscv (commit ` e contendo `SYSARCH`;
  - `-x` (opção inválida): código `1`;
  - `-a -s` (argumentos demais): código `1`.
- **Obtido:** PASS nos sete casos.
- **Interpretação:** confere as quatro opções do comando e os dois caminhos de erro descritos na seção 5.2. O teste não confere o hash do commit, só o prefixo da versão, o que também vale para `uname -v` fora de um repositório Git (`commit unknown`).

#### Testes 8 a 15 — `hostname`

- **Esperado:**
  - `hostname get` devolve um nome não vazio, que é guardado para restauração posterior;
  - `hostname set cmdtest-host` sai com `0` e um novo `hostname get` devolve exatamente `cmdtest-host`;
  - `hostname` sem argumentos, `hostname set` sem nome e `hostname foo` (operação inválida) saem com `1`;
  - `hostname set` com 64 caracteres sai com `1`, e o nome continua `cmdtest-host` depois de todas as falhas.
- **Obtido:** PASS nos oito casos.
- **Interpretação:** cobre o uso válido e o inválido do comando e confirma que as falhas não alteram o nome armazenado. Ao final, o teste restaura o nome original com `hostname set`; essa restauração não é uma verificação e o seu resultado não é conferido.

#### Testes 16 e 17 — `free`

- **Esperado:** `free` sai com `0`, imprime `Allocable memory: ` no início da saída e uma linha `Free memory: ` com valor maior que zero e menor ou igual ao da memória alocável; `free extra` (argumento extra) também sai com `0` e imprime o mesmo formato.
- **Obtido:** PASS nos dois casos.
- **Interpretação:** confere o formato descrito na seção 5.1 e o invariante `freemem <= allocmem` pela saída do comando, e não pela syscall.

#### Testes 18 e 19 — `ps`

- **Esperado:** `ps` sai com `0`, a saída começa com `PID` e contém `init` e `RUNNING` (o próprio `ps`); `ps extra` também sai com `0` e começa com `PID`.
- **Obtido:** PASS nos dois casos.
- **Interpretação:** confere o cabeçalho e a presença de processos conhecidos, sem depender de PIDs ou de valores de memória, que mudam a cada execução.

**Resultado da bateria:** 19 PASS; `RESULTADO OK: 0 falha(s)`.

**Observações:**

- O `cmdtest` altera o hostname durante a execução e o restaura ao final; se for interrompido no meio, o nome fica `cmdtest-host`.
- A captura usa um vetor de 2048 bytes; a saída de `ps` com muitos processos seria truncada, o que não afeta os testes porque o cabeçalho, `init` e o `ps` em execução aparecem entre as primeiras linhas.
- Para o `free`, o teste assume o prefixo fixo `Allocable memory: ` (18 caracteres) para localizar o primeiro número.

---

### 7.7 Teste de regressão geral

O programa `generaltest` (`user/generaltest.c`) executa, em sequência, via
`fork`/`exec`/`wait`: `sysinfotest`, `unametest`, `hostnametest`,
`getprocstest`, `cmdtest` e `usertests -q`. Para reproduzir: `make clean && make qemu`
e, no prompt do xv6, `$ generaltest`. O `usertests` completo foi executado
à parte, com `$ usertests`.
**Observação:** o `generaltest` não verifica o código de saída de cada programa (ignora o valor devolvido por `wait`) e sempre termina com `exit(0)`; a aprovação deve ser conferida lendo a saída de cada bateria (`RESULTADO OK`) e o `ALL TESTS PASSED` do `usertests`.

Resultados do `usertests` (nenhuma regressão encontrada):

- xv6 original (commit-base), `usertests -q`: `ALL TESTS PASSED`, 69 testes.
- xv6 modificado, `usertests -q`: `ALL TESTS PASSED`, 69 testes.
- xv6 modificado, `usertests` completo: `ALL TESTS PASSED`, 75 testes (os 69
  mais 6 testes lentos: `bigdir`, `manywrites`, `badwrite`, `execout`,
  `diskfull` e `outofinodes`).

Mensagens como `usertrap(): unexpected scause ...`, `balloc: out of blocks`
e `ialloc: no inodes` são esperadas: os testes provocam acessos inválidos e
esgotam disco e inodes de propósito.

Regressões encontradas: nenhuma.

---

## 8. Limitações conhecidas

### 8.1 `sysinfo` / `free`

1. **Valor instantâneo.** `freemem` pode mudar logo depois do retorno, porque outros processos alocam e liberam memória. O valor é um retrato do momento da contagem.
2. **Custo O(n)** da contagem, com o `kmem.lock` retido durante ela.
3. **Escrita parcial em erro.** O `copyout` (`kernel/vm.c`) copia página a página e não valida o intervalo inteiro antes de começar. Se uma página do buffer for inválida (fora de `psz`, página de guarda, somente leitura ou acima de `MAXVA`), a chamada retorna `-1`, mas as páginas anteriores do buffer já foram gravadas; a página que falhou não recebe nenhum byte. Páginas alocadas sob demanda pelo `vmfault` durante a cópia continuam alocadas. Os testes verificam apenas o valor de retorno (`-1`), não que o buffer permaneceu intacto.
4. **Os testes assumem `sizeof(sysmem) == 16`.** O teste de fronteira usa `top - 8`; se a estrutura mudar, ele deixa de cobrir a fronteira como pretendido.
5. **Teste 3** usa `>=` em vez de `==` para a queda de memória. Isso tolera páginas de tabela extras, mas deixa o teste mais permissivo.
6. **Teste 5:** a condição `freemem > mem0` na prática nunca falha (os `fork` já consomem memória antes das leituras). O teste verifica principalmente `% PGSIZE` e `<= allocmem`.
7. **`allocmem` é constante** e não reflete a memória usada por processos.

### 8.2 `uname` e `hostname`

- `uname` reporta a arquitetura e o hash de commit usados na compilação; não detecta dinamicamente mudanças de arquitetura ou revisão após o build.
- O buffer de `GET` de `hostname` não recebe seu tamanho como argumento da syscall; o chamador deve fornecer espaço suficiente para o nome e o terminador NUL.
- `hostname` limita o armazenamento a 63 caracteres, reservando um byte para o NUL em `copyinstr`.
- Se o projeto for compilado fora de um repositório Git (por exemplo, a partir de um zip), `git rev-parse` falha e `uname -v` mostra `xv6-riscv (commit unknown)`. O `unametest` continua passando, porque só exige o prefixo e o `)` final.
- `hostname` guarda o valor em `/hostname_data`, um arquivo regular dentro do `fs.img`: ele persiste entre execuções do QEMU até o `fs.img` ser refeito (`make clean`).
- `user/hostname.c` repete as constantes de `kernel/hostname.h`; se o limite mudar no kernel, o programa de usuário precisa ser atualizado junto.

### 8.3 `getprocs` / `ps`

1. **Valor instantâneo, sem retrato atômico.** Os locks são tomados processo a processo e os processos continuam executando durante a leitura; os dados podem mudar logo depois do retorno ou entre uma posição e outra de `proc[]`. A saída do `ps` nem sempre representa o estado exato do sistema.
2. **Memória temporária.** `sys_getprocs()` aloca uma página inteira (4096 bytes) com `kalloc()` para o buffer, embora o vetor completo (`NPROC` × 48 bytes = 3072 bytes) use menos que isso. A página é liberada ao final da chamada, mas a syscall devolve `-1` se não houver memória livre.
3. **Limite `NPROC`.** `max > NPROC` é rejeitado com `-1`. Se `max` for menor que o número de processos, só os primeiros `max` (na ordem de `proc[]`) são retornados.
4. **Pilha de usuário.** `ps` e `getprocstest` declaram `struct procinfo buffer[NPROC]` (3072 bytes) na pilha; no xv6 padrão a pilha de usuário tem uma página (4096 bytes), então a margem é pequena.
5. **Escrita parcial em erro.** Mesma dúvida do item 3 da seção 8.1 (depende do `copyout`).
6. **`state` com espaços à direita.** Os nomes dos estados são preenchidos até 8 caracteres para alinhar as colunas do `ps`; comparações com `procinfo.state` precisam considerar o preenchimento.

### 8.4 Gerais

- Warnings do linker (seção 6.3).
- O `generaltest` não propaga falhas: ignora o código de saída de cada programa e sempre termina com `exit(0)` (seção 7.7).
- Os testes imprimem `RESULTADO FAIL` (`sysinfotest`, `getprocstest`) ou `RESULTADO FALHOU` (`unametest`, `hostnametest`) em caso de falha; para automatizar a verificação, use o código de saída.
- As mensagens dos programas misturam português e inglês (por exemplo `Uso:`/`Usage:` em `uname`, `falha ao buscar sysinfo` em `free`, `error to get process information` em `ps`).
- `kernel/sysdata.c` contém só comentários e não faz parte de `OBJS`.
- O `cmdtest` depende do formato exato de saída dos comandos (por exemplo, os prefixos `Allocable memory: ` e `xv6-riscv (commit `); mudar as mensagens dos programas exige atualizar o teste. A restauração do hostname original só cobre nomes de até 127 caracteres, o que é suficiente porque o limite do sistema é 63.

