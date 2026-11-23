#ifndef EX07_PROGRAM_H
#define EX07_PROGRAM_H
#include <stdint.h>
/* Observation program on slide 33. Load at INST_MEM_START, x0..x31 initially zero. */
static const uint32_t example_program[] = {
    0x00500093u, 0x00300113u, 0x002081b3u, 0x40218233u,
    0x0041f2b3u, 0x00226333u, 0xfff30313u
};
#endif
