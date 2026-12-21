#include "respParser.h"
#include "commandHandlers.h"
#include "respEncoder.h"

#define DEBUG(x) printf("PRINTING VALUE: %d\n", (x));

void delete_command(Command cmd);

DynamicArray_Response *getResponse(char *buffer)
{
    DynamicArray_Command *commands = parse_resp_array(buffer);
    DynamicArray_Response *responses = createArray_Response();
    for (int i = 0; i < commands->size; i++)
    {
        char *response = parse_command(commands->mem[i]);
        addItem_Response(responses, response);
    }

    for (int i = 0; i < commands->size; i++)
    {
        delete_command(commands->mem[i]);
    }
    deleteArray_Command(commands);
    return responses;
}

char *parse_command(Command cmd)
{
    char *command_id = cmd.inst[0];
    int len = cmd.size;

    if (strcasecmp(command_id, "PING") == 0)
    {
        return strdup("+PONG\r\n");
    }
    else if (strcasecmp(command_id, "ECHO") == 0)
    {
        if (cmd.size <= 1)
        {
            return strdup("-ERR wrong number of arguments for 'echo' command\r\n");
        }
        return encode_string(cmd.inst[1]);
    }
    else if (strcasecmp(command_id, "SET") == 0)
    {
        return handleSet(cmd.inst, len);
    }
    else if (strcasecmp(command_id, "GET") == 0)
    {
        return handleGet(cmd.inst, len);
    }
    else
    {
        return strdup("-ERR unknown command\r\n");
    }
}

DynamicArray_Command *parse_resp_array(char *buffer)
{
    DynamicArray_Command *commands = createArray_Command();
    char *ptr = buffer;
    int buffer_length = strlen(buffer);
    char *upper_cutoff = ptr + buffer_length;
    int length = 0;
    do
    {
        Command result = {};
        ptr = consume_star(ptr);
        ptr = consume_length(ptr, &length);
        ptr = consume_crlf(ptr);

        if (length <= 0)
        {
            return NULL;
        }
        result.size = length;
        char **command_array = malloc(length * sizeof(char *));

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
        // Increment pointer until end of buffer or next command
        while (*ptr != '\0' && *ptr != '*')
        {
            ptr++;
        }
        result.inst = command_array;
        addItem_Command(commands, result);
    } while (*ptr != '\0');
    return commands;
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
        printf("Character: %c\n", *ptr);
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