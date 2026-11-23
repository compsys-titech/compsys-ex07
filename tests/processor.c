#include "checks.h"
#include "../examples/program.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t count;
    StepTrace entries[8];
} TraceLog;

static void collect(const StepTrace *trace, void *arg)
{
    TraceLog *log=arg;
    if (log->count<8) log->entries[log->count]=*trace;
    ++log->count;
}

static void expect_stop(Processor *cpu, uint32_t inst)
{
    Processor before=*cpu;
    StepTrace t={0};
    t.src1=t.src2=t.result=t.rd_after=0x5a5au;
    equal_value("rejected",CPU_UNSUPPORTED,processor_step(cpu,&t));
    equal_value("inst",inst,t.inst);
    equal_value("before",before.pc.val,t.pc_before);
    equal_value("after",before.pc.val,t.pc_after);
    equal_value("valid",false,t.decoded.valid);
    equal_value("kind",INS_UNSUPPORTED,t.decoded.kind);
    equal_value("reg_write",false,t.decoded.reg_write);
    equal_value("unused src1",0,t.src1); equal_value("unused src2",0,t.src2);
    equal_value("unused result",0,t.result); equal_value("unused rd_after",0,t.rd_after);
    compare_state(&before,cpu);
}

void test_processor(void)
{
    Processor cpu;
    const struct {
        const char *id;
        uint32_t inst;
        unsigned r1, r2, rd;
        uint32_t v1, v2, selected, result;
    } singles[]={
        {"B01 add wraps, rd=rs1",0x001f8fb3u,31,1,31,UINT32_MAX,1,1,0},
        {"B02 sub wraps, rd=rs2",0x401f80b3u,31,1,1,0,1,1,UINT32_MAX},
        {"B03 shared source",0x01ff8fb3u,31,31,31,0x80000000u,0x80000000u,0x80000000u,0},
        {"B04 and",0x001fff33u,31,1,30,0xaaaa5555u,0x0ff00ff0u,0x0ff00ff0u,0x0aa00550u},
        {"B05 or",0x001fef33u,31,1,30,0xaaaa5555u,0x0ff00ff0u,0x0ff00ff0u,0xaffa5ff5u},
        {"B06 addi min",0x800f8f93u,31,0,31,0x80000000u,0,0xfffff800u,0x7ffff800u},
        {"B07 addi max",0x7ff00093u,0,0,1,0,0,2047,2047},
        {"B08 addi zero to x0",0x00000013u,0,0,0,0,0,0,0},
        {"B09 result discarded by x0",0xfff08013u,1,0,0,8,0,UINT32_MAX,7}
    };
    for (size_t i=0;i<sizeof singles/sizeof singles[0];++i) {
        begin_case(singles[i].id);
        seed_state(&cpu);
        cpu.rf.r[singles[i].r1].val=singles[i].v1;
        cpu.rf.r[singles[i].r2].val=singles[i].v2;
        cpu.im.mem[0]=singles[i].inst;
        Processor expected=cpu;
        expected.pc.val+=4u;
        if (singles[i].rd) expected.rf.r[singles[i].rd].val=singles[i].result;
        StepTrace t={0};
        equal_value("step",CPU_OK,processor_step(&cpu,&t));
        equal_value("before",INST_MEM_START,t.pc_before);
        equal_value("instruction",singles[i].inst,t.inst);
        equal_value("after",expected.pc.val,t.pc_after);
        equal_value("rs1 value",singles[i].v1,t.src1);
        equal_value("selected",singles[i].selected,t.src2);
        equal_value("result",singles[i].result,t.result);
        equal_value("rd number",singles[i].rd,t.decoded.rd);
        equal_value("updated rd",expected.rf.r[singles[i].rd].val,t.rd_after);
        compare_state(&expected,&cpu);
    }
    const uint32_t bad[]={0,0x022081b3u,0x00109113u,0x0000006fu};
    for (size_t i=0;i<sizeof bad/sizeof bad[0];++i) {
        begin_case("B10 unsupported as first instruction");
        seed_state(&cpu); cpu.im.mem[0]=bad[i]; expect_stop(&cpu,bad[i]);
    }
    seed_state(&cpu); cpu.pc.val=INST_MEM_START-4u;
    Processor expected=cpu;
    TraceLog log={0};
    begin_case("B11 zero count at invalid address");
    RunResult r=processor_run(&cpu,0,collect,&log);
    equal_count("completed",0,r.completed); equal_value("reason",CPU_OK,r.reason);
    equal_count("callback",0,log.count); compare_state(&expected,&cpu);

    processor_init(&cpu);
    for (size_t i=0;i<7;++i) cpu.im.mem[i]=example_program[i];
    expected=cpu;
    const unsigned rd[]={1,2,3,4,5,6,6};
    const uint32_t src1[]={0,0,5,8,8,5,7}, src2[]={5,3,3,3,5,3,UINT32_MAX};
    const uint32_t result[]={5,3,8,5,0,7,6};
    for (unsigned i=0;i<7;++i) {
        begin_case("B12 dependent program, one successful step");
        StepTrace t={0};
        equal_value("step",CPU_OK,processor_step(&cpu,&t));
        equal_value("old pc",expected.pc.val,t.pc_before);
        expected.pc.val+=4u; expected.rf.r[rd[i]].val=result[i];
        equal_value("pc_after",expected.pc.val,t.pc_after);
        equal_value("inst",example_program[i],t.inst);
        equal_value("src1",src1[i],t.src1); equal_value("src2",src2[i],t.src2);
        equal_value("alu",result[i],t.result); equal_value("written",result[i],t.rd_after);
        compare_state(&expected,&cpu);
    }

    Processor other;
    seed_state(&cpu); cpu.im.mem[0]=example_program[0]; cpu.im.mem[1]=0;
    cpu.im.mem[2]=example_program[1];
    seed_state(&other); other.pc.val=INST_MEM_START+4092u; other.im.mem[1023]=0x00000013u;
    expected=cpu;
    begin_case("B13 stop mid-run; keep prior writes, do not execute successor");
    r=processor_run(&cpu,3,collect,&log);
    equal_count("completed",1,r.completed); equal_value("reason",CPU_UNSUPPORTED,r.reason);
    equal_count("events",2,log.count);
    equal_value("success event",example_program[0],log.entries[0].inst);
    equal_value("failure event",0,log.entries[1].inst);
    equal_value("failed at pc",INST_MEM_START+4u,log.entries[1].pc_after);
    expected.pc.val+=4u; expected.rf.r[1].val=5;
    compare_state(&expected,&cpu);

    begin_case("B14 last word, exact limit, separate CPU, optional sink");
    Processor other_expected=other; other_expected.pc.val+=4u;
    r=processor_run(&other,1,NULL,NULL);
    equal_count("completed",1,r.completed); equal_value("reason",CPU_OK,r.reason);
    compare_state(&other_expected,&other); compare_state(&expected,&cpu);

    begin_case("B15 resume at same unsupported word");
    log=(TraceLog){0};
    r=processor_run(&cpu,1,collect,&log);
    equal_count("completed",0,r.completed); equal_value("reason",CPU_UNSUPPORTED,r.reason);
    equal_count("events",1,log.count); compare_state(&expected,&cpu);
    begin_case("B16 resume after explicit replacement");
    cpu.im.mem[1]=example_program[1]; expected.im.mem[1]=example_program[1];
    expected.rf.r[2].val=3; expected.pc.val+=4u;
    r=processor_run(&cpu,1,NULL,NULL);
    equal_count("completed",1,r.completed); equal_value("reason",CPU_OK,r.reason);
    compare_state(&expected,&cpu); compare_state(&other_expected,&other);
}

