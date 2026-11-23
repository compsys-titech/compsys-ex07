#include "checks.h"

static Word bits(uint32_t n)
{
    Word word = {0};
    for (unsigned i = 0; i < 32; ++i) word.bit[i] = (n & (UINT32_C(1) << i)) != 0;
    return word;
}

void test_parts(void)
{
    for (unsigned n = 0; n < 8; ++n) {
        Signal a = n & 1, b = (n >> 1) & 1, c = (n >> 2) & 1, out, carry;
        begin_case("P01 gates and full adder");
        and_gate(a,b,&out); equal_value("and",a && b,out);
        or_gate(a,b,&out); equal_value("or",a || b,out);
        not_gate(a,&out); equal_value("not",!a,out);
        xor_circuit(a,b,&out); equal_value("xor",a != b,out);
        nand_example(a,b,&out); equal_value("nand",!(a && b),out);
        mux2(a,b,c,&out); equal_value("mux",c ? b : a,out);
        full_adder(a,b,c,&out,&carry);
        equal_value("sum",(a+b+c)&1,out); equal_value("carry",(a+b+c)>=2,carry);
    }
    const uint32_t vals[][2] = {{0,0},{0xffffffffu,1},{0x80000000u,1},{0xa5a55a5au,0x3cc30ff0u}};
    for (size_t i=0; i<sizeof vals/sizeof vals[0]; ++i) {
        uint32_t a=vals[i][0], b=vals[i][1];
        const Signal ops[][3]={{0,0,0},{1,0,0},{0,1,0},{0,1,1}};
        uint32_t expected[]={a&b,a|b,a+b,a-b};
        Word x=bits(a), y=bits(b), out;
        begin_case("P02 word / ripple carry / ALU / word MUX");
        word_set_value(&out,a);
        for (unsigned k=0; k<32; ++k) equal_value("word bit",x.bit[k],out.bit[k]);
        equal_value("word value",a,word_get_value(x));
        for (unsigned k=0; k<4; ++k) {
            alu32(ops[k],x,y,&out);
            equal_value("alu",expected[k],word_get_value(out));
        }
        Signal carry;
        rca(x,y,true,&out,&carry);
        equal_value("rca",a+b+1u,word_get_value(out));
        equal_value("carry out",((uint64_t)a+b+1u)>>32,carry);
        equal_value("choose low",a,word_get_value(mux_word(x,y,false)));
        equal_value("choose high",b,word_get_value(mux_word(x,y,true)));
    }
    Processor cpu;
    seed_state(&cpu);
    processor_init(&cpu);
    Processor zero={0};
    zero.pc.val=INST_MEM_START;
    begin_case("P03 reset");
    compare_state(&zero,&cpu);
    Word old, other, data=bits(0x12345678);
    register_run(&cpu.pc,true,data,&old);
    equal_value("old pc",INST_MEM_START,word_get_value(old));
    equal_value("new pc",0x12345678,register_get_value(&cpu.pc));
    for (unsigned n=0; n<32; ++n) {
        Signal select[5], second[5]; Word lines;
        register_number(n,select); register_number((n+1)%32,second);
        begin_case("P04 RF old values / write index / x0");
        for (unsigned k=0;k<5;++k) equal_value("select bit",(n>>k)&1u,select[k]);
        decoder5(select,&lines);
        equal_value("decoded index",UINT32_C(1)<<n,word_get_value(lines));
        register_file_run(&cpu.rf,true,select,second,select,data,&old,&other);
        equal_value("old first",0,word_get_value(old));
        equal_value("old second",0,word_get_value(other));
        register_file_run(&cpu.rf,false,second,select,second,(Word){0},&old,&other);
        equal_value("read1",0,word_get_value(old));
        equal_value("read2",n ? 0x12345678u : 0,word_get_value(other));
    }
    for (unsigned n=0;n<2;++n) {
        uint32_t offset=n ? 4092u : 0u;
        begin_case("P05 memory endpoints");
        Word addr=bits(DATA_MEM_START+offset);
        inst_memory_set_inst(&cpu.im,INST_MEM_START+offset,0xdeadbeefu);
        inst_memory_run(&cpu.im,bits(INST_MEM_START+offset),&old);
        equal_value("im",0xdeadbeefu,word_get_value(old));
        data_memory_run(&cpu.dm,true,false,addr,data,&old);
        equal_value("write port",0,word_get_value(old));
        data_memory_run(&cpu.dm,false,true,addr,(Word){0},&old);
        equal_value("dm",0x12345678u,word_get_value(old));
        data_memory_run(&cpu.dm,false,false,bits(1),data,&old);
        equal_value("idle",0,word_get_value(old));
    }
}
