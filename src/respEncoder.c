#include "respEncoder.h"

char *encode_string(char *str)
{
    if (strcmp(str, "+PONG\r\n") == 0)
    { // not to be encoded as bulk string
        return str;
    }

    // resp formula -> $[LENGTH]/r/n[DATA]/r/n
    char *encode = malloc(ENCODER_SIZE); // arbitrary number
    snprintf(encode, ENCODER_SIZE, "$%d\r\n%s\r\n", (int)strlen(str), str);
    return encode;
}