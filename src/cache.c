#include "cache.h"
#include "cache_clock.h"
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "respEncoder.h"

static CacheBlock cache_mem_2[100] = {};
const int N = 100;

/**
 * Calculates the hash-code of a String using Polynomial-String Hashing Algorithm
 */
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

/**
 * Returns the value store at particular key in Cache. Returns null string otherwise.
 */
char *cache_get(char *key)
{
    int index = hash(key);
    CacheBlock *block = &cache_mem_2[index];
    if (!(block->is_occupied) || hasExpired(&(block->exp_block)))
    {
        if (hasExpired(&(block->exp_block)) && block->is_occupied)
        {
            block->is_occupied = false;
        }
        return strdup("$-1\r\n");
    }

    bool isMatchingTag = checkTag(key, block->tag);
    if (!isMatchingTag)
    {
        return strdup("$-1\r\n");
    }

    return encode_string(block->val);
}

/**
 * Compares the key to tag.
 */
bool checkTag(char *key, char *tag)
{
    return strcmp(key, tag) == 0;
}

/**
 * Stores a value at particular key in Cache. Assumes LRU -> Overrides any value already existing.
 * Applies LRU -> Overrides any value already existing.
 */
char *cache_set(char *key, char *val)
{
    int index = hash(key);
    CacheBlock *block = &cache_mem_2[index];
    free(block->tag);
    free(block->val);

    block->is_occupied = true;
    block->tag = strdup(key);
    block->val = strdup(val);
    block->exp_block = createTimeBlock(INF, -1);
    return strdup("+OK\r\n");
}

/**
 * Stores a value at particular key with Expiry in Cache.
 * Applies LRU -> Overrides any value already existing.
 */
char *cache_set_with_expiry(char *key, char *val, char *exp_command, char *exp_val)
{
    int index = hash(key);
    CacheBlock *block = &cache_mem_2[index];
    char *end_ptr;
    double expiry_time = strtod(exp_val, &end_ptr); // Assumes Value is Valid
    if (end_ptr == exp_val)
    {
        return strdup("-ERR\r\n"); // invalid string
    }

    if (strcasecmp(exp_command, "PX") == 0)
    {
        block->exp_block = createTimeBlock(PX, expiry_time);
    }
    else if (strcasecmp(exp_command, "EX") == 0)
    {
        block->exp_block = createTimeBlock(EX, expiry_time);
    }
    else
    {
        return strdup("-ERR Invalid Extension (Use PX or EX)\r\n"); // invalid string
    }

    free(block->tag);
    free(block->val);

    block->is_occupied = true;
    block->tag = strdup(key);
    block->val = strdup(val);

    return strdup("+OK\r\n");
}