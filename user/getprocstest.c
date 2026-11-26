#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void
run_ps(void)
{
  int pid = fork();
  if (pid == 0) {
    char *argv[] = { "ps", 0 };
    exec("ps", argv);
    exit(1);
  }
  wait(0);
}

int
main(int argc, char *argv[])
{
  struct pinfo buf[64];

  printf("=== Test 1: Invalid arguments ===\n");
  printf("max = 0 -> %d (expected -1)\n", getprocs(buf, 0));
  printf("max = -5 -> %d (expected -1)\n", getprocs(buf, -5));
  printf("buf = 0 -> %d (expected -1)\n", getprocs(0, 10));

  printf("\n=== Test 2: max = 2 ===\n");
  int n = getprocs(buf, 2);
  printf("Returned count: %d (expected 2)\n", n);
  for (int i = 0; i < n; i++) {
    printf("  PID: %d, PPID: %d, NAME: %s\n", buf[i].pid, buf[i].ppid, buf[i].name);
  }

  printf("\n=== Test 3: Forking children ===\n");
  int c1 = fork();
  if (c1 == 0) {
    pause(20);
    exit(0);
  }

  int c2 = fork();
  if (c2 == 0) {
    pause(20);
    exit(0);
  }

  pause(2);
  printf("Parent PID: %d | Children: %d, %d\n", getpid(), c1, c2);
  run_ps();

  wait(0);
  wait(0);

  printf("\n=== Test 4: After children exit ===\n");
  run_ps();

  exit(0);
}