/* exit(10) does not return. This hook inspects still-live static storage. */
static Processor fault_cpu, fault_expected;
static void check_at_exit(void)
{
    begin_group("fetch-state"); begin_case("B17 invalid fetch preserves state");
    compare_state(&fault_expected,&fault_cpu);
    int rc=finish_group();
    fflush(stdout);
    if (rc) _Exit(rc);
}

int fetch_error(const char *scenario)
{
    seed_state(&fault_cpu);
    if (!strcmp(scenario,"below")) fault_cpu.pc.val=INST_MEM_START-4u;
    else if (!strcmp(scenario,"align")) fault_cpu.pc.val=INST_MEM_START+2u;
    else if (!strcmp(scenario,"above")) fault_cpu.pc.val=INST_MEM_START+4096u;
    else if (!strcmp(scenario,"next")) {
        fault_cpu.pc.val=INST_MEM_START+4092u;
        fault_cpu.im.mem[1023]=0x00000013u;
        RunResult r=processor_run(&fault_cpu,1,NULL,NULL);
        if (r.completed!=1 || r.reason!=CPU_OK || fault_cpu.pc.val!=INST_MEM_START+4096u) return 5;
    } else return 2;
    fault_expected=fault_cpu;
    if (atexit(check_at_exit)) return 7;
    StepTrace trace={0};
    (void)processor_step(&fault_cpu,&trace);
    fputs("[FAIL] invalid fetch returned\n", stderr);
    return 5;
}

void check_student_step(const char *id, uint32_t inst, unsigned first, uint32_t value1,
                       unsigned second, uint32_t value2, unsigned rd, uint32_t result)
{
    Processor cpu;
    StepTrace trace = {0};
    begin_case(id);
    if (first >= 32 || second >= 32 || rd >= 32 ||
        (!first && value1) || (!second && value2) || (first == second && value1 != value2)) {
        equal_value("valid test inputs", 1, 0);
        return;
    }
    seed_state(&cpu);
    cpu.rf.r[first].val = value1;
    cpu.rf.r[second].val = value2;
    inst_memory_set_inst(&cpu.im, INST_MEM_START, inst);
    Processor expected = cpu;
    expected.pc.val += 4u;
    if (rd) expected.rf.r[rd].val = result;
    equal_value("status", CPU_OK, processor_step(&cpu, &trace));
    equal_value("result", result, trace.result);
    equal_value("rd", rd, trace.decoded.rd);
    equal_value("rd_after", expected.rf.r[rd].val, trace.rd_after);
    compare_state(&expected, &cpu);
}
