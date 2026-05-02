#include "kernel/types.h"
#include "user/user.h"

int main(int argc, char *argv[]) {
  if (argc < 2) {
    printf("Usage: logctl <mask>\n");
    printf("1=SYSCALL, 2=INTR, 4=PROC, 8=EXEC, 15=ALL, 0=OFF\n");
    exit(1);
  }
  
  int mask = atoi(argv[1]);
  logctl(mask);
  printf("Log mask set to %d\n", mask);
  exit(0);
}