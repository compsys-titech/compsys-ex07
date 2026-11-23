#include "compsys.h"

void processor_init(Processor *cpu)
{
    *cpu = (Processor){0};
    register_set_value(&cpu->pc, INST_MEM_START);
}

void register_number(unsigned number, Signal select[5])
{
    for (unsigned i = 0; i < 5; ++i)
        select[i] = ((number >> i) & 1u) != 0;
}

Word mux_word(Word low, Word high, Signal select)
{
    Word selected;
    for (unsigned i = 0; i < 32; ++i)
        mux2(low.bit[i], high.bit[i], select, &selected.bit[i]);
    return selected;
}

const char *instruction_name(Instruction kind)
{
    switch (kind) {
    case INS_ADD: return "add";
    case INS_SUB: return "sub";
    case INS_AND: return "and";
    case INS_OR: return "or";
    case INS_ADDI: return "addi";
    default: return "unsupported";
    }
}
