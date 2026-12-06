#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define NCHILD   3
#define DURATION 300     // ticks each child runs
#define TOL      100     // allowed error in CPU share: 100 tenths = 10 points

static struct pinfo buf[64];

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
worker(int nice, int wfd)
{
  volatile uint64 counter = 0;
  setnice(0, nice);
  int start = uptime();
  while (uptime() - start < DURATION)
    counter++;
  uint64 result = counter;
  write(wfd, &result, sizeof(result));
  exit(0);
}

int
main(int argc, char *argv[])
{
  int nices[NCHILD] = { 0, 5, 10 };
  int pids[NCHILD];
  int rfd[NCHILD];
  int weight[NCHILD];
  uint64 counter[NCHILD];
  struct pinfo info;

  printf("=== Phase 3 CFS Test ===\n");
  printf("%d CPU-bound children, nice = 0, 5, 10, each runs %d ticks\n",
         NCHILD, DURATION);
  printf("(best run with CPUS=1, otherwise every child gets its own CPU)\n");

  for (int i = 0; i < NCHILD; i++) {
    int p[2];
    if (pipe(p) < 0) {
      printf("pipe failed\n");
      exit(1);
    }
    int pid = fork();
    if (pid < 0) {
      printf("fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      close(p[0]);
      worker(nices[i], p[1]);
    }
    close(p[1]);
    pids[i] = pid;
    rfd[i] = p[0];
  }

  pause(DURATION / 2);
  printf("\n--- Snapshot (children mid-run) ---\n");
  printf("PID\tNICE\tWEIGHT\tVRUNTIME\n");
  for (int i = 0; i < NCHILD; i++) {
    weight[i] = 0;
    if (find_proc(pids[i], &info) == 0) {
      weight[i] = info.weight;
      printf("%d\t%d\t%d\t%ld\n", info.pid, info.nice, info.weight,
             (long)info.vruntime);
    } else {
      printf("%d\t(not found)\n", pids[i]);
    }
  }
  printf("Note: vruntime stays close between children (fair in VIRTUAL time),\n");
  printf("      so a heavier weight means more REAL CPU time.\n");

  uint64 sum = 0;
  long total_w = 0;
  for (int i = 0; i < NCHILD; i++) {
    counter[i] = 0;
    read(rfd[i], &counter[i], sizeof(counter[i]));
    close(rfd[i]);
    sum += counter[i];
    total_w += weight[i];
  }
  for (int i = 0; i < NCHILD; i++)
    wait(0);

  printf("\n--- Results ---\n");
  printf("NICE\tWEIGHT\tCOUNTER\t\tSHARE\tEXPECTED\n");
  int ok = (sum > 0 && total_w > 0);
  for (int i = 0; i < NCHILD && sum > 0 && total_w > 0; i++) {
    long meas = (long)(counter[i] * 1000 / sum);
    long expc = (long)weight[i] * 1000 / total_w;
    long diff = meas > expc ? meas - expc : expc - meas;
    if (diff > TOL)
      ok = 0;
    printf("%d\t%d\t%ld\t\t%ld.%ld%%\t%ld.%ld%%\n", nices[i], weight[i],
           (long)counter[i], meas / 10, meas % 10, expc / 10, expc % 10);
  }

  if (sum > 0 && counter[2] > 0)
    printf("\nnice 0 did %ld.%ldx the work of nice 5 and %ld.%ldx of nice 10\n",
           (long)(counter[0] * 10 / counter[1]) / 10,
           (long)(counter[0] * 10 / counter[1]) % 10,
           (long)(counter[0] * 10 / counter[2]) / 10,
           (long)(counter[0] * 10 / counter[2]) % 10);
  printf("(ideal from weights: about 3.0x and 9.3x)\n");

  if (ok)
    printf("\nRESULT: PASS (CPU shares follow the weights within 10 points)\n");
  else
    printf("\nRESULT: FAIL (shares do not follow weights; expected under RR)\n");

  printf("\n=== CFS Test Completed ===\n");
  exit(0);
}