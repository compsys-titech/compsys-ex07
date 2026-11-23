#include "compsys.h"

void register_run(Register *reg, Signal wctl, Word wdata, Word *rdata)
{
    word_set_value(rdata,reg->val);
    if (wctl) reg->val = word_get_value(wdata);
}

void decoder5(Signal a[5], Word *b)
{
    unsigned n = 0;
    for (unsigned i = 0; i < 5; ++i) if (a[i]) n |= 1u << i;
    for (unsigned i = 0; i < 32; ++i) b->bit[i] = i == n;
}

void mux32(Word ins[32], Signal ctls[5], Word *out)
{
    unsigned n = 0;
    for (unsigned i = 0; i < 5; ++i) if (ctls[i]) n |= 1u << i;
    *out = ins[n];
}

void register_file_run(RegisterFile *rf, Signal register_write,
    Signal read1[5], Signal read2[5], Signal write1[5], Word wdata,
    Word *rdata1, Word *rdata2)
{
    Word selected, values[32];
    decoder5(write1,&selected);
    rf->r[0].val = 0;
    for (unsigned i = 0; i < 32; ++i)
        register_run(&rf->r[i],register_write && i != 0 && selected.bit[i],wdata,&values[i]);
    mux32(values,read1,rdata1);
    mux32(values,read2,rdata2);
}
