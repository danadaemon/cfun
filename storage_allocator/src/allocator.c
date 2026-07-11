// Define POSIX and BSD extensions so unistd.h exposes legacy sbrk() in C99 mode
#define _DEFAULT_SOURCE
#define _BSD_SOURCE

#include "allocator.h"
#include <unistd.h>

#define NALLOC 1024 /* Minimum units to request from OS */

// K&R Header definition for alignment
typedef long Align;
union header {
  struct {
    union header *ptr; /* Next block if on free list */
    unsigned size;     /* Size of this block in header units */
  } s;
  Align x; /* Forces alignment of blocks */
};
typedef union header Header;

static Header base;          /* Empty list to get started */
static Header *freep = NULL; /* Start of free list */

static Header *morecore(unsigned nu);

// --- 8.7 (Modified malloc) ---
void *kr_malloc(unsigned nbytes) {
  Header *p, *prevp;
  unsigned nunits;

  // --- EXERCISE 8.7: Sanity checks ---
  // 1. Refuse zero-byte allocations
  // 2. Refuse absurd sizes (e.g., greater than ~500MB to prevent overflow or
  // system thrashing)
  if (nbytes == 0 || nbytes > 500000000) {
    return NULL;
  }

  // Calculate how many Header units we need (plus 1 for the metadata header
  // itself)
  nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;

  // If no free list exists yet, initialize it
  if ((prevp = freep) == NULL) {
    base.s.ptr = freep = prevp = &base;
    base.s.size = 0;
  }

  // Circular linked-list traversal loop
  for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
    if (p->s.size >= nunits) {   /* Big enough */
      if (p->s.size == nunits) { /* Exact fit */
        prevp->s.ptr = p->s.ptr;
      } else { /* Allocate tail end of the block */
        p->s.size -= nunits;
        p += p->s.size;
        p->s.size = nunits;
      }
      freep = prevp;
      return (void *)(p +
                      1); /* Return pointer to user memory (just past header) */
    }

    // Wrapped around back to the start of the list; ask OS for more memory
    if (p == freep) {
      if ((p = morecore(nunits)) == NULL) {
        return NULL; /* Out of memory */
      }
    }
  }
}

/* morecore: Ask kernel for more memory using sbrk */
static Header *morecore(unsigned nu) {
  char *cp;
  Header *up;

  if (nu < NALLOC) {
    nu = NALLOC;
  }

  // sbrk(n) shifts the system break point, allocating n bytes
  cp = sbrk(nu * sizeof(Header));
  if (cp == (char *)-1) { /* No space at all from OS */
    return NULL;
  }

  up = (Header *)cp;
  up->s.size = nu;

  // Inject the brand-new OS chunk back into our free list
  kr_free((void *)(up + 1));
  return freep;
}

/* kr_free: Put block ap back into the free list */
void kr_free(void *ap) {
  Header *bp, *p;

  if (ap == NULL)
    return;

  bp = (Header *)ap - 1; /* Point back to the actual block header */

  // Look for the correct position in the sorted memory-address list to insert
  // bp
  for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
    // High/low edge cases where the free list wraps around physical memory
    // boundaries
    if (p >= p->s.ptr && (bp > p || bp < p->s.ptr)) {
      break;
    }
  }

  // Join to upper neighbor if they are contiguous
  if (bp + bp->s.size == p->s.ptr) {
    bp->s.size += p->s.ptr->s.size;
    bp->s.ptr = p->s.ptr->s.ptr;
  } else {
    bp->s.ptr = p->s.ptr;
  }

  // Join to lower neighbor if they are contiguous
  if (p + p->s.size == bp) {
    p->s.size += bp->s.size;
    p->s.ptr = bp->s.ptr;
  } else {
    p->s.ptr = bp;
  }

  freep = p;
}

// --- 8.6 (calloc) ---
void *kr_calloc(unsigned n, unsigned size) {
  unsigned total_bytes = n * size;

  // Check for integer overflow before allocating
  if (n != 0 && total_bytes / n != size) {
    return NULL;
  }

  void *p = kr_malloc(total_bytes);
  if (p != NULL) {
    char *ptr = (char *)p;
    for (unsigned i = 0; i < total_bytes; i++) {
      ptr[i] = 0;
    }
  }
  return p;
}

// --- 8.8 (bfree implementation) ---
void kr_bfree(void *p, unsigned n) {
  // Sanity check: ensure pointer is non-null and block size holds at least a
  // Header
  if (p == NULL || n < sizeof(Header)) {
    return;
  }

  Header *hp = (Header *)p;
  hp->s.size = n / sizeof(Header);

  // Because kr_free accepts the pointer *past* the header,
  // passing hp + 1 perfectly tricks free into mapping it into the pool.
  kr_free((void *)(hp + 1));
}
