#include "global.h"

DEFINE_ARRAY_TYPE(Command);
DEFINE_ARRAY_TYPE(Response);

void delete_command(Command cmd)
{
    for (int i = 0; i < cmd.size; i++)
    {
        free(cmd.inst[i]);
    }
    free(cmd.inst);
}