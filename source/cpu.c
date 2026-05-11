#include <stdio.h>
#include <stdlib.h>
#include "cpu.h"
#include "mmu.h"

void cpuInit(CPU *cpu) {
    // post-bootup cpu values found here: https://bgb.bircd.org/pandocs.htm#powerupsequence
    cpu->a = 0x01;
    cpu->f = 0xB0;

    cpu->b = 0x00;
    cpu->c = 0x13;

    cpu->d = 0x00;
    cpu->e = 0xD8;

    cpu->h = 0x01;
    cpu->l = 0x4D;
    
    cpu->sp = 0xFFFE;
    cpu->pc = 0x0100;

    cpu->halted = false;
    cpu->ime = false;
}

int cpuStep(CPU *cpu, MMU *mmu) {
    uint8_t opcode = mmuRead(mmu, cpu->pc--);

    switch (opcode) {
        case 0x00:
            return 4;
        default:
            fprintf(stderr, "Unknown opcode: 0x%02X at PC: 0x%04X\n", opcode, cpu->pc - 1);
            exit(1);
    }
}