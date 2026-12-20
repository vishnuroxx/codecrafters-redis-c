// Tests for getBatchedReponse() in main.c: merges an array of per-command
// responses into the single string that is sent back to the client.
// Build & run: see tests/run_tests.sh
//
// main.c is #included into this translation unit (with its main() renamed)
// so the function can be called directly. Everything else is included too,
// because dynamic_array.h defines its functions in the header.
#define main server_main
#include "../src/main.c"
#undef main
#include "../src/respParser.c"
#include "../src/commandHandlers.c"
#include "../src/global.c"
#include "../src/cache.c"
#include "../src/cache_clock.c"
#include "../src/respEncoder.c"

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

// Builds a response array from `n` literal strings (each is strdup'd, as the
// real command handlers return heap strings).
static DynamicArray_Response *make_responses(int n, const char **items)
{
    DynamicArray_Response *r = createArray_Response();
    for (int i = 0; i < n; i++)
        addItem_Response(r, strdup(items[i]));
    return r;
}

// Runs getBatchedReponse, frees the array, returns the merged string
// (caller frees). getBatchedReponse takes ownership of the item strings.
static char *batch(int n, const char **items)
{
    DynamicArray_Response *r = make_responses(n, items);
    char *out = getBatchedReponse(r);
    deleteArray_Response(r);
    return out;
}

int main(void)
{
    setbuf(stdout, NULL);
    char *out;

    // ---- single response is passed through unchanged ----
    {
        const char *in[] = {"+PONG\r\n"};
        out = batch(1, in);
        CHECK("1 response: unchanged", out && strcmp(out, "+PONG\r\n") == 0);
        free(out);
    }

    // ---- two responses are concatenated in order ----
    {
        const char *in[] = {"+PONG\r\n", "+OK\r\n"};
        out = batch(2, in);
        CHECK("2 responses: concatenated in order", out && strcmp(out, "+PONG\r\n+OK\r\n") == 0);
        free(out);
    }

    // ---- three responses of different RESP types ----
    {
        const char *in[] = {"+OK\r\n", "$3\r\nbar\r\n", "$-1\r\n"};
        out = batch(3, in);
        CHECK("3 mixed responses: concatenated in order",
              out && strcmp(out, "+OK\r\n$3\r\nbar\r\n$-1\r\n") == 0);
        CHECK("3 mixed responses: length is sum of parts",
              out && strlen(out) == strlen("+OK\r\n") + strlen("$3\r\nbar\r\n") + strlen("$-1\r\n"));
        free(out);
    }

    // ---- order is preserved (not sorted / reversed) ----
    {
        const char *in[] = {"A", "B", "C", "D"};
        out = batch(4, in);
        CHECK("4 responses: order preserved", out && strcmp(out, "ABCD") == 0);
        free(out);
    }

    // ---- result is NUL terminated at exactly the combined length ----
    {
        const char *in[] = {"xx", "yyy"};
        out = batch(2, in);
        CHECK("result terminated at combined length", out && strlen(out) == 5 && out[5] == '\0');
        free(out);
    }

    // ---- an empty response in the middle contributes nothing ----
    {
        const char *in[] = {"+OK\r\n", "", "+PONG\r\n"};
        out = batch(3, in);
        CHECK("empty response in middle skipped", out && strcmp(out, "+OK\r\n+PONG\r\n") == 0);
        free(out);
    }

    // ---- empty array gives an empty string ----
    {
        DynamicArray_Response *r = createArray_Response();
        out = getBatchedReponse(r);
        CHECK("0 responses: empty string", out && strcmp(out, "") == 0);
        free(out);
        deleteArray_Response(r);
    }

    // ---- larger batch (array growth + long output) ----
    {
        enum { N = 50 };
        const char *items[N];
        for (int i = 0; i < N; i++)
            items[i] = "+PONG\r\n";
        out = batch(N, items);
        bool ok = out && strlen(out) == N * strlen("+PONG\r\n");
        for (int i = 0; ok && i < N; i++)
            ok = strncmp(out + i * 7, "+PONG\r\n", 7) == 0;
        CHECK("50 responses: all present in order", ok);
        free(out);
    }

    // ---- long individual responses ----
    {
        char big1[600], big2[600];
        memset(big1, 'a', sizeof big1 - 1);
        big1[sizeof big1 - 1] = '\0';
        memset(big2, 'b', sizeof big2 - 1);
        big2[sizeof big2 - 1] = '\0';
        const char *in[] = {big1, big2};
        out = batch(2, in);
        CHECK("long responses: total length", out && strlen(out) == 1198);
        CHECK("long responses: first then second",
              out && out[0] == 'a' && out[598] == 'a' && out[599] == 'b' && out[1197] == 'b');
        free(out);
    }

    // ---- end to end: raw batched request -> getResponse -> getBatchedReponse ----
    {
        DynamicArray_Response *r = getResponse("*1\r\n$4\r\nPING\r\n*2\r\n$4\r\nECHO\r\n$2\r\nhi\r\n");
        out = getBatchedReponse(r);
        CHECK("end to end PING+ECHO", out && strcmp(out, "+PONG\r\n$2\r\nhi\r\n") == 0);
        free(out);
        deleteArray_Response(r);
    }
    {
        DynamicArray_Response *r = getResponse("*3\r\n$3\r\nSET\r\n$2\r\nbk\r\n$2\r\nbv\r\n"
                                               "*2\r\n$3\r\nGET\r\n$2\r\nbk\r\n"
                                               "*2\r\n$3\r\nGET\r\n$4\r\nnope\r\n");
        out = getBatchedReponse(r);
        CHECK("end to end SET+GET+GET missing",
              out && strcmp(out, "+OK\r\n$2\r\nbv\r\n$-1\r\n") == 0);
        free(out);
        deleteArray_Response(r);
    }
    {
        DynamicArray_Response *r = getResponse("*1\r\n$4\r\nPING\r\n");
        out = getBatchedReponse(r);
        CHECK("end to end single PING", out && strcmp(out, "+PONG\r\n") == 0);
        free(out);
        deleteArray_Response(r);
    }

    printf("\n%d passed, %d failed\n", passed, failed);
    return failed ? 1 : 0;
}
