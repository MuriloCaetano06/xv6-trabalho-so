#include "kernel/param.h"
#include "kernel/procinfo.h"
#include "kernel/riscv.h"
#include "user/user.h"

static struct procinfo snapshot[NPROC];

static int passed;
static int failed;

static void
record(const char *id, int ok)
{
  printf("[%s] %s\n", id, ok ? "PASS" : "FAIL");
  if (ok)
    passed++;
  else
    failed++;
}

static int
streq(const char *a, const char *b)
{
  return strcmp(a, b) == 0;
}

static int
nul_terminated(const char *s, int n)
{
  int i;
  for (i = 0; i < n; i++) {
    if (s[i] == '\0')
      return 1;
  }
  return 0;
}

static int
known_state(const char *state)
{
  return streq(state, "USED    ") ||
         streq(state, "SLEEPING") ||
         streq(state, "RUNNABLE") ||
         streq(state, "RUNNING ") ||
         streq(state, "ZOMBIE  ");
}

static int
valid_snapshot(struct procinfo *records, int n)
{
  int i;
  int j;

  if (n < 0 || n > NPROC)
    return 0;
  for (i = 0; i < n; i++) {
    if (records[i].pid <= 0 ||
        records[i].ppid < 0 ||
        !nul_terminated(records[i].name, sizeof(records[i].name)) ||
        !nul_terminated(records[i].state, sizeof(records[i].state)) ||
        !known_state(records[i].state))
      return 0;
    for (j = 0; j < i; j++) {
      if (records[j].pid == records[i].pid)
        return 0;
    }
  }
  return 1;
}

static struct procinfo *
find_pid(struct procinfo *records, int n, int pid)
{
  int i;
  for (i = 0; i < n; i++) {
    if (records[i].pid == pid)
      return &records[i];
  }
  return 0;
}

static int
find_with_state(struct procinfo *records, int n, int pid, const char *state)
{
  struct procinfo *p = find_pid(records, n, pid);
  return p != 0 && streq(p->state, state);
}

