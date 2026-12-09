#include "cache.h"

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
    if (!(block->is_occupied))
    {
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

    return "+OK\r\n";
}
