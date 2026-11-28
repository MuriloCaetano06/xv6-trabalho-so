#include "kernel/types.h"
#include "kernel/sysdata.h"
#include "user/user.h"

#define SYSVERSION_PREFIX "xv6-riscv (commit "

static int failures;

static int
field_equals(const char *field, uint size, const char *expected)
{
  uint i;

  for (i = 0; i < size && expected[i] != '\0'; i++) {
    if (field[i] != expected[i])
      return 0;
  }
  return i < size && expected[i] == '\0' && field[i] == '\0';
}

static int
version_is_valid(const char *version, uint size)
{
  uint i;

  for (i = 0; i < sizeof(SYSVERSION_PREFIX) - 1; i++) {
    if (i >= size || version[i] != SYSVERSION_PREFIX[i])
      return 0;
  }

  for (; i < size && version[i] != '\0'; i++) {
  }

  return i < size && i > sizeof(SYSVERSION_PREFIX) && version[i - 1] == ')';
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
  struct sysdata info;
  uint64 user_end = (uint64)sbrk(0);
  int ok;

  ok = uname(&info) == 0 &&
       field_equals(info.sysname, sizeof(info.sysname), SYSNAME) &&
       field_equals(info.sysarq, sizeof(info.sysarq), SYSARCH) &&
       version_is_valid(info.sysversion, sizeof(info.sysversion));
  report(1, ok, "retorno e campos do sistema");

  report(2, uname(0) == -1, "rejeita endereco nulo");
  report(3, uname((struct sysdata *)user_end) == -1,
         "rejeita endereco no fim da memoria do usuario");
  report(4, uname((struct sysdata *)0x80000000UL) == -1,
         "rejeita endereco fora da memoria do processo");

  ok = uname(&info) == 0 &&
       field_equals(info.sysname, sizeof(info.sysname), SYSNAME);
  report(5, ok, "continua funcionando apos chamadas invalidas");

  if (failures == 0)
    printf("RESULTADO OK: 0 falha(s)\n");
  else
    printf("RESULTADO FALHOU: %d falha(s)\n", failures);

  exit(failures == 0 ? 0 : 1);
}
