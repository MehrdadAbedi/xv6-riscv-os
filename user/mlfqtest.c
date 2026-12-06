#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static struct pinfo buf[64];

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
get_my_queue(void)
{
  int me = getpid();
  int n = getprocs(buf, 64);
  for (int i = 0; i < n; i++) {
    if (buf[i].pid == me)
      return buf[i].queue;
  }
  return -1;
}

void
cpu_work(int iterations)
{
  uint64 sink = 0;
  for (int i = 0; i < iterations; i++) {
    sink += i;
  }
  asm volatile("" : "+r"(sink));
}

int
main(int argc, char *argv[])
{
  printf("=== Phase 2 MLFQ Test ===\n");

  int p_hog = fork();
  if (p_hog == 0) {
    pause(10);
    int start = uptime();
    while (uptime() - start < 820) {
      cpu_work(50000);
    }
    exit(0);
  }

  int p_short = fork();
  if (p_short == 0) {
    setburst(0, 2, 90);
    pause(12);
    uint64 q2_iters = 0;
    int start = uptime();
    while (uptime() - start < 1050) {
      cpu_work(50000);
      if (get_my_queue() == 2) {
        q2_iters++;
      }
      if (uptime() - start >= 860 && uptime() - start <= 875) {
        pause(25);
      }
    }
    printf("[Child SHORT burst=2, conf=90] Q2 work units = %ld | Final Q = %d\n",
           q2_iters, get_my_queue());
    exit(0);
  }

  int p_long = fork();
  if (p_long == 0) {
    setburst(0, 15, 90);
    pause(12);
    uint64 q2_iters = 0;
    int start = uptime();
    while (uptime() - start < 1050) {
      cpu_work(50000);
      if (get_my_queue() == 2) {
        q2_iters++;
      }
      if (uptime() - start >= 860 && uptime() - start <= 875) {
        pause(25);
      }
    }
    printf("[Child LONG  burst=15, conf=90] Q2 work units = %ld | Final Q = %d\n",
           q2_iters, get_my_queue());
    exit(0);
  }

  printf("\n--- Snapshot A (Initial: sh in Q=1, new processes in Q=3) ---\n");
  run_ps();

  printf("\nWaiting ~850 ticks for Aging (Q=3 -> Q=2)...\n");
  pause(880);

  printf("\n--- Snapshot B (After Aging: children promoted to Q=2) ---\n");
  run_ps();

  wait(0);
  wait(0);
  wait(0);

  printf("\n=== MLFQ Test Completed ===\n");
  exit(0);
}
