#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

char buf[8192];

int main(void) {
  int n = dmesg(buf, sizeof(buf));
  if (n > 0) {
    write(1, buf, n);
  } else if (n < 0) {
    printf("dmesg: error reading log\n");
  }
  exit(0);
}