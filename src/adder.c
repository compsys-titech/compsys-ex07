#include "compsys.h"

void xor_circuit(Signal a, Signal b, Signal *out)
{
    Signal na, nb, left, right;
    not_gate(a, &na); not_gate(b, &nb);
    and_gate(na, b, &left); and_gate(a, nb, &right);
    or_gate(left, right, out);
}

void full_adder(Signal a, Signal b, Signal cin, Signal *sum, Signal *cout)
{
    Signal partial, generate, propagate;
    xor_circuit(a, b, &partial);
    xor_circuit(partial, cin, sum);
    and_gate(a, b, &generate);
    and_gate(partial, cin, &propagate);
    or_gate(generate, propagate, cout);
}

void rca(Word a, Word b, Signal carry_in, Word *sum, Signal *carry_out)
{
    Signal carry[33];
    carry[0] = carry_in;
    for (unsigned i = 0; i < 32; ++i)
        full_adder(a.bit[i], b.bit[i], carry[i], &sum->bit[i], &carry[i + 1]);
    *carry_out = carry[32];
}
