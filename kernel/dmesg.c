#include <stdarg.h>

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "proc.h"

struct spinlock dmesg_lock;
char dmesg_buf[DMESG_SIZE];
uint write_idx = 0;
uint log_mask = 0;

void dmesginit(void) {
  initlock(&dmesg_lock, "dmesg");
}

static void dmesg_putc(int c) {
  dmesg_buf[write_idx % DMESG_SIZE] = c;
  write_idx++;
}

static char digits[] = "0123456789abcdef";
static void dmesg_printint(int xx, int base, int sign) {
  char buf[20];
  int i;
  unsigned long long x;

  if(sign && (sign = (xx < 0)))
    x = -xx;
  else
    x = xx;

  i = 0;
  do {
    buf[i++] = digits[x % base];
  } while((x /= base) != 0);

  if(sign)
    buf[i++] = '-';

  while(--i >= 0)
    dmesg_putc(buf[i]);
}

static void dmesg_printptr(uint64 x) {
  int i;
  dmesg_putc('0');
  dmesg_putc('x');
  for (i = 0; i < (sizeof(uint64) * 2); i++, x <<= 4)
    dmesg_putc(digits[x >> (sizeof(uint64) * 8 - 4)]);
}

void pr_msg(const char *fmt, ...) {
  va_list ap;
  int i, cx, c0, c1, c2;
  char *s;

  acquire(&dmesg_lock);

  acquire(&tickslock);
  uint t = ticks;
  release(&tickslock);

  dmesg_putc('[');
  dmesg_printint(t, 10, 0);
  dmesg_putc(']');
  dmesg_putc(' ');

  va_start(ap, fmt);
  for(i = 0; (cx = fmt[i] & 0xff) != 0; i++){
    if(cx != '%'){
      dmesg_putc(cx);
      continue;
    }
    i++;
    c0 = fmt[i+0] & 0xff;
    c1 = c2 = 0;
    if(c0) c1 = fmt[i+1] & 0xff;
    if(c1) c2 = fmt[i+2] & 0xff;
    
    if(c0 == 'd'){
      dmesg_printint(va_arg(ap, int), 10, 1);
    } else if(c0 == 'l' && c1 == 'd'){
      dmesg_printint(va_arg(ap, uint64), 10, 1);
      i += 1;
    } else if(c0 == 'l' && c1 == 'l' && c2 == 'd'){
      dmesg_printint(va_arg(ap, uint64), 10, 1);
      i += 2;
    } else if(c0 == 'u'){
      dmesg_printint(va_arg(ap, uint32), 10, 0);
    } else if(c0 == 'l' && c1 == 'u'){
      dmesg_printint(va_arg(ap, uint64), 10, 0);
      i += 1;
    } else if(c0 == 'l' && c1 == 'l' && c2 == 'u'){
      dmesg_printint(va_arg(ap, uint64), 10, 0);
      i += 2;
    } else if(c0 == 'x'){
      dmesg_printint(va_arg(ap, uint32), 16, 0);
    } else if(c0 == 'l' && c1 == 'x'){
      dmesg_printint(va_arg(ap, uint64), 16, 0);
      i += 1;
    } else if(c0 == 'l' && c1 == 'l' && c2 == 'x'){
      dmesg_printint(va_arg(ap, uint64), 16, 0);
      i += 2;
    } else if(c0 == 'p'){
      dmesg_printptr(va_arg(ap, uint64));
    } else if(c0 == 'c'){
      dmesg_putc(va_arg(ap, uint));
    } else if(c0 == 's'){
      if((s = va_arg(ap, char*)) == 0)
        s = "(null)";
      for(; *s; s++)
        dmesg_putc(*s);
    } else if(c0 == '%'){
      dmesg_putc('%');
    } else if(c0 == 0){
      break;
    } else {
      dmesg_putc('%');
      dmesg_putc(c0);
    }
  }
  va_end(ap);
  
  dmesg_putc('\n');
  release(&dmesg_lock);
}

int dmesg_copyout(uint64 dst, int n) {
  acquire(&dmesg_lock);
  uint start = 0;
  uint len = write_idx;

  if (len > DMESG_SIZE) {
    len = DMESG_SIZE;
    start = write_idx % DMESG_SIZE;

    for (uint i = 0; i < len; i++) {
      if (dmesg_buf[(start + i) % DMESG_SIZE] == '\n') {
        start = (start + i + 1) % DMESG_SIZE;
        len -= (i + 1);
        break;
      }
    }
  }

  if (len >= n) len = n - 1;

  uint chunk1 = len;
  if (start + len > DMESG_SIZE) chunk1 = DMESG_SIZE - start;

  struct proc *p = myproc();
  if (copyout(p->pagetable, dst, &dmesg_buf[start], chunk1) < 0) {
    release(&dmesg_lock);
    return -1;
  }

  if (chunk1 < len) {
    uint chunk2 = len - chunk1;
    if (copyout(p->pagetable, dst + chunk1, &dmesg_buf[0], chunk2) < 0) {
      release(&dmesg_lock);
      return -1;
    }
  }

  char null_char = '\0';
  copyout(p->pagetable, dst + len, &null_char, 1);

  release(&dmesg_lock);
  return len;
}
