// Simple tests for cache.c. Build & run: see tests/run_tests.sh
#include "../src/cache.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int passed = 0, failed = 0;

#define CHECK(name, cond)               \
    do                                  \
    {                                   \
        if (cond)                       \
        {                               \
            passed++;                   \
            printf("PASS: %s\n", name); \
        }                               \
        else                            \
        {                               \
            failed++;                   \
            printf("FAIL: %s\n", name); \
        }                               \
    } while (0)

#define NIL "$-1\r\n"

int main(void)
{
    // basic set / get
    CHECK("set returns +OK", strcmp(cache_set("foo", "bar"), "+OK\r\n") == 0);
    CHECK("get returns stored value", strcmp(cache_get("foo"), "$3\r\nbar\r\n") == 0);

    // missing key
    CHECK("get missing key returns nil", strcmp(cache_get("missing"), NIL) == 0);

    // overwrite
    cache_set("foo", "baz");
    CHECK("set overwrites old value", strcmp(cache_get("foo"), "$3\r\nbaz\r\n") == 0);

    // hash collision: different key, same slot -> tag check must reject it
    char other[16] = "";
    for (int i = 0; i < 1000; i++)
    {
        snprintf(other, sizeof other, "k%d", i);
        if (strcmp(other, "foo") != 0 && hash(other) == hash("foo"))
            break;
    }
    CHECK("found colliding key", hash(other) == hash("foo"));
    CHECK("colliding key does not read foo's value", strcmp(cache_get(other), NIL) == 0);
    cache_set(other, "second");
    CHECK("colliding set evicts old key", strcmp(cache_get("foo"), NIL) == 0);
    CHECK("colliding key readable after set", strcmp(cache_get(other), "$6\r\nsecond\r\n") == 0);

    // expiry (PX = milliseconds)
    CHECK("set PX returns +OK", strcmp(cache_set_with_expiry("temp", "v", "PX", "100"), "+OK\r\n") == 0);
    CHECK("PX key readable before expiry", strcmp(cache_get("temp"), "$1\r\nv\r\n") == 0);
    usleep(150 * 1000);
    CHECK("PX key gone after expiry", strcmp(cache_get("temp"), NIL) == 0);

    // lowercase command
    cache_set_with_expiry("temp2", "v", "px", "100");
    usleep(150 * 1000);
    CHECK("lowercase px works", strcmp(cache_get("temp2"), NIL) == 0);

    // plain set after expiry key: should not inherit expiry
    cache_set_with_expiry("temp3", "v", "PX", "50");
    cache_set("temp3", "forever");
    usleep(100 * 1000);
    CHECK("plain set clears old expiry", strcmp(cache_get("temp3"), "$7\r\nforever\r\n") == 0);

    // invalid expiry value
    CHECK("invalid expiry value rejected", strcmp(cache_set_with_expiry("bad", "v", "PX", "abc"), "-ERR\r\n") == 0);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
