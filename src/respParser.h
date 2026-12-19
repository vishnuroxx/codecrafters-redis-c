#ifndef RESP_PARSER_H
#define RESP_PARSER_H
#include <stdio.h>
#include <stdlib.h>
#include "global.h"

#include <string.h>

void raise_invalid_error(char *msg);
DynamicArray_Command *parse_resp_array(char *buffer);
char *parse_command(Command cmd);
char *parse_buffer(char *string);
char *consume_dollar(char *ptr);
char *consume_star(char *ptr);
char *consume_length(char *ptr, int *length);
char *consume_crlf(char *ptr);
char *consume_data(char *ptr, char *data_buffer, int len);
DynamicArray_Response *getResponse(char *buffer);

#endif
