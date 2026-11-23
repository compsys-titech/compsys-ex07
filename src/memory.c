#include "compsys.h"

void inst_memory_run(InstMemory *im, Word addr, Word *inst)
{
    uint32_t index = checked_memory_index(word_get_value(addr),INST_MEM_START,"InstMemory");
    word_set_value(inst,im->mem[index]);
}

void data_memory_run(DataMemory *dm, Signal mem_write, Signal mem_read,
    Word addr, Word wdata, Word *rdata)
{
    checked_data_memory_control(mem_write,mem_read);
    word_set_value(rdata,0);
    if (!mem_write && !mem_read) return;
    uint32_t index = checked_memory_index(word_get_value(addr),DATA_MEM_START,"DataMemory");
    if (mem_write) dm->mem[index] = word_get_value(wdata);
    else word_set_value(rdata,dm->mem[index]);
}
