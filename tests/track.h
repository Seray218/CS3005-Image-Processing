#include <stdlib.h>
void *tracked_alloc(size_t count, size_t size);
void tracked_free(void *p);
#define malloc(n) tracked_alloc(1, (n))
#define calloc(n,s) tracked_alloc((n),(s))
#define free(p) tracked_free(p)
