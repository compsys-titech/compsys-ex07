#ifndef EX07_CHECKS_H
#define EX07_CHECKS_H
#include "compsys.h"

void begin_group(const char *name);
void begin_case(const char *id);
void equal_value(const char *field, uint32_t expected, uint32_t actual);
void equal_count(const char *field, size_t expected, size_t actual);
int finish_group(void);
void compare_state(const Processor *expected, const Processor *actual);
void seed_state(Processor *cpu);
void test_parts(void);
void test_control(void);
void test_processor(void);
void student_cases(void);
void check_student_step(const char *id, uint32_t inst, unsigned first, uint32_t value1,
                       unsigned second, uint32_t value2, unsigned rd, uint32_t result);
int fetch_error(const char *scenario);
void observe_fetch(void);
void observe_decode(void);
void observe_step(void);
void observe_run(void);
#endif
