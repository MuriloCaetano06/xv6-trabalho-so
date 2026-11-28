#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/sysdata.h"
#include "user/user.h"

int
main(
  int argc,
  char *argv
    []) // Função principal do programa uname e interpretador de argumentos de linha de comando
{

  if (
    argc >
    2) { // Verifica se o número de argumentos é maior que 2 (o programa e uma opção)
    printf("Uso: uname [-s|-v|-m|-a]\n");
    exit(1);
  }

  struct sysdata info;

  if (uname(&info) < 0) { // Verifica se a chamada de sistema uname falhou
    printf("uname: erro ao obter informações\n");
    exit(1);
  }

  if (
    argc == 1 ||
    strcmp(argv[1], "-s") ==
      0) { // Se não houver argumentos ou se o argumento for "-s", imprime o nome do sistema
    printf("%s\n", info.sysname);
  } else if (strcmp(argv[1], "-v") ==
             0) { // Se o argumento for "-v", imprime a versão do sistema
    printf("%s\n", info.sysversion);
  } else if (strcmp(argv[1], "-m") ==
             0) { // Se o argumento for "-m", imprime a arquitetura do sistema
    printf("%s\n", info.sysarq);
  } else if (
    strcmp(argv[1], "-a") ==
    0) { // Se o argumento for "-a", imprime todas as informações do sistema
    printf("%s %s %s\n", info.sysname, info.sysversion, info.sysarq);
  } else { //Se o argumento não for reconhecido, imprime a mensagem de uso e sai com erro
    printf("Usage: uname [-s|-v|-m|-a]\n");
    exit(1);
  }
  exit(0);
}