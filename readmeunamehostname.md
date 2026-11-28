# README-TRABALHO — xv6 estendido

> **Convenção deste documento:** tudo marcado com **`[PENDENTE]`** ainda precisa ser
> preenchido ou confirmado. Procure por `PENDENTE` antes de entregar.
> A seção de `sysinfo` / `free` já está preenchida com base nos fontes e nos logs
> de execução; os testes de `uname` e `hostname` também estão registrados nas
> seções 7.3 e 7.4. As seções ainda marcadas como **[PENDENTE]** precisam ser
> preenchidas ou confirmadas.

---

## 1. Identificação

- **Disciplina / turma:** `IM868 - SISTEMAS OPERACIONAIS`
- **Integrantes (nome e matrícula):** `Murilo Caetano - 20250015850`, **[PENDENTE]**
- **Repositório / commit-base do xv6:** `fa2ddcb7ca87a77af579380a6eafd5aff163b44f`
- **Commit entregue:** **[PENDENTE]**
- **Data da entrega:** `27/11/2026`
- **Declaração de uso de LLM:** ver `USO-LLM.md` (**[PENDENTE]**: arquivo ainda não escrito; é obrigatório mesmo se o grupo não tiver usado essas ferramentas).

---

## 2. Visão geral das extensões

O trabalho estende o xv6 com programas de usuário e chamadas ao sistema. Nesta branch, `uname` e `hostname` estão implementados e integrados ao sistema de chamadas.

- **`free`** — syscall `sysinfo` — responsável: `Murilo Caetano` — implementado e testado.
- **`uname`** — syscall `uname` — responsável: **[PENDENTE]** — implementado.
- **`hostname`** — syscall `hostname` — responsável: **[PENDENTE]** — implementado.
- **Programa 4: [PENDENTE]** — syscall `getprocs` (stub atual em `sys_getprocs`) — responsável: **[PENDENTE]** — estado: **[PENDENTE]**.

Os nomes das syscalls foram tirados dos stubs em `kernel/sysproc.c`.

Programas de teste: `sysinfotest` (`sysinfo`), `unametest` (`uname`) e
`hostnametest` (`hostname`). O programa de testes geral / regressão continua
**[PENDENTE]**.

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

### 3.2 `sysdata` / `uname`

- `kernel/sysdata.h` — **novo.** Define `struct sysdata`, compartilhada entre kernel e usuário, com os campos `sysname`, `sysversion` e `sysarq` (64 bytes cada). Também define `SYSNAME`, `SYSARCH` e macros para formar a arquitetura a partir de `__riscv_xlen`.
- `kernel/sysdata.c` — **novo.** Arquivo com comentários de apoio; não contém implementação executável nem é incluído nos objetos do kernel.
- `kernel/sysproc.c` — implementa `sys_uname()`: preenche a estrutura com o nome `xv6`, a versão `xv6-riscv (commit <hash>)` e a arquitetura, e copia os dados para o espaço de usuário.
- `kernel/syscall.h` — define `SYS_uname` como chamada 23.
- `kernel/syscall.c` — registra `sys_uname` na tabela de chamadas.
- `user/user.h` — inclui `kernel/sysdata.h` e declara `int uname(struct sysdata *info);`.
- `user/usys.pl` — gera o stub de usuário com `entry("uname")`.
- `user/uname.c` — **novo.** Programa de usuário com opções para exibir nome, versão, arquitetura ou todos os campos.
- `user/unametest.c` — **novo.** Bateria de testes da syscall `uname`.
- `Makefile` — define `XV6_COMMIT` com o hash curto do Git no build e inclui `$U/_uname` e `$U/_unametest` em `UPROGS`.

### 3.3 `hostname`

- `kernel/hostname.h` — **novo.** Define as operações `HOSTNAME_GET` (0) e `HOSTNAME_SET` (1), além do limite `HOSTNAME_MAX` (64 bytes).
- `kernel/sysfile.c` — implementa `sys_hostname()`. Para `SET`, copia a string do usuário com `copyinstr`; para `GET`, lê o nome armazenado e o copia ao usuário com `copyout`. O arquivo `/hostname_data` guarda o valor; o primeiro `GET` inicializa o valor padrão `xv6`.
- `kernel/syscall.h` — define `SYS_hostname` como chamada 24.
- `kernel/syscall.c` — registra `sys_hostname` na tabela de chamadas.
- `user/user.h` — declara `int hostname(char *name, int operation);`.
- `user/usys.pl` — gera o stub de usuário com `entry("hostname")`.
- `user/hostname.c` — **novo.** Programa de usuário para consultar (`hostname get`) ou alterar (`hostname set <name>`) o nome.
- `user/hostnametest.c` — **novo.** Bateria de testes da syscall `hostname`, incluindo concorrência.
- `Makefile` — inclui `$U/_hostname` e `$U/_hostnametest` em `UPROGS`.

