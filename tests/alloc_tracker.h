#ifndef ALLOC_TRACKER_H
#define ALLOC_TRACKER_H
#include <stdlib.h>
#include <stdint.h>

void tracker_reset(void);
uint64_t tracker_alloc_count(void);
uint64_t tracker_total_bytes(void);
uint64_t tracker_live_bytes(void);
uint64_t tracker_peak_live_bytes(void);

void* tracked_malloc(size_t sz);
void* tracked_calloc(size_t n, size_t sz);
void* tracked_realloc(void* p, size_t sz);
void  tracked_free(void* p);

#ifdef ENABLE_ALLOC_TRACKER
#define malloc(s)     tracked_malloc(s)
#define calloc(n, s)  tracked_calloc(n, s)
#define realloc(p, s) tracked_realloc(p, s)
#define free(p)       tracked_free(p)
#endif

#endif
