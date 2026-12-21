// Tests for batched (pipelined) RESP requests: getResponse() parsing several
// commands out of a single buffer and returning one response per command.
// Build & run: see tests/run_tests.sh
//
// The sources are #included into one translation unit because dynamic_array.h
// defines its functions in the header.
#include "../src/respParser.c"
#include "../src/commandHandlers.c"
#include "../src/global.c"
#include "../src/cache.c"
#include "../src/cache_clock.c"
#include "../src/respEncoder.c"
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

// Frees a response array returned by getResponse.
static void free_responses(DynamicArray_Response *r)
{
    if (!r)
        return;
    for (int i = 0; i < r->size; i++)
        free(r->mem[i]);
    deleteArray_Response(r);
}

// True if responses has exactly `n` entries.
static bool has_count(DynamicArray_Response *r, int n)
{
    return r != NULL && r->size == n;
}

// True if the i-th response equals `expected`.
static bool resp_is(DynamicArray_Response *r, int i, const char *expected)
{
    return r != NULL && i < r->size && strcmp(r->mem[i], expected) == 0;
}

int main(void)
{
    setbuf(stdout, NULL);
    DynamicArray_Response *r;

    // ---- single command (baseline) ----
    r = getResponse("*1\r\n$4\r\nPING\r\n");
    CHECK("single PING: 1 response", has_count(r, 1));
    CHECK("single PING: +PONG", resp_is(r, 0, "+PONG\r\n"));
    free_responses(r);

    r = getResponse("*2\r\n$4\r\nECHO\r\n$3\r\nhey\r\n");
    CHECK("single ECHO: 1 response", has_count(r, 1));
    CHECK("single ECHO: bulk string", resp_is(r, 0, "$3\r\nhey\r\n"));
    free_responses(r);

    // ---- two batched commands ----
    r = getResponse("*1\r\n$4\r\nPING\r\n*1\r\n$4\r\nPING\r\n");
    CHECK("2x PING: 2 responses", has_count(r, 2));
    CHECK("2x PING: first +PONG", resp_is(r, 0, "+PONG\r\n"));
    CHECK("2x PING: second +PONG", resp_is(r, 1, "+PONG\r\n"));
    free_responses(r);

    // ---- mixed commands keep request order ----
    r = getResponse("*1\r\n$4\r\nPING\r\n"
                    "*2\r\n$4\r\nECHO\r\n$5\r\nhello\r\n"
                    "*1\r\n$4\r\nPING\r\n");
    CHECK("PING/ECHO/PING: 3 responses", has_count(r, 3));
    CHECK("PING/ECHO/PING: order[0]", resp_is(r, 0, "+PONG\r\n"));
    CHECK("PING/ECHO/PING: order[1]", resp_is(r, 1, "$5\r\nhello\r\n"));
    CHECK("PING/ECHO/PING: order[2]", resp_is(r, 2, "+PONG\r\n"));
    free_responses(r);

    // ---- commands with different argument counts in one batch ----
    r = getResponse("*3\r\n$3\r\nSET\r\n$2\r\nk1\r\n$2\r\nv1\r\n"
                    "*2\r\n$3\r\nGET\r\n$2\r\nk1\r\n"
                    "*1\r\n$4\r\nPING\r\n");
    CHECK("SET/GET/PING: 3 responses", has_count(r, 3));
    CHECK("SET/GET/PING: SET +OK", resp_is(r, 0, "+OK\r\n"));
    CHECK("SET/GET/PING: GET sees SET", resp_is(r, 1, "$2\r\nv1\r\n"));
    CHECK("SET/GET/PING: PING", resp_is(r, 2, "+PONG\r\n"));
    free_responses(r);

    // ---- later commands in a batch see effects of earlier ones ----
    r = getResponse("*3\r\n$3\r\nSET\r\n$1\r\na\r\n$1\r\n1\r\n"
                    "*3\r\n$3\r\nSET\r\n$1\r\na\r\n$1\r\n2\r\n"
                    "*2\r\n$3\r\nGET\r\n$1\r\na\r\n");
    CHECK("overwrite in batch: 3 responses", has_count(r, 3));
    CHECK("overwrite in batch: GET returns latest", resp_is(r, 2, "$1\r\n2\r\n"));
    free_responses(r);

    // ---- GET of missing key inside a batch ----
    r = getResponse("*2\r\n$3\r\nGET\r\n$8\r\nnotthere\r\n"
                    "*1\r\n$4\r\nPING\r\n");
    CHECK("GET missing in batch: 2 responses", has_count(r, 2));
    CHECK("GET missing in batch: nil", resp_is(r, 0, NIL));
    CHECK("GET missing in batch: next command still runs", resp_is(r, 1, "+PONG\r\n"));
    free_responses(r);

    // ---- SET with PX expiry (5 args) in a batch ----
    r = getResponse("*5\r\n$3\r\nSET\r\n$3\r\nexp\r\n$1\r\nv\r\n$2\r\nPX\r\n$3\r\n100\r\n"
                    "*2\r\n$3\r\nGET\r\n$3\r\nexp\r\n");
    CHECK("SET PX then GET: 2 responses", has_count(r, 2));
    CHECK("SET PX then GET: +OK", resp_is(r, 0, "+OK\r\n"));
    CHECK("SET PX then GET: value present", resp_is(r, 1, "$1\r\nv\r\n"));
    free_responses(r);
    usleep(150 * 1000);
    r = getResponse("*2\r\n$3\r\nGET\r\n$3\r\nexp\r\n");
    CHECK("PX key expired after batch", resp_is(r, 0, NIL));
    free_responses(r);

    // ---- unknown command does not stop the rest of the batch ----
    r = getResponse("*1\r\n$7\r\nFOOBAR1\r\n*1\r\n$4\r\nPING\r\n");
    CHECK("unknown cmd in batch: 2 responses", has_count(r, 2));
    CHECK("unknown cmd in batch: error", resp_is(r, 0, "-ERR unknown command\r\n"));
    CHECK("unknown cmd in batch: next still runs", resp_is(r, 1, "+PONG\r\n"));
    free_responses(r);

    // ---- command names are case-insensitive in batches ----
    r = getResponse("*1\r\n$4\r\nping\r\n*2\r\n$4\r\necho\r\n$2\r\nhi\r\n");
    CHECK("lowercase batch: 2 responses", has_count(r, 2));
    CHECK("lowercase batch: ping", resp_is(r, 0, "+PONG\r\n"));
    CHECK("lowercase batch: echo", resp_is(r, 1, "$2\r\nhi\r\n"));
    free_responses(r);

    // ---- larger batch (forces the response array to grow) ----
    {
        const char *one = "*1\r\n$4\r\nPING\r\n";
        enum { N_CMDS = 20 };
        char big[N_CMDS * 16 + 1];
        big[0] = '\0';
        for (int i = 0; i < N_CMDS; i++)
            strcat(big, one);
        r = getResponse(big);
        CHECK("20x PING: 20 responses", has_count(r, N_CMDS));
        bool all_pong = r != NULL;
        for (int i = 0; r && i < r->size; i++)
            all_pong = all_pong && resp_is(r, i, "+PONG\r\n");
        CHECK("20x PING: all +PONG", all_pong);
        free_responses(r);
    }

    // ---- empty bulk string argument inside a batch ----
    r = getResponse("*2\r\n$4\r\nECHO\r\n$0\r\n\r\n*1\r\n$4\r\nPING\r\n");
    CHECK("empty ECHO arg in batch: 2 responses", has_count(r, 2));
    CHECK("empty ECHO arg in batch: empty bulk", resp_is(r, 0, "$0\r\n\r\n"));
    CHECK("empty ECHO arg in batch: next still runs", resp_is(r, 1, "+PONG\r\n"));
    free_responses(r);

    // ---- ECHO with no argument at all: should be an error reply, not a crash ----
    r = getResponse("*1\r\n$4\r\nECHO\r\n*1\r\n$4\r\nPING\r\n");
    CHECK("ECHO with no argument: 2 responses", has_count(r, 2));
    CHECK("ECHO with no argument: error reply",
          r != NULL && r->size > 0 && strncmp(r->mem[0], "-ERR", 4) == 0);
    CHECK("ECHO with no argument: next still runs", resp_is(r, 1, "+PONG\r\n"));
    free_responses(r);

    // ---- batch with multiple clients' worth of keys (distinct keys) ----
    r = getResponse("*3\r\n$3\r\nSET\r\n$2\r\nxa\r\n$1\r\n1\r\n"
                    "*3\r\n$3\r\nSET\r\n$2\r\nxb\r\n$1\r\n2\r\n"
                    "*2\r\n$3\r\nGET\r\n$2\r\nxa\r\n"
                    "*2\r\n$3\r\nGET\r\n$2\r\nxb\r\n");
    CHECK("4-command batch: 4 responses", has_count(r, 4));
    CHECK("4-command batch: GET xa", resp_is(r, 2, "$1\r\n1\r\n"));
    CHECK("4-command batch: GET xb", resp_is(r, 3, "$1\r\n2\r\n"));
    free_responses(r);

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