---

## 4. Interfaces implementadas

### 4.1 `sysinfo`

**Declaração em espaço de usuário:**

```c
int sysinfo(sysmem *info);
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

**[PENDENTE]** Declaração, estrutura, contrato, limites (tamanho do buffer, número máximo de processos), concorrência, implementação e decisões de projeto.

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

As opções disponíveis são `-s` (nome), `-v` (versão), `-m` (arquitetura) e `-a` (todos os campos). Sem opção, imprime o mesmo que `-s`. Retorna código `0` em sucesso; argumentos inválidos ou falha da syscall retornam `1`.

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

### 5.4 `getprocs` — **[PENDENTE]**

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
- `user/_free`, `user/_sysinfotest`, `user/_unametest` e `user/_hostnametest` aparecem na linha do `mkfs`.
- Boot esperado: `xv6 kernel is booting`, `hart 2 starting`, `hart 1 starting`, `init: starting sh` e o prompt `$`.

### 6.4 Verificação de recompilação limpa

- Log capturado (`build.log`) com `make clean` seguido de `make qemu`: compilou do zero, sem erros, boot até o prompt. Realizado em pasta compartilhada do VirtualBox.
- **[PENDENTE]** Repetir em cópia limpa (clone ou zip final) dentro do sistema de arquivos da VM e registrar a data: **[PENDENTE: data]**.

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
```

Cada programa imprime os resultados dos casos e termina com
`RESULTADO OK: 0 falha(s)` quando todos passam. O código de saída é `0` em
sucesso e `1` se houver falhas. O Teste 5 de `sysinfotest` pode demorar alguns
segundos.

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
- **Obtido:** queda de 40960 bytes (10 páginas) tanto no `sbrk` eager quanto no `sbrklazy` após tocar as páginas; `freemem` restaurado nos dois casos.
- **Interpretação:** o `sbrk` eager consome as páginas na hora; o `sbrklazy` não altera `freemem` até as páginas serem tocadas (falha tratada por `vmfault`). A queda exata de 10 páginas indica que nenhuma página extra de tabela foi necessária.

#### Teste 4 — `fork`/`exit` sem vazamento

- **Esperado:** `freemem` igual ao inicial depois de todos os `wait`.
- **Obtido:** 133246976 → 133246976.
- **Interpretação:** 20 filhos que alocam 50 páginas cada e terminam não deixam vazamento.

#### Teste 5 — Concorrência (8 filhos × 200 ciclos de `sbrk` / `sysinfo` / `sbrk` negativo)

- **Esperado:** nenhum filho vê leitura inconsistente; `freemem` volta ao inicial.
- **Obtido:** 0 filhos com falha; 133246976 → 133246976.
- **Interpretação:** o lock protege a leitura da `freelist`; as leituras concorrentes respeitam os invariantes.
- **Códigos de saída dos filhos:** 2 (`sbrk` falhou), 3 (`sysinfo` falhou), 4 (invariante violado), 5 (`sbrk` negativo falhou).

#### Resultado global

`RESULTADO OK: 0 falha(s)`.

**Observação:** `free` mostrou `freemem` = 133251072 e `sysinfotest` mostrou 133246976, uma diferença de uma página (4096 bytes). A diferença vem do tamanho dos binários: medindo os segmentos `LOAD` de cada ELF com `riscv64-linux-gnu-readelf -lW`, `user/_free` ocupa 2 páginas e `user/_sysinfotest` ocupa 3. A página a mais do `sysinfotest`, alocada pelo `exec`, reduz `freemem` em exatamente 4096 bytes, o que é o comportamento esperado.

### 7.3 Testes de `uname` (`unametest`)

`unametest` segue o formato de saída do `sysinfotest`: cada caso imprime
`Teste N: PASS` ou `Teste N: FAIL`, seguido do resultado global.

##### Teste 1 — Retorno e campos do sistema

- **Esperado:** retorno `0`; `sysname` igual a `SYSNAME`, `sysarq` igual a `SYSARCH` e `sysversion` com o prefixo `xv6-riscv (commit `, terminador NUL dentro do campo e fechamento `)`.
- **Obtido:** PASS.
- **Interpretação:** confirma que a syscall copia os três campos esperados para o usuário.

