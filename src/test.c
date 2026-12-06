#include <stdio.h>
#include <stdlib.h>

#include <string.h>
#include <errno.h>

#define DEBUG(x) printf("PRINTING VALUE: %c\n", (x));

void raise_invalid_error(char *msg);
char **parse_resp_array(char *buffer);
char *parse_command(char **command_array);
char *parse_buffer(char *string);
char *consume_dollar(char *ptr);
char *consume_star(char *ptr);
char *consume_length(char *ptr, int *length);
char *consume_crlf(char *ptr);
char *consume_data(char *ptr, char *data_buffer, int len); // buggy

typedef char *Command;

int main()
{
    char *test_input = "*2\r\n$4\r\nECHO\r\n$3\r\nhey\r\n";
    char **command_arr = parse_resp_array(test_input);
    char *response = parse_command(command_arr);
    printf("RESPONSE: %s\n", response);

    return 0;
}

char *parse_command(char **command_array)
{
    Command command = command_array[0];
    if (strcasecmp(command, "PING") == 0)
    {
        return "+PONG\r\n";
    }
    else if (strcasecmp(command, "ECHO") == 0)
    {
        return command_array[1];
    }
    else
    {
        raise_invalid_error("INVALID COMMAND");
        return NULL;
    }
}

char **parse_resp_array(char *buffer)
{
    char *ptr = buffer;
    int buffer_length = strlen(buffer);
    char *upper_cutoff = ptr + buffer_length;
    int length = 0;
    ptr = consume_star(ptr);
    ptr = consume_length(ptr, &length);
    ptr = consume_crlf(ptr);

    if (length < 0)
    {
        return NULL;
    }

    char **command_array = malloc(length);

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
        return ""; // do nothing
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