#include "types.h"
#include "param.h"
#include "riscv.h"
#include "memlayout.h"
#include "spinlock.h"
#include "defs.h"

#define RtcReg(reg) (*(volatile uint32 *)(RTC_BASE + (reg)))


struct spinlock rtc_lock;

void rtcinit() {
  initlock(&rtc_lock, "rtc");
}

uint64 get_rtc_time() {

    acquire(&rtc_lock);
    uint32 low = RtcReg(RTC_TIME_LOW);
    uint32 high = RtcReg(RTC_TIME_HIGH);
    release(&rtc_lock);

    uint64 time = ((uint64)high << 32) | low;

    return time;
}