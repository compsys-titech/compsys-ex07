#include "compsys.h"
#include <stdio.h>
#include <stdlib.h>

/* TODO-BEGIN B_HELPERS */
/* Optional static helper functions. */
/* TODO-END B_HELPERS */

CpuStatus processor_step(Processor *cpu, StepTrace *trace)
{
    /* TODO-BEGIN STEP */
    (void)cpu;
    (void)trace;
    fputs("[UNFINISHED] B STEP\n", stderr);
    exit(3);
    /* TODO-END STEP */
}

RunResult processor_run(Processor *cpu, size_t count, TraceSink sink, void *context)
{
    /* TODO-BEGIN RUN */
    (void)cpu;
    (void)count;
    (void)sink;
    (void)context;
    fputs("[UNFINISHED] B RUN\n", stderr);
    exit(3);
    /* TODO-END RUN */
}