##### Teste 2 — Ponteiro nulo

- **Esperado:** `uname(0)` retorna `-1`, sem derrubar o kernel.
- **Obtido:** PASS.
- **Interpretação:** o endereço nulo é rejeitado pela cópia da estrutura para o usuário.

##### Teste 3 — Endereço no fim da memória do usuário

- **Esperado:** usar o endereço retornado por `sbrk(0)` como destino retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** o teste cobre um destino que começa exatamente depois da memória alocada pelo processo.

##### Teste 4 — Endereço fora da memória do processo

- **Esperado:** usar `0x80000000` como destino retorna `-1`, sem derrubar o kernel.
- **Obtido:** PASS.
- **Interpretação:** confirma a rejeição de um endereço inválido para o espaço de usuário.

##### Teste 5 — Chamada válida após erros

- **Esperado:** uma nova chamada com estrutura válida retorna `0` e preserva o nome do sistema correto.
- **Obtido:** PASS.
- **Interpretação:** confirma que as chamadas inválidas anteriores não impediram uma chamada válida subsequente.

**Concorrência:** não há caso concorrente dedicado; `uname` apenas consulta e copia dados constantes do sistema, sem alterar estado compartilhado.

**Resultado da bateria:** 5 PASS; `RESULTADO OK: 0 falha(s)`.

### 7.4 Testes de `hostname` (`hostnametest`)

`hostnametest` segue o mesmo formato de saída do `sysinfotest`: cada caso
imprime `Teste N: PASS` ou `Teste N: FAIL`, seguido do resultado global.

##### Teste 1 — Consulta do hostname atual

- **Esperado:** `GET` retorna `0` e produz um hostname não vazio terminado em NUL.
- **Obtido:** PASS.
- **Interpretação:** verifica a consulta inicial e guarda o valor para restaurá-lo ao final.

##### Teste 2 — Inicialização do valor padrão

- **Esperado:** após remover `/hostname_data`, `GET` retorna `0` e o valor `xv6`.
- **Obtido:** PASS.
- **Interpretação:** verifica a inicialização do hostname padrão quando o arquivo ainda não contém valor.

##### Teste 3 — Definir e consultar

- **Esperado:** definir `hostname-test` retorna `0`; a consulta seguinte retorna o mesmo valor.
- **Obtido:** PASS.
- **Interpretação:** cobre o caminho normal de `SET` seguido de `GET`.

##### Teste 4 — Limite permitido

- **Esperado:** aceitar e recuperar um nome com exatamente 63 caracteres.
- **Obtido:** PASS.
- **Interpretação:** valida o limite de `HOSTNAME_MAX - 1`, reservando um byte para o NUL.

##### Teste 5 — Nome vazio

- **Esperado:** `SET` com string vazia retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** confirma a rejeição de hostnames vazios.

##### Teste 6 — Nome acima do limite

- **Esperado:** `SET` com 64 caracteres não terminados em NUL dentro do limite da syscall retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** cobre entrada sem terminador NUL entre os primeiros `HOSTNAME_MAX` bytes.

##### Teste 7 — Operação negativa

- **Esperado:** operação `-1` retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** confirma a rejeição de um código de operação negativo.

##### Teste 8 — Operação desconhecida

- **Esperado:** operação diferente de `HOSTNAME_GET` e `HOSTNAME_SET` retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** confirma a validação do argumento de operação.

##### Teste 9 — Ponteiro de entrada inválido

- **Esperado:** `SET` com endereço igual ao fim da memória do usuário retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica a falha ao copiar a string de entrada do usuário.

##### Teste 10 — Ponteiro de saída nulo

- **Esperado:** `GET` com destino nulo retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica a rejeição de destino nulo.

##### Teste 11 — Ponteiro de saída no fim da memória do usuário

- **Esperado:** `GET` com destino igual ao fim da memória do usuário retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica falha de cópia para um endereço fora da região alocada.

##### Teste 12 — Ponteiro de saída fora do processo

- **Esperado:** `GET` com destino `0x80000000` retorna `-1`.
- **Obtido:** PASS.
- **Interpretação:** verifica a rejeição de endereço inválido para o espaço de usuário.

##### Teste 13 — Concorrência com valores diferentes

- **Esperado:** três processos filhos definem hostnames diferentes e, após cada gravação, leem um valor pertencente ao conjunto válido; ao final, `GET` retorna um desses valores.
- **Obtido:** PASS.
- **Interpretação:** exercita gravações e consultas concorrentes e verifica que o valor observado permanece válido.

##### Teste 14 — Concorrência gravando o mesmo hostname

