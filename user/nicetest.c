#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static struct pinfo buf[64];
static int failures = 0;
static int checks = 0;

static int
find_proc(int pid, struct pinfo *out)
{
  int n = getprocs(buf, 64);
  for (int i = 0; i < n; i++) {
    if (buf[i].pid == pid) {
      *out = buf[i];
      return 0;
    }
  }
  return -1;
}

static void
check(char *what, int got, int expect)
{
  checks++;
  if (got == expect) {
    printf("  [PASS] %s = %d\n", what, got);
  } else {
    failures++;
    printf("  [FAIL] %s = %d (expected %d)\n", what, got, expect);
  }
}

int
main(int argc, char *argv[])
{
  struct pinfo info;
  int me = getpid();

  printf("=== Phase 3 setnice Test ===\n");

  printf("\n--- 1. Return values ---\n");
  check("setnice(0, 5)     (valid)", setnice(0, 5), 0);
  check("setnice(0, 20)    (nice too high)", setnice(0, 20), -1);
  check("setnice(0, -21)   (nice too low)", setnice(0, -21), -1);
  check("setnice(9999, 0)  (no such pid)", setnice(9999, 0), -1);
  check("setnice(-1, 0)    (negative pid)", setnice(-1, 0), -1);

  printf("\n--- 2. nice -> weight (read back with getprocs) ---\n");
  int nices[]   = { -20, -5,   0,    5,   10, 19 };
  int weights[] = { 88761, 3121, 1024, 335, 110, 15 };
  for (int i = 0; i < 6; i++) {
    setnice(0, nices[i]);
    if (find_proc(me, &info) < 0) {
      printf("  [FAIL] own pid not found in getprocs\n");
      failures++;
      checks++;
      continue;
    }
    printf("  nice %d:\n", nices[i]);
    check("    nice  ", info.nice, nices[i]);
    check("    weight", info.weight, weights[i]);
  }

  printf("\n--- 3. Failed call leaves values unchanged ---\n");
  setnice(0, 0);
  setnice(0, 99);
  find_proc(me, &info);
  check("nice after failed setnice(0, 99)", info.nice, 0);
  check("weight after failed setnice(0, 99)", info.weight, 1024);

  printf("\n--- 4. setnice on another process (child) ---\n");
  int child = fork();
  if (child == 0) {
    pause(200);
    exit(0);
  }
  check("setnice(child, 10)", setnice(child, 10), 0);
  if (find_proc(child, &info) == 0) {
    check("child nice  ", info.nice, 10);
    check("child weight", info.weight, 110);
  } else {
    printf("  [FAIL] child not found in getprocs\n");
    failures++;
    checks++;
  }
  kill(child);
  wait(0);

  setnice(0, 0);

  printf("\n=== %d checks, %d failed: %s ===\n", checks, failures,
         failures == 0 ? "ALL PASSED" : "SOME FAILED");
  exit(failures == 0 ? 0 : 1);
}