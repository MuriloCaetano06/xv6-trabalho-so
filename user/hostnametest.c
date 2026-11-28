#include "kernel/types.h"
#include "kernel/hostname.h"
#include "user/user.h"

static int failures;

static int
same_name(const char *left, const char *right)
{
  uint i;

  for (i = 0; i < HOSTNAME_MAX; i++) {
    if (left[i] != right[i])
      return 0;
    if (left[i] == '\0')
      return 1;
  }
  return 0;
}

static int
valid_name(const char *name)
{
  uint i;

  for (i = 0; i < HOSTNAME_MAX; i++) {
    if (name[i] == '\0')
      return i > 0;
  }
  return 0;
}

static int
is_one_of(const char *name, char names[][HOSTNAME_MAX], int count)
{
  int i;

  for (i = 0; i < count; i++) {
    if (same_name(name, names[i]))
      return 1;
  }
  return 0;
}

static void
report(int test, int passed, const char *description)
{
  if (passed) {
    printf("Teste %d: PASS - %s\n", test, description);
  } else {
    printf("Teste %d: FAIL - %s\n", test, description);
    failures++;
  }
}

int
main(void)
{
  char original[HOSTNAME_MAX];
  char name[HOSTNAME_MAX];
  char boundary[HOSTNAME_MAX];
  char too_long[HOSTNAME_MAX + 1];
  char *user_end = sbrk(0);
  int original_valid;
  int ok;
  int i;

  original_valid =
    hostname(original, HOSTNAME_GET) == 0 && valid_name(original);
  report(1, original_valid, "consulta hostname atual");
  if (!original_valid) {
    printf("RESULTADO FALHOU: %d falha(s)\n", failures);
    exit(1);
  }

  ok = unlink("/hostname_data") == 0 && hostname(name, HOSTNAME_GET) == 0 &&
       same_name(name, "xv6");
  report(2, ok, "inicializa hostname padrao");

  ok = hostname("hostname-test", HOSTNAME_SET) == 0 &&
       hostname(name, HOSTNAME_GET) == 0 && same_name(name, "hostname-test");
  report(3, ok, "define e consulta um hostname");

  boundary[HOSTNAME_MAX - 1] = '\0';
  for (i = 0; i < HOSTNAME_MAX - 1; i++)
    boundary[i] = 'a';
  ok = hostname(boundary, HOSTNAME_SET) == 0 &&
       hostname(name, HOSTNAME_GET) == 0 && same_name(name, boundary);
  report(4, ok, "aceita o limite de 63 caracteres");

  for (i = 0; i < HOSTNAME_MAX; i++)
    too_long[i] = 'b';
  too_long[HOSTNAME_MAX] = '\0';
  report(5, hostname("", HOSTNAME_SET) == -1, "rejeita hostname vazio");
  report(6, hostname(too_long, HOSTNAME_SET) == -1,
         "rejeita hostname acima do limite");

  report(7, hostname(name, -1) == -1, "rejeita operacao negativa");
  report(8, hostname(name, HOSTNAME_SET + 1) == -1,
         "rejeita operacao desconhecida");

  report(9, hostname(user_end, HOSTNAME_SET) == -1,
         "rejeita endereco de entrada fora da memoria do usuario");
  report(10, hostname(0, HOSTNAME_GET) == -1, "rejeita endereco de saida nulo");
  report(11, hostname(user_end, HOSTNAME_GET) == -1,
         "rejeita endereco de saida no fim da memoria do usuario");
  report(12, hostname((char *)0x80000000UL, HOSTNAME_GET) == -1,
         "rejeita endereco de saida fora da memoria do processo");

  {
    char names[3][HOSTNAME_MAX] = {"hostname-a", "hostname-b", "hostname-c"};
    int children = 0;
    int fork_failed = 0;
    int children_ok = 1;

    for (i = 0; i < 3; i++) {
      int pid = fork();

      if (pid < 0) {
        fork_failed = 1;
        break;
      }
      if (pid == 0) {
        int iteration;
        char current[HOSTNAME_MAX];

        for (iteration = 0; iteration < 3; iteration++) {
          if (hostname(names[i], HOSTNAME_SET) < 0 ||
              hostname(current, HOSTNAME_GET) < 0 ||
              !is_one_of(current, names, 3))
            exit(1);
        }
        exit(0);
      }
      children++;
    }

    for (i = 0; i < children; i++) {
      int status;
      if (wait(&status) < 0 || status != 0)
        children_ok = 0;
    }

    ok = !fork_failed && children == 3 && children_ok &&
         hostname(name, HOSTNAME_GET) == 0 && is_one_of(name, names, 3);
    report(13, ok, "consultas e alteracoes concorrentes");
  }

  {
    int children = 0;
    int fork_failed = 0;
    int children_ok = 1;

    for (i = 0; i < 4; i++) {
      int pid = fork();

      if (pid < 0) {
        fork_failed = 1;
        break;
      }
      if (pid == 0) {
        int iteration;

        for (iteration = 0; iteration < 8; iteration++) {
          if (hostname("shared-hostname", HOSTNAME_SET) < 0)
            exit(1);
        }
        exit(0);
      }
      children++;
    }

    for (i = 0; i < children; i++) {
      int status;
      if (wait(&status) < 0 || status != 0)
        children_ok = 0;
    }

    ok = !fork_failed && children == 4 && children_ok &&
         hostname(name, HOSTNAME_GET) == 0 &&
         same_name(name, "shared-hostname");
    report(14, ok, "varios processos definem o mesmo hostname");
  }

  ok = hostname(original, HOSTNAME_SET) == 0 &&
       hostname(name, HOSTNAME_GET) == 0 && same_name(name, original);
  report(15, ok, "restaura hostname anterior");

  if (failures == 0)
    printf("RESULTADO OK: 0 falha(s)\n");
  else
    printf("RESULTADO FALHOU: %d falha(s)\n", failures);

  exit(failures == 0 ? 0 : 1);
}
