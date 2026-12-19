#include "global.h"

void delete_command(Command cmd)
{
    for (int i = 0; i < cmd.size; i++)
    {
        free(cmd.inst[i]);
    }
    free(cmd.inst);
}