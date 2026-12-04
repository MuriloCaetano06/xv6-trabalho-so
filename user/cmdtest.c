#include "kernel/types.h"
#include "kernel/sysdata.h"
#include "user/user.h"
// Testes dos comandos free, uname, hostname e ps (via fork/exec + pipe).

static int failures, tests;
static char out[2048];

static void
report(int ok, char *desc)
{
  tests++;
  printf("Teste %d: %s - %s\n", tests, ok ? "PASS" : "FAIL", desc);
  if (!ok)
    failures++;
}

// Executa argv, captura stdout+stderr em out e devolve o código de saída.
static int
run(char *argv[])
{
  int p[2], n = 0, r, st = -1;
  char d;

  out[0] = 0;
  if (pipe(p) < 0)
    return -1;
  int pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0) {
    close(1);
    dup(p[1]);
    close(2);
    dup(p[1]);
    close(p[0]);
    close(p[1]);
    exec(argv[0], argv);
    exit(127);
  }
  close(p[1]);
  while (n < (int)sizeof(out) - 1 &&
         (r = read(p[0], out + n, sizeof(out) - 1 - n)) > 0)
    n += r;
  out[n] = 0;
  while (read(p[0], &d, 1) > 0)
    ;
  close(p[0]);
  wait(&st);
  return st;
}

static int
starts(char *s, char *prefix)
{
  for (; *prefix; s++, prefix++)
    if (*s != *prefix)
      return 0;
  return 1;
}

static int
contains(char *s, char *sub)
{
  for (; *s; s++)
    if (starts(s, sub))
      return 1;
  return 0;
}

// A primeira linha de out é exatamente expected.
static int
line_is(char *expected)
{
  int n = strlen(expected);
  return starts(out, expected) && (out[n] == '\n' || out[n] == 0);
}

int
main(void)
{
  char orig[128], big[65];
  int i;

  // uname
  char *u0[] = {"uname", 0}, *us[] = {"uname", "-s", 0};
  char *um[] = {"uname", "-m", 0}, *uv[] = {"uname", "-v", 0};
  char *ua[] = {"uname", "-a", 0}, *ux[] = {"uname", "-x", 0};
  char *uas[] = {"uname", "-a", "-s", 0};
  report(run(u0) == 0 && line_is("xv6"), "uname sem opção imprime o nome");
  report(run(us) == 0 && line_is("xv6"), "uname -s imprime o nome");
  report(run(um) == 0 && line_is(SYSARCH), "uname -m imprime a arquitetura");
  report(run(uv) == 0 && starts(out, "xv6-riscv (commit "),
         "uname -v imprime a versão");
  report(run(ua) == 0 && starts(out, "xv6 xv6-riscv (commit ") &&
           contains(out, SYSARCH),
         "uname -a imprime os três campos");
  report(run(ux) == 1, "uname -x (opção inválida) sai com 1");
  report(run(uas) == 1, "uname -a -s (argumentos demais) sai com 1");

  // hostname
  char *hg[] = {"hostname", "get", 0},
       *hs[] = {"hostname", "set", "cmdtest-host", 0};
  char *h0[] = {"hostname", 0}, *hset[] = {"hostname", "set", 0};
  char *hfoo[] = {"hostname", "foo", 0}, *hbig[] = {"hostname", "set", big, 0};
  orig[0] = 0;
  if (run(hg) == 0)
    for (i = 0; i < 127 && out[i] && out[i] != '\n'; i++)
      orig[i] = out[i], orig[i + 1] = 0;
  report(orig[0] != 0, "hostname get devolve um nome");
  report(run(hs) == 0, "hostname set <nome> sai com 0");
  report(run(hg) == 0 && line_is("cmdtest-host"),
         "hostname get devolve o nome definido");
  report(run(h0) == 1, "hostname sem argumentos sai com 1");
  report(run(hset) == 1, "hostname set sem nome sai com 1");
  report(run(hfoo) == 1, "hostname com operação inválida sai com 1");
  memset(big, 'a', 64);
  big[64] = 0;
  report(run(hbig) == 1, "hostname set com 64 caracteres sai com 1");
  report(run(hg) == 0 && line_is("cmdtest-host"), "nome não muda após falhas");
  if (orig[0]) {
    char *hr[] = {"hostname", "set", orig, 0};
    run(hr); // restaura o nome original
  }

  // free
  char *f0[] = {"free", 0}, *fx[] = {"free", "extra", 0};
  int st = run(f0);
  char *a = out + 18; // após "Allocable memory: "
  char *f = out;
  while (*f && !starts(f, "Free memory: "))
    f++;
  report(st == 0 && starts(out, "Allocable memory: ") && *f &&
           atoi(f + 13) > 0 && atoi(f + 13) <= atoi(a),
         "free mostra memória alocável e livre (livre <= alocável)");
  report(run(fx) == 0 && starts(out, "Allocable memory: "),
         "free ignora argumentos extras");

  // ps
  char *p0[] = {"ps", 0}, *px[] = {"ps", "extra", 0};
  report(run(p0) == 0 && starts(out, "PID") && contains(out, "init") &&
           contains(out, "RUNNING"),
         "ps mostra cabeçalho, init e o próprio ps em execução");
  report(run(px) == 0 && starts(out, "PID"), "ps ignora argumentos extras");

  printf("%s: %d falha(s)\n", failures ? "RESULTADO FALHOU" : "RESULTADO OK",
         failures);
  exit(failures != 0);
}
