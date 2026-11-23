#include "compsys.h"

void alu1(const Signal op[3], Signal a, Signal b, Signal cin,
          Signal *s, Signal *cout)
{
    Signal inverted, effective, conjunction, disjunction, addition;
    not_gate(b, &inverted);
    mux2(b, inverted, op[2], &effective);
    and_gate(a, effective, &conjunction);
    or_gate(a, effective, &disjunction);
    full_adder(a, effective, cin, &addition, cout);
    mux4(conjunction, disjunction, addition, false, op[1], op[0], s);
}

void alu32(const Signal op[3], Word a, Word b, Word *s)
{
    Signal carry[33];
    carry[0] = op[2];
    for (unsigned i = 0; i < 32; ++i)
        alu1(op, a.bit[i], b.bit[i], carry[i], &s->bit[i], &carry[i + 1]);
}
