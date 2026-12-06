#include "respEncoder.h"

char *encode_string(char *str)
{
    // resp formula -> $[LENGTH]/r/n[DATA]/r/n
    char *encode = malloc(1000); // arbitrary number
    snprintf(encode, sizeof(encode), "$%d\r\n%s\r\n", strlen(str), str);
    return encode;
}