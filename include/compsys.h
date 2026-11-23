#ifndef COMPSYS_H
#define COMPSYS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef bool Signal;
typedef struct { Signal bit[32]; } Word;
void word_set_value(Word *w, uint32_t value);
uint32_t word_get_value(Word w);
#define COMPSYS_MEMORY_WORDS 1024u
#define INST_MEM_START UINT32_C(0x00400000)
#define DATA_MEM_START UINT32_C(0x10010000)
typedef struct { uint32_t val; } Register;
typedef struct { Register r[32]; } RegisterFile;
typedef struct { uint32_t mem[COMPSYS_MEMORY_WORDS]; } InstMemory;
typedef struct { uint32_t mem[COMPSYS_MEMORY_WORDS]; } DataMemory;
void register_run(Register *reg, Signal wctl, Word wdata, Word *rdata);
void decoder5(Signal a[5], Word *b);
void mux32(Word ins[32], Signal ctls[5], Word *out);
void register_file_run(RegisterFile *rf, Signal register_write,
    Signal read1[5], Signal read2[5], Signal write1[5], Word wdata,
    Word *rdata1, Word *rdata2);
void register_set_value(Register *reg, uint32_t value);
uint32_t register_get_value(const Register *reg);
void inst_memory_run(InstMemory *im, Word addr, Word *inst);
void data_memory_run(DataMemory *dm, Signal mem_write, Signal mem_read,
    Word addr, Word wdata, Word *rdata);
void inst_memory_set_inst(InstMemory *im, uint32_t addr, uint32_t inst);
uint32_t checked_memory_index(uint32_t address, uint32_t base, const char *component);
void checked_data_memory_control(Signal mem_write, Signal mem_read);

void and_gate(Signal a, Signal b, Signal *out);
void or_gate(Signal a, Signal b, Signal *out);
void not_gate(Signal a, Signal *out);
void nand_example(Signal a, Signal b, Signal *out);
void mux2(Signal d0, Signal d1, Signal select, Signal *out);
/* Control order follows the diagram: s1 is high, s0 is low. */
void mux4(Signal d0, Signal d1, Signal d2, Signal d3,
          Signal s1, Signal s0, Signal *out);

void xor_circuit(Signal a, Signal b, Signal *out);
void full_adder(Signal a, Signal b, Signal cin, Signal *sum, Signal *cout);
void rca(Word a, Word b, Signal carry_in, Word *sum, Signal *carry_out);
void alu1(const Signal op[3], Signal a, Signal b, Signal cin,
          Signal *s, Signal *cout);
void alu32(const Signal op[3], Word a, Word b, Word *s);

/* Fifth- and sixth-exercise components above. New exercise interfaces below. */
typedef struct {
    Register pc;
    RegisterFile rf;
    InstMemory im;
    DataMemory dm;
} Processor;

typedef enum { INS_UNSUPPORTED, INS_ADD, INS_SUB, INS_AND, INS_OR, INS_ADDI } Instruction;
typedef struct {
    unsigned opcode, rd, funct3, rs1, rs2, funct7;
    uint32_t imm;
    Signal alu_src, alu_op[2], write_candidate;
    Signal op[3], valid, reg_write;
    Instruction kind;
} Decoded;

typedef enum { CPU_OK, CPU_UNSUPPORTED } CpuStatus;
typedef struct {
    uint32_t pc_before, inst, pc_after;
    Decoded decoded;
    uint32_t src1, src2, result, rd_after;
} StepTrace;
typedef void (*TraceSink)(const StepTrace *trace, void *context);
typedef struct { size_t completed; CpuStatus reason; } RunResult;

/* Setup and observation; the execution path must use the components. */
void processor_init(Processor *cpu);
void register_number(unsigned number, Signal select[5]);
Word mux_word(Word low, Word high, Signal select);
const char *instruction_name(Instruction kind);

Word pc_read(Register *pc);
Word pc_plus4(Word current);
void pc_write(Register *pc, Word next);
Decoded decode_instruction(uint32_t inst);
CpuStatus processor_step(Processor *cpu, StepTrace *trace);
RunResult processor_run(Processor *cpu, size_t count, TraceSink sink, void *context);
#endif
