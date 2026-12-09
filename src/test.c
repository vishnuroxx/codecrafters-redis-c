#include <stdio.h>
#include <errno.h>
#include <time.h>
#include "respParser.h"
#include "respEncoder.h"

int sleep_101ms(void);

int main()
{
    char *test = "*5\r\n$3\r\nSET\r\n$5\r\nmango\r\n$5\r\napple\r\n$2\r\nPX\r\n$3\r\n100\r\n";
    char *test_2 = "*2\r\n$3\r\nGET\r\n$5\r\nmango\r\n";
    char *test_3 = "*2\r\n$3\r\nGET\r\n$5\r\nmango\r\n";

    printf("%s\n", encode_string(getResponse(test)));
    printf("%s\n", encode_string(getResponse(test_2)));
    printf("SUCCESS/FAILURE FOR SLEEP: %d\n", sleep_101ms());
    printf("%s\n", encode_string(getResponse(test_3)));

    return 0;
}

int sleep_101ms(void)
{
    struct timespec req = {
        .tv_sec = 0,
        .tv_nsec = 101000000L // 101 ms * 1,000,000 ns/ms
    };
    struct timespec rem;

    while (nanosleep(&req, &rem) == -1)
    {
        if (errno == EINTR)
        {
            req = rem;
        }
        else
        {
            return -1; // Actual error (e.g., EINVAL)
        }
    }
    return 0;
}