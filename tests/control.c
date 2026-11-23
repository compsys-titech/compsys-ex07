#include "checks.h"

static void check_decode(uint32_t inst, unsigned opcode, unsigned rd, unsigned f3,
                         unsigned rs1, unsigned rs2, unsigned f7, uint32_t imm,
                         Instruction kind, unsigned op)
{
    Decoded d = decode_instruction(inst);
    equal_value("opcode",opcode,d.opcode); equal_value("rd",rd,d.rd);
    equal_value("funct3",f3,d.funct3); equal_value("rs1",rs1,d.rs1);
    equal_value("rs2",rs2,d.rs2); equal_value("funct7",f7,d.funct7);
    equal_value("imm",imm,d.imm); equal_value("kind",kind,d.kind);
    equal_value("ALUSrc",opcode==0x13,d.alu_src);
    equal_value("ALUOp[0]",0,d.alu_op[0]); equal_value("ALUOp[1]",opcode==0x33,d.alu_op[1]);
    equal_value("write candidate",opcode==0x13 || opcode==0x33,d.write_candidate);
    equal_value("valid",kind!=INS_UNSUPPORTED,d.valid);
    equal_value("RegWrite",kind!=INS_UNSUPPORTED,d.reg_write);
    for (unsigned n=0; n<3; ++n) equal_value("op[n]",(op>>n)&1u,d.op[n]);
}

static uint32_t r_input(unsigned opc, unsigned rd, unsigned f3, unsigned a, unsigned b, unsigned f7)
{
    return opc | (rd<<7) | (f3<<12) | (a<<15) | (b<<20) | ((uint32_t)f7<<25);
}

void test_control(void)
{
    const uint32_t pc_cases[]={INST_MEM_START,0,0xfffffffcu,0xffffffffu};
    for (size_t i=0;i<sizeof pc_cases/sizeof pc_cases[0];++i) {
        Register pc = {pc_cases[i]};
        begin_case("A01 PC read/hold, plus four, commit");
        Word before=pc_read(&pc), next=pc_plus4(before);
        equal_value("read",pc_cases[i],word_get_value(before));
        equal_value("held",pc_cases[i],pc.val);
        equal_value("sum",pc_cases[i]+4u,word_get_value(next));
        pc_write(&pc,next);
        equal_value("written",pc_cases[i]+4u,pc.val);
    }
    const struct {unsigned f3,f7,op; Instruction kind;} r[]={
        {0,0,2,INS_ADD},{0,32,6,INS_SUB},{7,0,0,INS_AND},{6,0,1,INS_OR}
    };
    const unsigned regs[][3]={{0,0,0},{31,1,0},{1,31,1},{7,7,31}};
    for (unsigned i=0;i<4;++i) {
        for (unsigned j=0;j<4;++j) {
            unsigned rd=regs[j][0], a=regs[j][1], b=regs[j][2];
            begin_case("A02 R format with varied registers");
            check_decode(r_input(0x33,rd,r[i].f3,a,b,r[i].f7),0x33,rd,r[i].f3,
                         a,b,r[i].f7,0,r[i].kind,r[i].op);
        }
    }
    const struct {uint32_t bits, extended;} immediates[]={
        {0,0},{1,1},{0x7ff,2047},{0x800,0xfffff800u},{0xfff,0xffffffffu},
        {0x401,1025},{0xa55,0xfffffa55u}
    };
    for (size_t i=0;i<sizeof immediates/sizeof immediates[0];++i) {
        for (unsigned j=0;j<4;++j) {
            unsigned rd=regs[j][0], a=regs[j][1];
            uint32_t word=(immediates[i].bits<<20)|(a<<15)|(rd<<7)|0x13u;
            begin_case("A03 I format with signed immediate");
            check_decode(word,0x13,rd,0,a,0,0,immediates[i].extended,INS_ADDI,2);
        }
    }
    for (unsigned i=0;i<7;++i) {
        unsigned f7=1u<<i, opcode=0x33u^(1u<<i);
        if (f7!=32) {
            begin_case("A04 one-bit funct7 / M extension");
            check_decode(r_input(0x33,31,0,1,31,f7),0x33,31,0,1,31,f7,0,INS_UNSUPPORTED,0);
        }
        /* An OR with funct7=32 is unsupported as well. */
        begin_case("A05 invalid logical R funct7");
        check_decode(r_input(0x33,1,6,31,1,f7),0x33,1,6,31,1,f7,0,INS_UNSUPPORTED,0);
        if (opcode!=0x13) {
            begin_case("A06 near opcode");
            check_decode(r_input(opcode,1,0,31,1,0),opcode,1,0,31,1,0,0,INS_UNSUPPORTED,0);
        }
    }
    for (unsigned f3=1;f3<8;++f3) {
        begin_case("A07 unsupported immediate funct3");
        check_decode(0xfff00013u|(f3<<12),0x13,0,f3,0,0,0,UINT32_MAX,INS_UNSUPPORTED,0);
        if (f3<6) {
            begin_case("A08 unsupported R funct3");
            check_decode(r_input(0x33,1,f3,31,0,0),0x33,1,f3,31,0,0,0,INS_UNSUPPORTED,0);
        }
    }
    begin_case("A09 valid / zero / valid");
    check_decode(0x40218233u,0x33,4,0,3,2,32,0,INS_SUB,6);
    check_decode(0,0,0,0,0,0,0,0,INS_UNSUPPORTED,0);
    check_decode(0x00000013u,0x13,0,0,0,0,0,0,INS_ADDI,2);

    begin_case("A10 SUB with an extra funct7 bit is unsupported");
    check_decode(0x42218233u,0x33,4,0,3,2,0x21,0,INS_UNSUPPORTED,0);
}
