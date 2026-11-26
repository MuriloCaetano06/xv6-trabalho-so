#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/sysdata.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{

  if (argc > 2) {
    printf("Uso: uname [-s|-v|-m|-a]\n");
    exit(1);
  }

  struct sysdata info;

  if (uname(&info) < 0) {
    printf("uname: erro ao obter informações\n");
    exit(1);
  }

  if (argc == 1 || strcmp(argv[1], "-s") == 0) {
    printf("%s\n", info.sysname);
  }
  else if (strcmp(argv[1], "-v") == 0) {
    printf("%s\n", info.sysversion);
  }
  else if (strcmp(argv[1], "-m") == 0) {
    printf("%s\n", info.sysarq);
  }
  else if (strcmp(argv[1], "-a") == 0) {
    printf("%s %s %s\n", info.sysname, info.sysversion, info.sysarq);
  }
  else {
    printf("Uso: uname [-s|-v|-m|-a]\n");
    exit(1);
  }
  exit(0);
}