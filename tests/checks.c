#include "checks.h"
#include <inttypes.h>
#include <stdio.h>

static const char *group, *current;
static unsigned cases, failures, comparisons;
static bool case_failed;

void begin_group(const char *name)
{
    group = name;
    cases = failures = comparisons = 0;
}

void begin_case(const char *id)
{
    current = id;
    ++cases;
    case_failed = false;
}

static void compare(const char *field, uintmax_t expected, uintmax_t actual, size_t index)
{
    ++comparisons;
    if (expected != actual && !case_failed) {
        printf("[FAIL] %s %s[%zu] expected=0x%" PRIxMAX " actual=0x%" PRIxMAX "\n",
               current, field, index, expected, actual);
        ++failures;
        case_failed = true;
    }
}

void equal_value(const char *field, uint32_t expected, uint32_t actual)
{
    compare(field, expected, actual, 0);
}

void equal_count(const char *field, size_t expected, size_t actual)
{
    compare(field, expected, actual, 0);
}

void compare_state(const Processor *expected, const Processor *actual)
{
    compare("pc", expected->pc.val, actual->pc.val, 0);
    for (unsigned i = 0; i < 32; ++i)
        compare("x", expected->rf.r[i].val, actual->rf.r[i].val, i);
    for (unsigned i = 0; i < COMPSYS_MEMORY_WORDS; ++i) {
        compare("im", expected->im.mem[i], actual->im.mem[i], i);
        compare("dm", expected->dm.mem[i], actual->dm.mem[i], i);
    }
}

void seed_state(Processor *cpu)
{
    processor_init(cpu);
    for (unsigned i = 1; i < 32; ++i)
        cpu->rf.r[i].val = UINT32_C(0x10305070) + i;
    for (unsigned i = 0; i < COMPSYS_MEMORY_WORDS; ++i) {
        cpu->im.mem[i] = UINT32_C(0x12000000) + i;
        cpu->dm.mem[i] = UINT32_C(0xfedc0000) - i;
    }
}

int finish_group(void)
{
    printf("COUNTS %s cases=%u comparisons=%u\n", group, cases, comparisons);
    printf("RESULT %s %s cases=%u failures=%u\n", group, failures ? "FAIL" : "PASS", cases, failures);
    return failures ? 5 : 0;
}
