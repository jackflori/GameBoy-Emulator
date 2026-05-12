#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#define Z_FLAG 0x80
#define N_FLAG 0x40
#define H_FLAG 0x20
#define C_FLAG 0x10

typedef struct cpu CPU;

struct cpu {
    // general purpose registers
    uint8_t a;
    uint8_t f; // flags

    uint8_t b;
    uint8_t c;

    uint8_t d;
    uint8_t e;

    uint8_t h;
    uint8_t l;


    uint16_t sp; // stack pointer
    uint16_t pc; // program counter

    bool halted;
    bool ime; // interrupt master enable
};

void cpuInit(CPU *cpu); 
int cpuStep(CPU *cpu, MMU *mmu);

#endif