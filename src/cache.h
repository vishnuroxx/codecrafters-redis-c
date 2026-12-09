#ifndef cache_h
#define cache_h
#include <stdbool.h>
int hash(char *);
char *cache_get(char *key);
char *cache_set(char *key, char *val);

typedef struct
{
    bool is_occupied;
    char *tag;
    char *val;
} CacheBlock;

#endif