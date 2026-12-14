#include "commandHandlers.h"
#include "cache.h"
#include <string.h>
#include <stdio.h>

char *handleGet(char **command_array, int len)
{
    return cache_get(command_array[1]);
}

char *handleSet(char **command_array, int len)
{
    if (len == 3)
    {
        return cache_set(command_array[1], command_array[2]);
    }
    else if (len == 5)
    {
        return cache_set_with_expiry(command_array[1], command_array[2], command_array[3], command_array[4]);
    }
    else
    {
        return strdup("-ERR INVALID FORMAT\r\n");
    }
}