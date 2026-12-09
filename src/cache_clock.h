#ifndef CACHE_CLOCK_H
#define CACHE_CLOCK_H
#include <time.h>
#include <stdbool.h>
#include <math.h>

typedef enum
{
    INF,
    PX,
    EX

} expiry;

typedef struct
{
    /* data */
    expiry type;
    time_t init_time;
    double expiry;
} TIME_BLOCK;

TIME_BLOCK createTimeBlock(expiry type, double exp);
bool hasExpired(TIME_BLOCK *block);
#endif