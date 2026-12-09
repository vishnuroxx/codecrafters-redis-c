#include "cache_clock.h"
#include <stdio.h>

bool hasExpired(TIME_BLOCK *block)
{
    struct timespec current_time;
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    if (block->type == INF)
    {
        return false;
    }
    else if (block->type == EX)
    {
        /* code */
        double delta = difftime_clock(&current_time, &block->init_time);
        if (delta >= block->expiry)
        {
            return true;
        }
        return false;
    }
    else if (block->type == PX)
    {
        /* code */
        double delta = difftime_clock(&current_time, &block->init_time);
        prtinf("The delta is: %f\n", delta);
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
    struct timespec init_time;
    clock_gettime(CLOCK_MONOTONIC, &init_time);
    return (TIME_BLOCK){type, init_time, exp};
}

double difftime_clock(struct timespec *time1, struct timespec *time2)
{
    return (time1->tv_sec + time1->tv_nsec * pow(10, -9)) - (time2->tv_sec + time2->tv_nsec * pow(10, -9));
}