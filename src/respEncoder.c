#include "respEncoder.h"
#include "math.h"
const char digits[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};

char *encode_string(char *str)
{
    // resp formula -> $[LENGTH]/r/n[DATA]/r/n
    int len = strlen(str);
    char *encode = malloc(ENCODER_SIZE); // arbitrary number
    char *curr = encode;
    *curr++ = '$';
    int max = (int)pow(10, (int)log10(len) + 1);
    if (len == 0)
    {
        *curr++ = '0';
    }
    while (len > 0)
    {
        int digit = len;
        if (len > 9)
        {
            digit = len / max;
        }
        *curr++ = digits[digit];
        len -= max * digit;
        max /= 10;
    }
    *curr++ = '\r';
    *curr++ = '\n';
    char *str_curr = str;
    while (*str_curr != '\0')
    {
        *curr++ = *str_curr++;
    }
    *curr++ = '\r';
    *curr++ = '\n';
    *curr = '\0';
    return encode;
}