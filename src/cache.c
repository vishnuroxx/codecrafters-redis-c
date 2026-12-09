#include "cache.h"
#include "cache_clock.h"
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

const int N = 100;
static char *cache_mem[100] = {};
static CacheBlock cache_mem_2[100] = {};

int hash(char *str)
{
    char *curr = str;
    int g = 37;
    unsigned long hash = 0;
    while (*curr != '\0')
    {
        hash = hash * g + (int)*curr;
        curr++;
    }
    return (int)(hash % N);
}

char *cache_get(char *key)
{
    int index = hash(key);
    CacheBlock *block = &cache_mem_2[index];
    printf("Checking block: %s\n", block->val);
    printf("BLOCK EXPIRY: %d\n", hasExpired(&(block->exp_block)));
    if (!(block->is_occupied) || hasExpired(&(block->exp_block)))
    {
        if (hasExpired(&(block->exp_block)) && block->is_occupied)
        {
            block->is_occupied = false;
        }
        return "$-1\r\n";
    }
    char *value = block->val;
    return value;
}
char *cache_set(char *key, char *val)
{
    int index = hash(key);
    CacheBlock *block = &cache_mem_2[index];

    block->is_occupied = true;
    block->tag = key;
    block->val = val;
    block->exp_block = createTimeBlock(INF, -1);
    return "+OK\r\n";
}

char *cache_set_with_expiry(char *key, char *val, char *exp_command, char *exp_val)
{
    int index = hash(key);
    CacheBlock *block = &cache_mem_2[index];

    block->is_occupied = true;
    block->tag = key;
    block->val = val;

    char *end_ptr;
    double expiry_time = strtod(exp_val, &end_ptr);
    if (end_ptr == exp_val)
    {
        return ""; // invalid string
    }

    if (strcasecmp(exp_command, "PX") == 0)
    {
        block->exp_block = createTimeBlock(PX, expiry_time);
    }
    else if (strcasecmp(exp_command, "EX") == 0)
    {
        block->exp_block = createTimeBlock(EX, expiry_time);
    }

    return "+OK\r\n";
}