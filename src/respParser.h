#ifndef RESP_PARSER_H
#define RESP_PARSER_H
#include <stdio.h>
#include <stdlib.h>

#include <string.h>

void raise_invalid_error(char *msg);
char **parse_resp_array(char *buffer, int *len);
char *parse_command(char **command_array, int len);
char *parse_buffer(char *string);
char *consume_dollar(char *ptr);
char *consume_star(char *ptr);
char *consume_length(char *ptr, int *length);
char *consume_crlf(char *ptr);
char *consume_data(char *ptr, char *data_buffer, int len);
char *getResponse(char *buffer);

typedef char *Command;
#endif
