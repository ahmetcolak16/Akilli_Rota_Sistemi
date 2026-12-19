#ifndef OOM_HOOK_H
#define OOM_HOOK_H
#include <stdlib.h>
void* test_malloc(size_t sz);
void* test_calloc(size_t nmemb, size_t sz);
void* test_realloc(void* ptr, size_t sz);
#define malloc(s) test_malloc(s)
#define calloc(n, s) test_calloc(n, s)
#define realloc(p, s) test_realloc(p, s)
#endif