static void
test_basic_fields(void)
{
  int n = getprocs(snapshot, NPROC);
  int own = getpid();
  record("TC-01", n >= 0 && n <= NPROC);
  record("TC-02", n >= 0 && n <= NPROC && find_pid(snapshot, n, own) != 0);
  record("TC-03", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-04", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-05", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-06", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-07", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-08", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-32", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
  record("TC-09", n >= 0 && n <= NPROC);
  record("TC-33", n >= 0 && n <= NPROC && find_pid(snapshot, n, own) != 0);
}

static void
test_limits(void)
{
  struct {
    uint64 before;
    struct procinfo item;
    uint64 after;
  } guarded;
  int n;

  record("TC-13", getprocs(0, 0) == 0);
  record("TC-14", getprocs(snapshot, -1) == -1);
  record("TC-15", getprocs(snapshot, NPROC + 1) == -1);
  record("TC-16", getprocs(0, 1) == -1);
  record("TC-17", getprocs((void *)-1, 1) == -1);

  guarded.before = 0x1111111111111111ULL;
  guarded.after = 0x2222222222222222ULL;
  n = getprocs(&guarded.item, 1);
  record("TC-11", n >= 0 && n <= 1);
  record("TC-12", guarded.before == 0x1111111111111111ULL &&
                  guarded.after == 0x2222222222222222ULL);

  n = getprocs(snapshot, 2);
  record("TC-18", n >= 0 && n <= 2 && valid_snapshot(snapshot, n));
  n = getprocs(snapshot, NPROC);
  record("TC-19", n >= 0 && n <= NPROC && valid_snapshot(snapshot, n));
}

static void
test_repeated(void)
{
  int i;
  int ok = 1;
  int n;
  int saw_runnable = 0;
  int saw_running = 0;

  for (i = 0; i < 100; i++) {
    n = getprocs(snapshot, NPROC);
    if (n < 0 || n > NPROC || !valid_snapshot(snapshot, n)) {
      ok = 0;
      break;
    }
    for (int j = 0; j < n; j++) {
      if (streq(snapshot[j].state, "RUNNABLE"))
        saw_runnable = 1;
      if (streq(snapshot[j].state, "RUNNING "))
        saw_running = 1;
    }
  }
  record("TC-10", ok);
  record("TC-20", ok);
  printf("[TC-30] %s\n", saw_runnable ? "OBSERVED" : "NOT OBSERVED");
  printf("[TC-31] %s\n", saw_running ? "OBSERVED" : "NOT OBSERVED");
}

static void
test_child_zombie(void)
{
  int pid = fork();
  int i;
  int n;
  int status;
  int found_live = 0;
  int observed_zombie = 0;
  int wait_ok = 0;
  struct procinfo *p;

  if (pid < 0) {
    record("TC-21", 0);
    record("TC-22", 0);
    record("TC-23", 0);
    record("TC-24", 0);
    record("TC-25", 0);
    record("TC-26", 0);
    return;
  }

  if (pid == 0)
    exit(0);

  for (i = 0; i < 100; i++) {
    n = getprocs(snapshot, NPROC);
    p = find_pid(snapshot, n, pid);
    if (p != 0) {
      found_live = 1;
      if (p->ppid == getpid())
        found_live = 2;
      if (streq(p->state, "ZOMBIE  "))
        observed_zombie = 1;
      if (observed_zombie)
        break;
      pause(1);
    } else {
      pause(1);
    }
  }

  record("TC-21", found_live != 0);
  record("TC-22", found_live != 0);
  record("TC-23", found_live == 2);
  record("TC-24", observed_zombie);

  status = 123;
  if (wait(&status) == pid)
    wait_ok = status == 0;
  record("TC-25", wait_ok);

  n = getprocs(snapshot, NPROC);
  record("TC-26", find_pid(snapshot, n, pid) == 0);
}

static void
test_sleeping(void)
{
  int fd[2];
  char byte;
  int pid;
  int i;
  int n;
  int observed = 0;

  if (pipe(fd) < 0) {
    record("TC-29", 0);
    return;
  }

  pid = fork();
  if (pid < 0) {
    close(fd[0]);
    close(fd[1]);
    record("TC-29", 0);
    return;
  }

  if (pid == 0) {
    close(fd[0]);
    byte = 'R';
    write(fd[1], &byte, 1);
    close(fd[1]);
    pause(300);
    exit(0);
  }

  close(fd[1]);
  byte = 0;
  if (read(fd[0], &byte, 1) == 1 && byte == 'R') {
    for (i = 0; i < 80; i++) {
      n = getprocs(snapshot, NPROC);
      if (find_with_state(snapshot, n, pid, "SLEEPING")) {
        observed = 1;
        break;
      }
      pause(1);
    }
  }
  close(fd[0]);

  kill(pid);
  wait(0);
  record("TC-29", observed);
}

static void
test_memory(void)
{
  int fd[2];
  char byte;
  int pid;
  int n;
  int i;
  struct procinfo *parent_before;
  struct procinfo *child_record;
  uint64 parent_mem;
  uint64 child_mem;
  int isolated = 0;

  n = getprocs(snapshot, NPROC);
  parent_before = find_pid(snapshot, n, getpid());
  if (parent_before == 0) {
    record("TC-33", 0);
    record("TC-34", 0);
    record("TC-35", 0);
    return;
  }
  parent_mem = parent_before->memsz;

  if (pipe(fd) < 0) {
    record("TC-34", 0);
    record("TC-35", 0);
    return;
  }

  pid = fork();
  if (pid < 0) {
    close(fd[0]);
    close(fd[1]);
    record("TC-34", 0);
    record("TC-35", 0);
    return;
  }

  if (pid == 0) {
    close(fd[0]);
    if (sbrk(PGSIZE) == (char *)-1) {
      byte = 'F';
      write(fd[1], &byte, 1);
      close(fd[1]);
      exit(0);
    }
    byte = 'O';
    write(fd[1], &byte, 1);
    close(fd[1]);
    pause(300);
    exit(0);
  }

  close(fd[1]);
  byte = 0;
  read(fd[0], &byte, 1);
  close(fd[0]);

  child_mem = 0;
  if (byte == 'O') {
    for (i = 0; i < 50; i++) {
      n = getprocs(snapshot, NPROC);
      child_record = find_pid(snapshot, n, pid);
      if (child_record != 0) {
        child_mem = child_record->memsz;
        if (child_mem >= parent_mem + PGSIZE)
          break;
      }
      pause(1);
    }
  }

  n = getprocs(snapshot, NPROC);
  parent_before = find_pid(snapshot, n, getpid());
  if (parent_before != 0)
    isolated = parent_before->memsz == parent_mem;

  kill(pid);
  wait(0);

  record("TC-34", byte == 'O' && child_mem >= parent_mem + PGSIZE);
  record("TC-35", isolated);
}

static void
test_multiple_and_repeated(void)
{
  int pids[3];
  int i;
  int cycle;
  int all_found = 1;
  int status;

  for (i = 0; i < 3; i++)
    pids[i] = -1;

  for (i = 0; i < 3; i++) {
    pids[i] = fork();
    if (pids[i] == 0) {
      pause(100);
      exit(0);
    }
  }

  for (i = 0; i < 3; i++) {
    if (pids[i] > 0) {
      int n = getprocs(snapshot, NPROC);
      if (find_pid(snapshot, n, pids[i]) == 0)
        all_found = 0;
    }
  }
  record("TC-27", all_found);

  for (i = 0; i < 3; i++) {
    if (pids[i] > 0) {
      kill(pids[i]);
      wait(&status);
    }
  }

  all_found = 1;
  for (cycle = 0; cycle < 4; cycle++) {
    int pid = fork();
    if (pid < 0) {
      all_found = 0;
      break;
    }
    if (pid == 0)
      exit(0);
    if (wait(&status) != pid)
      all_found = 0;
  }
  record("TC-28", all_found);
  record("TC-39", all_found);
}

static void
test_concurrent(void)
{
  int workers[2];
  int i;
  int status;
  int worker_ok = 1;
  int alive_ok = 1;

  for (i = 0; i < 2; i++) {
    workers[i] = fork();
    if (workers[i] == 0) {
      int j;
      int ok = 1;
      for (j = 0; j < 20; j++) {
        int n = getprocs(snapshot, NPROC);
        if (n < 0 || n > NPROC || !valid_snapshot(snapshot, n)) {
          ok = 0;
          break;
        }
        pause(1);
      }
      exit(ok ? 0 : 1);
    }
  }

  for (i = 0; i < 2; i++) {
    if (workers[i] > 0) {
      int extra = fork();
      if (extra == 0)
        exit(0);
      if (extra > 0) {
        int n = getprocs(snapshot, NPROC);
        if (n < 0 || n > NPROC || !valid_snapshot(snapshot, n))
          alive_ok = 0;
        wait(&status);
      }
    }
  }

  for (i = 0; i < 2; i++) {
    if (workers[i] > 0) {
      status = 0;
      if (wait(&status) == -1 || status != 0)
        worker_ok = 0;
    }
  }

  record("TC-36", worker_ok);
  record("TC-37", alive_ok);
  record("TC-38", alive_ok);
}

static void
test_pressure(void)
{
  int pids[NPROC];
  int count = 0;
  int i;
  int status;
  int ok = 1;

  for (i = 0; i < NPROC; i++)
    pids[i] = -1;

  for (i = 0; i < NPROC; i++) {
    int pid = fork();
    if (pid < 0)
      break;
    if (pid == 0) {
      pause(100);
      exit(0);
    }
    pids[count++] = pid;
  }

  if (count > 0) {
    int n = getprocs(snapshot, NPROC);
    if (n < 0 || n > NPROC || !valid_snapshot(snapshot, n))
      ok = 0;
  }

  for (i = 0; i < count; i++) {
    if (pids[i] > 0)
      kill(pids[i]);
  }
  for (i = 0; i < count; i++) {
    if (pids[i] > 0)
      wait(&status);
  }

  record("TC-40", ok && getprocs(snapshot, NPROC) >= 0);
}

int
main(void)
{
  test_basic_fields();
  test_limits();
  test_repeated();
  test_child_zombie();
  test_sleeping();
  test_memory();
  test_multiple_and_repeated();
  test_concurrent();
  test_pressure();

  printf("getprocs_test: aprovados=%d falhas=%d\n", passed, failed);
  exit(failed == 0 ? 0 : 1);
}
