#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"
#include "kernel/riscv.h"

// Memory allocator by Kernighan and Ritchie,
// The C programming Language, 2nd ed.  Section 8.7.

/*
typedef long Align;

union header {
  struct {
    union header *ptr;
    uint size;
  } s;
  Align x;
};

typedef union header Header;

static Header base;
static Header *freep;

void
free(void *ap)
{
  Header *bp, *p;

  bp = (Header *)ap - 1;
  for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr)
    if (p >= p->s.ptr && (bp > p || bp < p->s.ptr))
      break;
  if (bp + bp->s.size == p->s.ptr) {
    bp->s.size += p->s.ptr->s.size;
    bp->s.ptr = p->s.ptr->s.ptr;
  } else
    bp->s.ptr = p->s.ptr;
  if (p + p->s.size == bp) {
    p->s.size += bp->s.size;
    p->s.ptr = bp->s.ptr;
  } else
    p->s.ptr = bp;
  freep = p;
}

static Header *
morecore(uint nu)
{
  char *p;
  Header *hp;

  if (nu < 4096)
    nu = 4096;
  p = sbrk(nu * sizeof(Header));
  if (p == SBRK_ERROR)
    return 0;
  hp = (Header *)p;
  hp->s.size = nu;
  free((void *)(hp + 1));
  return freep;
}

void *
malloc(uint nbytes)
{
  Header *p, *prevp;
  uint nunits;

  nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;
  if ((prevp = freep) == 0) {
    base.s.ptr = freep = prevp = &base;
    base.s.size = 0;
  }
  for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
    if (p->s.size >= nunits) {
      if (p->s.size == nunits)
        prevp->s.ptr = p->s.ptr;
      else {
        p->s.size -= nunits;
        p += p->s.size;
        p->s.size = nunits;
      }
      freep = prevp;
      return (void *)(p + 1);
    }
    if (p == freep)
      if ((p = morecore(nunits)) == 0)
        return 0;
  }
}

*/


typedef long Align;
typedef union header Header;

union header {
  struct {
    Header *next;
    uint size;
    uint requested;
  } s;
  Align x;
};

#define N_BINS 9

static Header *bins[N_BINS];
static char *heap_start;
static char *heap_end;

static int
get_bin(uint size)
{
  uint limit = 32;
  int i = 0;

  while (size > limit && i < N_BINS - 1) {
    limit <<= 1;
    i++;
  }

  return i;
}

static void
insert_free(Header *block)
{
  int i = get_bin(block->s.size);

  block->s.requested = 0;
  block->s.next = bins[i];
  bins[i] = block;
}

static int
remove_free(Header *block)
{
  int i = get_bin(block->s.size);
  Header *prev = 0;
  Header *cur = bins[i];

  while (cur != 0 && cur != block) {
    prev = cur;
    cur = cur->s.next;
  }

  if (cur == 0)
    return 0;

  if (prev == 0)
    bins[i] = cur->s.next;
  else
    prev->s.next = cur->s.next;

  cur->s.next = 0;
  return 1;
}


static Header *
morecore(uint need)
{
  uint size = (need + PGSIZE - 1) & ~(PGSIZE - 1);
  char *p = sbrk((int)size);
  Header *block;

  if (p == SBRK_ERROR)
    return 0;

  block = (Header *)p;
  block->s.size = size;
  block->s.requested = 0;
  block->s.next = 0;

  if (heap_start == 0)
    heap_start = p;

  heap_end = p + size;

  return block;
}

void *
malloc(uint nbytes)
{
  if (nbytes == 0)
    return 0;

  uint need;
  uint min_block = sizeof(Header) + sizeof(Align);
  uint old_size;
  int i;
  Header *block = 0;
  Header *prev;
  Header *cur;
  Header *rest;

  need = (nbytes + sizeof(Header) + sizeof(Align) - 1) & ~(sizeof(Align) - 1);


  for (i = get_bin(need); i < N_BINS; i++) {
    prev = 0;
    cur = bins[i];

    while (cur != 0) {
      if (cur->s.size >= need) {
        if (prev == 0)
          bins[i] = cur->s.next;
        else
          prev->s.next = cur->s.next;

        cur->s.next = 0;
        block = cur;
        break;
      }

      prev = cur;
      cur = cur->s.next;
    }

    if (block != 0)
      break;
  }


  if (block == 0) {
    block = morecore(need);

    if (block == 0)
      return 0;
  }

  old_size = block->s.size;


  if (old_size - need >= min_block) {
    rest = (Header *)((char *)block + need);

    block->s.size = need;

    rest->s.size = old_size - need;
    rest->s.requested = 0;
    rest->s.next = 0;

    insert_free(rest);
  }

  block->s.requested = nbytes;

  return (void *)(block + 1);
}

void
free(void *ap)
{
  if (ap == 0 || heap_start == 0)
    return;

  Header *block = (Header *)ap - 1;
  Header *cur = (Header *)heap_start;
  Header *prev = 0;
  Header *next;

  while ((char *)cur < heap_end && cur != block) {
    prev = cur;
    cur = (Header *)((char *)cur + cur->s.size);
  }

  if (cur != block)
    return;

  if (block->s.requested == 0)
    return;

  block->s.requested = 0;

  // Right merge
  next = (Header *)((char *)block + block->s.size);

  if ((char *)next < heap_end && next->s.requested == 0) {
    if (remove_free(next))
      block->s.size += next->s.size;
  }

  // Left merge
  if (prev != 0 && prev->s.requested == 0) {
    if (remove_free(prev)) {
      prev->s.size += block->s.size;
      block = prev;
    }
  }

  // Release pages
  if ((char *)block + block->s.size == heap_end) {
    uint old_size = block->s.size;
    uint min_size = sizeof(Header) + sizeof(Align);
    uint release;

    if (old_size % PGSIZE == 0)
      release = old_size;
    else
      release = ((old_size - min_size) / PGSIZE) * PGSIZE;

    if (release > 0) {
      char *old_end = sbrk(-(int)release);

      if (old_end != SBRK_ERROR) {
        heap_end = old_end - release;

        if (release == old_size) {
          if ((char *)block == heap_start)
            heap_start = heap_end = 0;

          return;
        }

        block->s.size -= release;
      }
    }
  }

  insert_free(block);
}
