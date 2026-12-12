#include "respEncoder.h"

#define N 3

static const char *simple_str[N] = {"+PONG\r\n", "$-1\r\n", "+OK\r\n", "-ERR\r\n"};

char *encode_string(char *str)
{
    for (int i = 0; i < N; i++)
    {
        if (strcmp(str, simple_str[i]) == 0)
        { // not to be encoded as bulk string
            return str;
        }
    }

    // resp formula -> $[LENGTH]/r/n[DATA]/r/n
    char *encode = malloc(ENCODER_SIZE); // arbitrary number
    snprintf(encode, ENCODER_SIZE, "$%d\r\n%s\r\n", (int)strlen(str), str);
    return encode;
}