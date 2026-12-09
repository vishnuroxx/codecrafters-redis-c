#include "commandHandlers.h"
#include "cache.h"
#include <stdio.h>

char *handleGet(char **command_array)
{
    return cache_get(command_array[1]);
}

char *handleSet(char **command_array)
{
    return cache_set(command_array[1], command_array[2]);
}