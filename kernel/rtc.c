#include "types.h"
#include "riscv.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "fs.h"
#include "file.h"
#include "memlayout.h"
#include "defs.h"

static struct spinlock rtc_lock;

static int
rtcread(int user_dst, uint64 dst, int n, int minor)
{
  if (n != sizeof(uint64))
    return -1;

  // Reading LOW latches HIGH for all harts.
  acquire(&rtc_lock);
  uint32 low = *(volatile uint32 *)RTC_LOW;
  uint32 high = *(volatile uint32 *)RTC_HIGH;
  release(&rtc_lock);

  uint64 ns = ((uint64)high << 32) | low;
  if (either_copyout(user_dst, dst, &ns, sizeof(ns)) < 0)
    return -1;
  return sizeof(ns);
}

static int
rtcwrite(int user_src, uint64 src, int n, int minor)
{
  return -1;
}

void
rtcinit(void)
{
  initlock(&rtc_lock, "rtc");
  devsw[RTCDEV].read = rtcread;
  devsw[RTCDEV].write = rtcwrite;
}
