#ifndef GLOBAL_H
#define GLOBAL_H
#include "dynamic_array.h"
typedef struct
{
    int size;
    char **inst;
} Command;

typedef char *Response;

DEFINE_ARRAY_TYPE(Command);
DEFINE_ARRAY_TYPE(Response);

#endif