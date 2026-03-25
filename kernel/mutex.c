#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "riscv.h" 
#include "defs.h"
#include "mutex.h"

int mutexalloc(struct file **f) {
  struct mutex *m;

  *f = filealloc();
  if (*f == 0) return -1;

  m = (struct mutex*)kalloc();
  if (m == 0) {
    fileclose(*f);
    return -1;
  }

  initsleeplock(&m->lock, "mutex");
  (*f)->type = FD_MUTEX;
  (*f)->readable = 0;
  (*f)->writable = 0;
  (*f)->m = m;

  printf("DEBUG: allocated mutex at %p\n", m);

  return 0;
}

void mutexclose(struct file *f) {
  printf("DEBUG: mutexclose %p\n", f->m);
  kfree((void*)f->m);
}