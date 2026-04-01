#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

struct spinlock lock;
uint32 seed = 1234567890;
uint64 nullstat_bytes = 0;

uint8 rand() {
  seed = seed * 1103515245 + 12345;
  return (uint8)((seed/65536) % 256);
}

int pseudoread(int minor, int user_dst, uint64 dst, int n) {
  if (n <= 0) return 0;

  switch (minor) {
    // null
    case 0: 
      return 0;
    
    // zero
    case 1:
      char zero = 0;
      for (int i = 0; i < n; i++) {
        if (either_copyout(user_dst, dst + i, &zero, 1) == -1)
          return i;
      }
      return n;

    // urandom
    case 2:
      acquire(&lock);
      for (int i = 0; i < n; i++) {
        uint8 r = rand();
        if (either_copyout(user_dst, dst + i, &r, 1) == -1) {
          release(&lock);
          return i;
        }
      }
      release(&lock);
      return n;

    // nullstat
    case 3:
      if (n != sizeof(uint64)) return -1;
      acquire(&lock);
      if (either_copyout(user_dst, dst, &nullstat_bytes, sizeof(uint64)) == -1) {
        release(&lock);
        return -1;
      }
      release(&lock);
      return sizeof(uint64);

    default:
      return -1;
  }
}

int pseudowrite(int minor, int user_src, uint64 src, int n) {
  switch (minor) {
    // null
    case 0:
      return n;

    // zero
    case 1:
      return -1;

    // urandom
    case 2:
      if (n != sizeof(uint32)) return -1;
      acquire(&lock);
      if (either_copyin(&seed, user_src, src, sizeof(uint32)) == -1) {
        release(&lock);
        return -1;
      }
      release(&lock);
      return n;

    // nullstat
    case 3:
      acquire(&lock);
      nullstat_bytes += n;
      release(&lock);
      return n;

    default:
      return -1;
  }
}

void pseudoinit() {
  initlock(&lock, "pseudodriver");
  devsw[PSEUDO].read = pseudoread;
  devsw[PSEUDO].write = pseudowrite;
}
