#include "kernel/param.h"
#include "user/user.h"

static char output[4096];

static int
contains(const char *text, int length, const char *needle)
{
  int text_i;
  int needle_i;
  int needle_len = strlen(needle);

  if (needle_len == 0)
    return 1;
  if (needle_len > length)
    return 0;

  for (text_i = 0; text_i <= length - needle_len; text_i++) {
    for (needle_i = 0; needle_i < needle_len; needle_i++) {
      if (text[text_i + needle_i] != needle[needle_i])
        break;
    }
    if (needle_i == needle_len)
      return 1;
  }
  return 0;
}

static int
run_ps(void)
{
  int fd[2];
  int pid;
  int status;
  int total = 0;
  int repeated_ok = 1;
  char *argv[2];

  if (pipe(fd) < 0) {
    printf("[TC-41] FAIL\n");
    printf("[TC-42] FAIL\n");
    printf("[TC-43] FAIL\n");
    printf("[TC-44] FAIL\n");
    printf("[TC-45] FAIL\n");
    return 0;
  }

  pid = fork();
  if (pid < 0) {
    close(fd[0]);
    close(fd[1]);
    printf("[TC-41] FAIL\n");
    printf("[TC-42] FAIL\n");
    printf("[TC-43] FAIL\n");
    printf("[TC-44] FAIL\n");
    printf("[TC-45] FAIL\n");
    return 0;
  }

  if (pid == 0) {
    close(fd[0]);
    close(1);
    if (dup(fd[1]) != 1) {
      close(fd[1]);
      exit(1);
    }
    close(fd[1]);
    argv[0] = "ps";
    argv[1] = 0;
    exec("ps", argv);
    exit(1);
  }

  close(fd[1]);
  for (;;) {
    int n = read(fd[0], output + total, sizeof(output) - total);
    if (n <= 0)
      break;
    total += n;
    if (total == sizeof(output))
      break;
  }
  close(fd[0]);

  status = 0;
  if (wait(&status) != pid || status != 0) {
    printf("[TC-41] FAIL\n");
  } else {
    printf("[TC-41] PASS\n");
  }

  if (contains(output, total, "PID\tPPID\tSTATE\t\tMEM\tNAME\n")) {
    printf("[TC-42] PASS\n");
  } else {
    printf("[TC-42] FAIL\n");
  }
  if (contains(output, total, "\tps\n")) {
    printf("[TC-43] PASS\n");
  } else {
    printf("[TC-43] FAIL\n");
  }
  if (contains(output, total, "PID\tPPID\tSTATE") &&
      total > (int)strlen("PID\tPPID\tSTATE\t\tMEM\tNAME\n")) {
    printf("[TC-44] PASS\n");
  } else {
    printf("[TC-44] FAIL\n");
  }

  if (total == sizeof(output)) {
    repeated_ok = 0;
  }
  return repeated_ok && status == 0;
}

int
main(void)
{
  int ok = run_ps();
  int i;

  for (i = 0; i < 3; i++) {
    int fd[2];
    int pid;
    int status;
    char local[512];
    int total = 0;

    if (pipe(fd) < 0) {
      ok = 0;
      continue;
    }
    pid = fork();
    if (pid < 0) {
      close(fd[0]);
      close(fd[1]);
      ok = 0;
      continue;
    }
    if (pid == 0) {
      close(fd[0]);
      close(1);
      if (dup(fd[1]) != 1) {
        close(fd[1]);
        exit(1);
      }
      close(fd[1]);
      {
        char *argv[2];
        argv[0] = "ps";
        argv[1] = 0;
        exec("ps", argv);
      }
      exit(1);
    }
    close(fd[1]);
    for (;;) {
      int n = read(fd[0], local + total, sizeof(local) - total);
      if (n <= 0)
        break;
      total += n;
      if (total == sizeof(local))
        break;
    }
    close(fd[0]);
    status = 0;
    if (wait(&status) != pid || status != 0 ||
        !contains(local, total, "PID\tPPID\tSTATE"))
      ok = 0;
  }

  printf("[TC-45] %s\n", ok ? "PASS" : "FAIL");
  exit(ok ? 0 : 1);
}
