#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define MAX_PROCS 64

static char *states[] = {
  [0] "UNUSED",
  [1] "USED",
  [2] "SLEEPING",
  [3] "RUNNABLE",
  [4] "RUNNING",
  [5] "ZOMBIE"
};

int
main(int argc, char *argv[])
{
  struct pinfo procs[MAX_PROCS];
  int n = getprocs(procs, MAX_PROCS);

  if (n < 0) {
    fprintf(2, "ps: getprocs failed\n");
    exit(1);
  }

  printf("PID\tPPID\tSTATE\t\tQ\tWAIT\tBURST\tCONF\tSIZE\tNAME\n");
  for (int i = 0; i < n; i++) {
    char *state_str = "UNKNOWN";
    if (procs[i].state >= 0 && procs[i].state <= 5) {
      state_str = states[procs[i].state];
    }
    printf("%d\t%d\t%s\t%d\t%d\t%d\t%d\t%ld\t%s\n",
           procs[i].pid,
           procs[i].ppid,
           state_str,
           procs[i].queue,
           procs[i].wait_time,
           procs[i].burst_time,
           procs[i].confidence,
           procs[i].sz,
           procs[i].name);
  }

  exit(0);
}
