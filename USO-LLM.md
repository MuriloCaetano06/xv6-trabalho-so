# USO-LLM — Declaração de uso de ferramentas de IA

> **Convenção deste documento:** tudo marcado com **`[PENDENTE]`** ainda precisa ser
> preenchido ou confirmado pelo grupo. Procure por `PENDENTE` antes de entregar.
> O texto abaixo foi redigido a partir das respostas do grupo ao questionário;
> nada foi acrescentado além do que foi informado.

---

## 1. Identificação

- **Grupo / integrantes (nome e matrícula):** `Murilo Caetano - 20250015850`, `Alexandre Gabriel - 20250006019`, `Samuel Silva - 20250016104`
- **Trabalho:** extensão do xv6 (chamadas ao sistema e programas de usuário).
- **Commit entregue:** **[PENDENTE]** (Antes)

---

## 2. Ferramentas utilizadas

O grupo **utilizou** ferramentas de IA generativa neste trabalho.

- **Claude** (Anthropic) — modelo/versão: `Sonnet 5.5`
- **ChatGPT** (OpenAI) — modelo/versão: `GPT-6`
- **Gemini** (Google), integrado à busca do Google — modelo/versão: `Gemini 4 Hydrogen`

**Quem usou:** todos os integrantes utilizaram as ferramentas de IA listadas acima. 

---

## 3. Atividades em que houve uso

Houve uso em todas as áreas do trabalho:

- código do kernel (chamadas ao sistema e funções de apoio);
- programas de usuário;
- testes;
- depuração de erros de compilação e de execução;
- documentação (README, relatório, mensagens de commit);
- explicação de conceitos e do funcionamento do xv6;
- scripts de apoio (coleta de versões, medições).

---

## 4. Natureza do uso

- **Em todos os casos**, a IA foi usada para explicar o funcionamento do código e o uso do xv6, inclusive como ferramenta de pesquisa e de apoio com funções do xv6.
- **Houve código sugerido pela IA nos fontes entregues.** Alguns trechos foram copiados, por inteiro ou em parte, e depois modificados pelos integrantes.
- **Arquivos e funções que contêm trechos originados de sugestões de IA:** a IA foi usada de forma extensiva, mesmo quando apenas como ferramenta de pesquisa ou de apoio com funções do xv6.

---

## 5. Exemplo de erro da IA e como foi tratado

A IA sugeriu uma chamada a `copyout` com **4 argumentos**, sem o `uint64 psz` no segundo argumento, em vez da versão de **5 argumentos** usada nesta versão do xv6.

- **Como foi detectado:** o código falhou na compilação, e o integrante pesquisou de forma independente a implementação de `copyout`.
- **Correção:** a chamada em `sys_sysinfo` passou a usar a assinatura de 5 argumentos, incluindo `uint64 psz`.

---

## 6. Verificação do que a IA produziu

O conteúdo gerado ou sugerido pela IA foi verificado por:

- compilação (`make clean && make qemu`);
- execução dos testes (`sysinfotest` e demais);
- pesquisa independente sobre o funcionamento das funções envolvidas;
- análise das funções do xv6 na documentação e nos fontes.

Todas as partes do código, inclusive os trechos que vieram de IA, foram analisadas, testadas e compreendidas pelos integrantes, e pesquisadas de forma independente quando necessário. Cada integrante analisou a sua parte **e também as partes dos outros integrantes**.

---

## 7. Outras fontes de apoio

- Documentação do xv6-riscv.
- Pesquisas no Google.
- Vídeo "Projeto 1 xv6 - Adicionando uma system call", do Professor Igor Gonzalez. 

---

## 8. Uso de IA nesta documentação

Neste trabalho, o assistente Claude foi usado para:

- revisar o `sysinfotest.c` e apontar limitações dos testes;
- redigir o rascunho do `README-TRABALHO.md`;
- escrever uma mensagem de commit para o `sysinfotest.c`;
- escrever comandos de apoio para coletar as versões das ferramentas e medir as páginas ocupadas pelos binários;
- redigir esta declaração a partir das respostas do grupo.

Os resultados de execução (logs de teste, de build e medições) vieram de execuções feitas pelos integrantes, e o conteúdo da documentação foi conferido por eles.

---

## 9. Responsabilidade

Os integrantes são responsáveis por todo o conteúdo entregue, incluindo os trechos que tiveram auxílio de IA, e conseguem explicar o código da própria parte e da parte dos outros integrantes. 
