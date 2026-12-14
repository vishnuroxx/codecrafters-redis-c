#include "respParser.h"
#include "commandHandlers.h"
#include "respEncoder.h"

#define DEBUG(x) printf("PRINTING VALUE: %d\n", (x));

char *getResponse(char *buffer)
{
    int length = 0;
    char **command_arr = parse_resp_array(buffer, &length);
    char *response = parse_command(command_arr, length);
    for (int i = 0; i < length; i++)
    {
        free(command_arr[i]);
    }
    free(command_arr);
    return response;
}

char *parse_command(char **command_array, int len)
{
    Command command = command_array[0];

    if (strcasecmp(command, "PING") == 0)
    {
        return strdup("+PONG\r\n");
    }
    else if (strcasecmp(command, "ECHO") == 0)
    {
        return encode_string(command_array[1]);
    }
    else if (strcasecmp(command, "SET") == 0)
    {
        return handleSet(command_array, len);
    }
    else if (strcasecmp(command, "GET") == 0)
    {
        return handleGet(command_array, len);
    }
    else
    {
        return strdup("-ERR unknown command\r\n");
    }
}

char **parse_resp_array(char *buffer, int *len)
{
    char *ptr = buffer;
    int buffer_length = strlen(buffer);
    char *upper_cutoff = ptr + buffer_length;
    int length = 0;
    ptr = consume_star(ptr);
    ptr = consume_length(ptr, &length);
    ptr = consume_crlf(ptr);

    if (length <= 0)
    {
        return NULL;
    }
    *len = length;
    char **command_array = malloc(length * sizeof(*command_array));

    for (int i = 0; i < length; i++)
    {
        char *data = parse_buffer(ptr);

        command_array[i] = data;
        if (i < length - 1)
        {
            while (*(++ptr) != '$' && ptr < upper_cutoff)
                ;
            if (ptr >= upper_cutoff)
            {
                raise_invalid_error("Invalid RESP ARRAY");
            }
        }
    }

    return command_array;
}

char *parse_buffer(char *string)
{
    char *ptr = string;
    int length = 0; // setting a dummy value

    ptr = consume_dollar(ptr);
    ptr = consume_length(ptr, &length);

    if (length == 0)
    {
        return strdup(""); // do nothing
    }
    ptr = consume_crlf(ptr);
    char *data_buffer = malloc(length + 1);
    data_buffer[length] = '\0';
    ptr = consume_data(ptr, data_buffer, length);
    ptr = consume_crlf(ptr);
    return data_buffer;
}

char *consume_star(char *ptr)
{
    if (*ptr != '*')
    {
        raise_invalid_error("Consuming dollar");
    }
    return ++ptr;
}

char *consume_dollar(char *ptr)
{

    if (*ptr != '$')
    {
        raise_invalid_error("Consuming dollar");
    }
    return ++ptr;
}
char *consume_length(char *ptr, int *length)
{
    char *curr = ptr;
    int result = 0;
    while (*curr >= 48 && *curr <= 57) // valid integer digit
    {
        result = result * 10 + (int)(*curr - '0');
        curr++;
    }
    if (curr == ptr)
    { // there isnt any integer value after dollar sign
        raise_invalid_error("Consuming length");
    }

    *length = result;

    return curr;
}
char *consume_crlf(char *ptr)
{
    char crlf_checks[] = {'\r', '\n'};
    for (int i = 0; i < 2; i++)
    {
        if (*ptr++ != crlf_checks[i])
        {
            raise_invalid_error("Consuming CRLF");
        }
    }
    return ptr;
}

// possible buggy code if there is no upper bound
char *consume_data(char *ptr, char *data_buffer, int len)
{
    char *curr = ptr;
    char *data = data_buffer;
    int length = len;

    while (length > 0)
    {
        *data++ = *curr++;
        length -= 1;
    }
    return curr;
}

void raise_invalid_error(char *msg)
{
    printf("INVALID INPUT: %s \n", msg);
    exit(EXIT_FAILURE);
}