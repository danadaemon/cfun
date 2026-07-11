#include "allocator.h"
#include <stdio.h>

int main(void) {
  printf("mallloc (Sanity check):\n");
  void *p1 = kr_malloc(0);
  printf("kr_malloc(0) returned: %p (Expected: NULL)\n\n", p1);

  printf("(calloc):\n");
  int *arr = (int *)kr_calloc(5, sizeof(int));
  if (arr != NULL) {
    printf("Array values: %d, %d, %d\n", arr[0], arr[1],
           arr[2]); // Should be 0, 0, 0
    kr_free(arr);
  }

  return 0;
}
