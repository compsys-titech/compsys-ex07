#include "checks.h"

/* TODO-BEGIN STUDENT_CASES */
/* Add cases or static helpers here. Register numbers are 0..31.
   Give each case a distinct ID and calculate its expected result before running. */
void student_cases(void)
{
    /* addi x5,x6,-1 with x6=8: x5 becomes 7. */
    check_student_step("S01", 0xfff30293u, 6, 8, 0, 0, 5, 7);
}
/* TODO-END STUDENT_CASES */
