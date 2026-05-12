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
    uint8_t opcode = mmuRead(mmu, cpu->pc++);

    switch (opcode) {
        case 0x00: // NOP
            return 4;

        case 0x76: // HALT
            cpu->halted = true;
            return 4;

        // LD r8, r8
        case 0x40: // LD B, B
            return 4;
        case 0x41: // LD B, C
            cpu->b = cpu->c;
            return 4;
        case 0x42: // LD B, D
            cpu->b = cpu->d;
            return 4;
        case 0x43: // LD B, E
            cpu->b = cpu->e;
            return 4;
        case 0x44: // LD B, H
            cpu->b = cpu->h;
            return 4;
        case 0x45: // LD B, L
            cpu->b = cpu->l;
            return 4;
        case 0x47: // LD B, A
            cpu->b = cpu->a;
            return 4;
        case 0x48: // LD C, B
            cpu->c = cpu->b;
            return 4;
        case 0x49: // LD C, C
            return 4;
        case 0x4A: // LD C, D
            cpu->c = cpu->d;
            return 4;
        case 0x4B: // LD C, E
            cpu->c = cpu->e;
            return 4;
        case 0x4C: // LD C, H
            cpu->c = cpu->h;
            return 4;
        case 0x4D: // LD C, L
            cpu->c = cpu->l;
            return 4;
        case 0x4F: // LD C, A
            cpu->c = cpu->a;
            return 4;
        case 0x50: // LD D, B
            cpu->d = cpu->b;
            return 4;
        case 0x51: // LD D, C
            cpu->d = cpu->c;
            return 4;
        case 0x52: // LD D, D
            return 4;
        case 0x53: // LD D, E
            cpu->d = cpu->e;
            return 4;
        case 0x54: // LD D, H
            cpu->d = cpu->h;
            return 4;
        case 0x55: // LD D, L
            cpu->d = cpu->l;
            return 4;
        case 0x57: // LD D, A
            cpu->d = cpu->a;
            return 4;
        case 0x58: // LD E, B
            cpu->e = cpu->b;
            return 4;
        case 0x59: // LD E, C
            cpu->e = cpu->c;
            return 4;
        case 0x5A: // LD E, D
            cpu->e = cpu->d;
            return 4;
        case 0x5B: // LD E, E
            return 4;
        case 0x5C: // LD E, H
            cpu->e = cpu->h;
            return 4;
        case 0x5D: // LD E, L
            cpu->e = cpu->l;
            return 4;
        case 0x5F: // LD E, A
            cpu->e = cpu->a;
            return 4;
        case 0x60: // LD H, B
            cpu->h = cpu->b;
            return 4;
        case 0x61: // LD H, C
            cpu->h = cpu->c;
            return 4;
        case 0x62: // LD H, D
            cpu->h = cpu->d;
            return 4;
        case 0x63: // LD H, E
            cpu->h = cpu->e;
            return 4;
        case 0x64: // LD H, H
            return 4;
        case 0x65: // LD H, L
            cpu->h = cpu->l;
            return 4;
        case 0x67: // LD H, A
            cpu->h = cpu->a;
            return 4;
        case 0x68: // LD L, B
            cpu->l = cpu->b;
            return 4;
        case 0x69: // LD L, C
            cpu->l = cpu->c;
            return 4;
        case 0x6A: // LD L, D
            cpu->l = cpu->d;
            return 4;
        case 0x6B: // LD L, E
            cpu->l = cpu->e;
            return 4;
        case 0x6C: // LD L, H
            cpu->l = cpu->h;
            return 4;
        case 0x6D: // LD L, L
            return 4;
        case 0x6F: // LD L, A
            cpu->l = cpu->a;
            return 4;
        case 0x78: // LD A, B
            cpu->a = cpu->b;
            return 4;
        case 0x79: // LD A, C
            cpu->a = cpu->c;
            return 4;
        case 0x7A: // LD A, D
            cpu->a = cpu->d;
            return 4;
        case 0x7B: // LD A, E
            cpu->a = cpu->e;
            return 4;
        case 0x7C: // LD A, H
            cpu->a = cpu->h;
            return 4;
        case 0x7D: // LD A, L
            cpu->a = cpu->l;
            return 4;
        case 0x7F: // LD A, A
            return 4;
        
        // LD r8, n8
        case 0x06: // LD B, n8
            cpu->b = mmuRead(mmu, cpu->pc++);
            return 8;
        case 0x16: // LD D, n8
            cpu->d = mmuRead(mmu, cpu->pc++);
            return 8;
        case 0x26: // LD H, n8
            cpu->h = mmuRead(mmu, cpu->pc++);
            return 8;
        case 0x0E: // LD C, n8
            cpu->c = mmuRead(mmu, cpu->pc++);
            return 8;
        case 0x1E: // LD E, n8
            cpu->e = mmuRead(mmu, cpu->pc++);
            return 8;
        case 0x2E: // LD L, n8
            cpu->l = mmuRead(mmu, cpu->pc++);
            return 8;
        case 0x3E: // LD A, n8
            cpu->a = mmuRead(mmu, cpu->pc++);
            return 8;

        // LD r16, n16
        case 0x01: // LD BC, n16
            cpu->c = mmuRead(mmu, cpu->pc++);
            cpu->b = mmuRead(mmu, cpu->pc++);
            return 12;
        case 0x11: // LD DE, n16
            cpu->e = mmuRead(mmu, cpu->pc++);
            cpu->d = mmuRead(mmu, cpu->pc++);
            return 12;
        case 0x21: // LD HL, n16
            cpu->l = mmuRead(mmu, cpu->pc++);
            cpu->h = mmuRead(mmu, cpu->pc++);
            return 12;

        // LD [HL], r8
        case 0x70: // LD [HL], B
            

        // LD [HL], n8


        // LD r8, [HL]


        // LD [r16], A


        // LD [n16], A


        // LDH [0xFF00|n8], A


        // LDH [0xFF00+C], A


        // LD A, [r16]


        // LD A, [n16]


        // LDH A, [0xFF00|n8]


        // LDH A, [0xFF00+C]


        // LD [HL+], A


        // LD [HL-], A


        // LD A, [HL-]


        // LD A, [HL+]


        // LD SP, n16


        // LD [n16], SP


        // LD HL, SP+e8


        // LD SP, HL

        default:
            fprintf(stderr, "Unknown opcode: 0x%02X at PC: 0x%04X\n", opcode, cpu->pc - 1);
            exit(1);
    }
}