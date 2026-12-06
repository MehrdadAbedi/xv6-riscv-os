#include "kernel/types.h"
#include "user/user.h"

int main() {
  printf("setnice(0, 5)    = %d (expect 0)\n",  setnice(0, 5));
  printf("setnice(0, 25)   = %d (expect -1)\n", setnice(0, 25));
  printf("setnice(9999, 0) = %d (expect -1)\n", setnice(9999, 0));
  exit(0);
}
