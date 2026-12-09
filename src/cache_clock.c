#include "cache_clock.h"
#include <stdio.h>

bool hasExpired(TIME_BLOCK *block)
{
    clock_t current_time = clock();
    if (block->type == INF)
    {
        return false;
    }
    else if (block->type == EX)
    {
        /* code */
        double delta = difftime_clock(current_time, block->init_time);
        if (delta >= block->expiry)
        {
            return true;
        }
        return false;
    }
    else if (block->type == PX)
    {
        /* code */
        double delta = difftime_clock(current_time, block->init_time);
        printf("DELTA = %f\n", delta);
        printf("EXPIRY = %f\n", block->expiry * pow(10, -3));
        if (delta >= block->expiry * pow(10, -3)) // converts delta from ms to s before checking expiry
        {
            printf("EXPIRED\n");
            return true;
        }
        return false;
    }
    else
    {
        return true;
    }
}

TIME_BLOCK createTimeBlock(expiry type, double exp)
{
    clock_t init_time = clock();
    return (TIME_BLOCK){type, init_time, exp};
}

double difftime_clock(clock_t time1, clock_t time2)
{
    return (double)(time1 - time2) / CLOCKS_PER_SEC;
}