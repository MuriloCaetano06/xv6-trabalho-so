#include "stddef.h"
#include "kernel/types.h"
#include "user/user.h"

int
execute(char *command, char *args[])
{
  int pid = fork();
  if (pid < 0)
    return -1;
  if (pid == 0) {
    exec(command, args);
    fprintf(2, "generaltest: falha ao executar %s\n", command);
    exit(127);
  }
  int st;
  wait(&st);
  return st;
}

int
main(void)
{
  char *commandnames[] = {"sysinfotest", "unametest", "hostnametest",
                          "getprocstest", "cmdtest","usertests"};
  char *args[][3] = {{"sysinfotest", NULL},
                     {"unametest", NULL},
                     {"hostnametest", NULL},
                     {"getprocstest", NULL},
                     {"cmdtest", NULL},
                     {"usertests", "-q", NULL}};

  for (int i = 0; i < 6; i++) {
    execute(commandnames[i], args[i]);
  }

  exit(0);
}