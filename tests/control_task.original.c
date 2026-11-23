#include "compsys.h"
#include <stdio.h>
#include <stdlib.h>

/* TODO-BEGIN A_HELPERS */
/* Optional static helper functions. */
/* TODO-END A_HELPERS */

Word pc_read(Register *pc)
{
    /* TODO-BEGIN PC_READ */
    (void)pc;
    fputs("[UNFINISHED] A PC_READ\n", stderr);
    exit(3);
    /* TODO-END PC_READ */
}

Word pc_plus4(Word current)
{
    /* TODO-BEGIN PC_PLUS4 */
    (void)current;
    fputs("[UNFINISHED] A PC_PLUS4\n", stderr);
    exit(3);
    /* TODO-END PC_PLUS4 */
}

void pc_write(Register *pc, Word next)
{
    /* TODO-BEGIN PC_WRITE */
    (void)pc;
    (void)next;
    fputs("[UNFINISHED] A PC_WRITE\n", stderr);
    exit(3);
    /* TODO-END PC_WRITE */
}

Decoded decode_instruction(uint32_t inst)
{
    /* TODO-BEGIN DECODE */
    (void)inst;
    fputs("[UNFINISHED] A DECODE\n", stderr);
    exit(3);
    /* TODO-END DECODE */
}
