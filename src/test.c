#include "respParser.h"
#include "respEncoder.h"

int main()
{
    char *test_input = "*2\r\n$4\r\nECHO\r\n$5\r\nmango\r\n";
    char *out = encode_string(getResponse((test_input)));
    printf("Response : %s\n", out);

    return 0;
}