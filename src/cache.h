#ifndef cache_h
#define cache_h
#include "cache_clock.h"
#include <stdbool.h>
int hash(char *);
char *cache_get(char *key);
char *cache_set(char *key, char *val);
char *cache_set_with_expiry(char *var, char *val, char *exp_command, char *exp_val);

bool checkTag(char *key, char *tag);

typedef struct
{
    bool is_occupied;
    char *tag;
    char *val;
    TIME_BLOCK exp_block;
} CacheBlock;

#endif