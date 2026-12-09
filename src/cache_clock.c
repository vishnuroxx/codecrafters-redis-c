#include "cache_clock.h"
#include <stdio.h>

bool hasExpired(TIME_BLOCK *block)
{
    time_t current_time = time(NULL);
    if (block->type == INF)
    {
        return false;
    }
    else if (block->type == EX)
    {
        /* code */
        double delta = difftime(current_time, block->init_time);
        if (delta >= block->expiry)
        {
            return true;
        }
        return false;
    }
    else if (block->type == PX)
    {
        /* code */
        double delta = difftime(current_time, block->init_time);
        printf("DELTA = %f\n", delta);
        printf("EXPIRY = %f\n", block->expiry * pow(10, -3));
        if (delta >= block->expiry * pow(10, -3)) // converts delta from ms to s before checking expiry
        {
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
    time_t init_time = time(NULL);
    return (TIME_BLOCK){type, init_time, exp};
}