- **Esperado:** quatro processos filhos fazem oito gravações cada de `shared-hostname`; todos terminam com sucesso e o valor final consultado é `shared-hostname`.
- **Obtido:** PASS.
- **Interpretação:** verifica múltiplos escritores concorrentes tentando definir o mesmo hostname. O xv6 deste projeto não possui threads de usuário; o caso usa processos criados com `fork`.

##### Teste 15 — Restauração do hostname anterior

- **Esperado:** restaurar o valor salvo no Teste 1 e confirmar que `GET` retorna esse mesmo valor.
- **Obtido:** PASS.
- **Interpretação:** evita deixar o hostname alterado após a execução da bateria.

**Resultado da bateria:** 15 PASS; `RESULTADO OK: 0 falha(s)`.

### 7.5 Testes de `getprocs`

- Casos de sucesso: **[PENDENTE]**
- Argumentos inválidos: **[PENDENTE]**
- Limites: **[PENDENTE]**
- Falhas / ponteiros inválidos: **[PENDENTE]**
- Concorrência: **[PENDENTE]**

### 7.6 Teste de regressão geral

**[PENDENTE]** Programa de testes geral, separado do `sysinfotest`, que verifica que os programas e testes originais do xv6 continuam funcionando.

Itens a registrar:

- Resultado de `usertests -q` no xv6 original (commit-base): **[PENDENTE]**
- Resultado de `usertests -q` no xv6 modificado: **[PENDENTE]**
- Resultado de `usertests` completo (uma vez, no final): **[PENDENTE]**
- Regressões encontradas (ou "nenhuma"): **[PENDENTE]**
- Comando para reproduzir: **[PENDENTE]**

---

## 8. Limitações conhecidas

### 8.1 `sysinfo` / `free`

1. **Valor instantâneo.** `freemem` pode mudar logo depois do retorno, porque outros processos alocam e liberam memória. O valor é um retrato do momento da contagem.
2. **Custo O(n)** da contagem, com o `kmem.lock` retido durante ela.
3. **Escrita parcial em erro (a verificar).** Como a cópia para o usuário é feita página a página, um buffer que cruza o fim da região mapeada pode ter parte dos bytes gravada antes de o retorno `-1`. Os testes verificam só o valor de retorno, não que o buffer ficou intacto. **[PENDENTE: confirmar lendo o `copyout` e ajustar o texto.]**
4. **Os testes assumem `sizeof(sysmem) == 16`.** O teste de fronteira usa `top - 8`; se a estrutura mudar, ele deixa de cobrir a fronteira como pretendido.
5. **Teste 3** usa `>=` em vez de `==` para a queda de memória. Isso tolera páginas de tabela extras, mas deixa o teste mais permissivo.
6. **Teste 5:** a condição `freemem > mem0` na prática nunca falha (os `fork` já consomem memória antes das leituras). O teste verifica principalmente `% PGSIZE` e `<= allocmem`.
7. **`allocmem` é constante** e não reflete a memória usada por processos.

### 8.2 `uname` e `hostname`

- `uname` reporta a arquitetura e o hash de commit usados na compilação; não detecta dinamicamente mudanças de arquitetura ou revisão após o build.
- O buffer de `GET` de `hostname` não recebe seu tamanho como argumento da syscall; o chamador deve fornecer espaço suficiente para o nome e o terminador NUL.
- `hostname` limita o armazenamento a 63 caracteres, reservando um byte para o NUL em `copyinstr`.

### 8.3 Gerais

- Warnings do linker (seção 6.3).
- **[PENDENTE]** Outras limitações do grupo.

---

## 9. Lista de pendências (checklist)

- [ ] Integrantes, matrículas e commit-base (seção 1)
- [ ] `USO-LLM.md`
- [ ] Confirmar os responsáveis por `uname` e `hostname` e atualizar o estado real dos demais programas (seção 2)
- [ ] Confirmar arquivos de registro da syscall e `Makefile` (seção 3.1)
- [ ] Documentar `getprocs` e seu programa (seções 4.4 e 5.4)
- [ ] Versões das ferramentas (seção 6.1)
- [ ] Verificação em cópia limpa / zip final, com data (seção 6.4)
- [ ] Testes de `getprocs` (seção 7.5)
- [ ] Teste de regressão geral e resultados de `usertests` (seção 7.6)
- [ ] Limitações das demais partes (seção 8.2)
- [ ] Relatório em PDF com análise dos testes
- [ ] Buscar `PENDENTE` neste arquivo e confirmar que não sobrou nenhum
