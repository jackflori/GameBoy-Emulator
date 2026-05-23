#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>
#include "mmu.h"

#define Z_FLAG 0x80 // zero flag
#define N_FLAG 0x40 // subtract flag
#define H_FLAG 0x20 // half-carry flag
#define C_FLAG 0x10 // carry flag

typedef struct cpu CPU;

struct cpu {
    // general purpose registers
    uint8_t a;
    uint8_t f; // flags (upper nibble)

    uint8_t b;
    uint8_t c;

    uint8_t d;
    uint8_t e;

    uint8_t h;
    uint8_t l;


    uint16_t sp; // stack pointer
    uint16_t pc; // program counter

    bool halted;
    bool haltBug;
    bool stopped;
    bool ime; // interrupt master enable
};

void cpuInit(CPU *cpu); 
int handleInterrupts(CPU *cpu, MMU *mmu);
uint16_t makeU16(uint8_t highByte, uint8_t lowByte);
uint8_t rlc(CPU *cpu, uint8_t byte);
uint8_t rrc(CPU *cpu, uint8_t byte);
uint8_t rl(CPU *cpu, uint8_t byte);
uint8_t rr(CPU *cpu, uint8_t byte);
uint8_t sla(CPU *cpu, uint8_t byte);
uint8_t sra(CPU *cpu, uint8_t byte);
uint8_t srl(CPU *cpu, uint8_t byte);
uint8_t swap(CPU *cpu, uint8_t byte); 
int cpuStep(CPU *cpu, MMU *mmu);

#endif