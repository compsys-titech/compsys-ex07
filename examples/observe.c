#include "checks.h"
#include "program.h"
#include <inttypes.h>
#include <stdio.h>

static void show_control(const Decoded *d)
{
    printf(" kind=%s opcode=%02x rd=%u rs1=%u rs2=%u funct3=%u funct7=%02x"
           " imm=%08" PRIx32 " ALUSrc=%d ALUOp=%d%d candidate=%d op=%d%d%d valid=%d RegWrite=%d",
           instruction_name(d->kind),d->opcode,d->rd,d->rs1,d->rs2,d->funct3,d->funct7,d->imm,
           d->alu_src,d->alu_op[1],d->alu_op[0],d->write_candidate,
           d->op[2],d->op[1],d->op[0],d->valid,d->reg_write);
}

void observe_fetch(void)
{
    Processor cpu;
    processor_init(&cpu);
    for (unsigned i=0;i<3;++i)
        inst_memory_set_inst(&cpu.im,INST_MEM_START+4u*i,example_program[i]);
    for (unsigned i=0;i<3;++i) {
        Word current=pc_read(&cpu.pc), inst, next=pc_plus4(current);
        inst_memory_run(&cpu.im,current,&inst);
        pc_write(&cpu.pc,next);
        uint32_t before=word_get_value(current), value=word_get_value(inst);
        uint32_t after=register_get_value(&cpu.pc);
        printf("F%u pc=%08" PRIx32 " index=%" PRIu32 " inst=%08" PRIx32 " next=%08" PRIx32 "\n",
               i+1,before,(before-INST_MEM_START)/4u,value,after);
        begin_case("F fetch");
        equal_value("pc",INST_MEM_START+4u*i,before); equal_value("inst",example_program[i],value);
        equal_value("next",INST_MEM_START+4u*(i+1),after);
    }
}

void observe_decode(void)
{
    const uint32_t inputs[]={0x007302b3u,0x40218233u,0x0041f2b3u,0x00226333u,0xfff30293u,0x022081b3u};
    const Instruction kinds[]={INS_ADD,INS_SUB,INS_AND,INS_OR,INS_ADDI,INS_UNSUPPORTED};
    for (unsigned i=0;i<6;++i) {
        Decoded d=decode_instruction(inputs[i]);
        printf("D%u inst=%08" PRIx32,i+1,inputs[i]); show_control(&d); putchar('\n');
        begin_case("D decoded kind"); equal_value("kind",kinds[i],d.kind);
    }
}

typedef struct {unsigned count; const uint32_t *results; size_t limit;} Observation;
static void show_trace(const StepTrace *t, void *context)
{
    Observation *obs=context;
    unsigned i=obs->count++;
    printf("T%u pc=%08" PRIx32 " inst=%08" PRIx32,i+1,t->pc_before,t->inst);
    show_control(&t->decoded);
    printf(" src1=%08" PRIx32 " src2=%08" PRIx32 " alu=%08" PRIx32
           " rd_after=%08" PRIx32 " next=%08" PRIx32 "\n",
           t->src1,t->src2,t->result,t->rd_after,t->pc_after);
    begin_case("T trace");
    if (i>=obs->limit) { equal_value("unexpected event",0,1); return; }
    equal_value("rd_after",obs->results[i],t->rd_after);
    equal_value("alu",obs->results[i],t->result);
    equal_value("pc_after",INST_MEM_START+4u*(i+1),t->pc_after);
}

void observe_step(void)
{
    Processor cpu;
    processor_init(&cpu); register_set_value(&cpu.rf.r[6],8);
    inst_memory_set_inst(&cpu.im,INST_MEM_START,0xfff30293u);
    StepTrace t={0};
    CpuStatus status=processor_step(&cpu,&t);
    const uint32_t expected[]={7}; Observation obs={0,expected,1};
    show_trace(&t,&obs);
    begin_case("step state"); equal_value("status",CPU_OK,status);
    equal_value("x5",7,register_get_value(&cpu.rf.r[5]));
    equal_value("x6",8,register_get_value(&cpu.rf.r[6]));
}

void observe_run(void)
{
    Processor cpu;
    processor_init(&cpu);
    for (unsigned i=0;i<7;++i) inst_memory_set_inst(&cpu.im,INST_MEM_START+4u*i,example_program[i]);
    const uint32_t expected[]={5,3,8,5,0,7,6};
    Observation obs={0,expected,7};
    RunResult r=processor_run(&cpu,7,show_trace,&obs);
    printf("completed=%zu reason=%s pc=%08" PRIx32 " x6=%" PRIu32 " x7=%" PRIu32 "\n",
           r.completed,r.reason==CPU_OK?"count":"unsupported",register_get_value(&cpu.pc),
           register_get_value(&cpu.rf.r[6]),register_get_value(&cpu.rf.r[7]));
    begin_case("run final state");
    equal_count("completed",7,r.completed); equal_value("events",7,obs.count);
    equal_value("reason",CPU_OK,r.reason); equal_value("x6",6,cpu.rf.r[6].val);
    equal_value("x7",0,cpu.rf.r[7].val); equal_value("pc",0x0040001cu,cpu.pc.val);
}
