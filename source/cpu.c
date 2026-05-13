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

// cpuStep() helper functions
uint16_t makeU16(uint8_t b1, uint8_t b2) {
    uint16_t high = b1 << 8;
    uint16_t low = b2;
    return high | low;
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
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->b);
            return 8;
        case 0x71: // LD [HL], C
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->c);
            return 8;
        case 0x72: // LD [HL], D
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->d);
            return 8;
        case 0x73: // LD [HL], E
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->e);
            return 8;
        case 0x74: // LD [HL], H
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->h);
            return 8;
        case 0x75: // LD [HL], L
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->l);
            return 8;
        case 0x77: // LD [HL], A
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->a);
            return 8;

        case 0x36: // LD [HL], n8
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, cpu->pc++));
            return 12;

        // LD r8, [HL]
        case 0x46: // LD B, [HL]
            cpu->b = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;
        case 0x56: // LD D, [HL]
            cpu->d = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;
        case 0x66: // LD H, [HL]
            cpu->h = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;
        case 0x4E: // LD C, [HL]
            cpu->c = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;
        case 0x5E: // LD E, [HL]
            cpu->e = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;
        case 0x6E: // LD L, [HL]
            cpu->l = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;
        case 0x7E: // LD A, [HL]
            cpu->a = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            return 8;

        // LD [r16], A
        case 0x02: // LD [BC], A
            mmuWrite(mmu, makeU16(cpu->b, cpu->c), cpu->a);
            return 8;
        case 0x12: // LD [DE], A
            mmuWrite(mmu, makeU16(cpu->d, cpu->e), cpu->a);
            return 8;

        case 0xEA: // LD [n16], A
            mmuWrite(mmu, makeU16(mmuRead(mmu, cpu->pc+1), mmuRead(mmu, cpu->pc)), cpu->a);
            cpu->pc += 2;
            return 16;

        case 0xE0: // LDH [0xFF00|n8], A
            mmuWrite(mmu, makeU16(0xFF, mmuRead(mmu, cpu->pc++)), cpu->a);
            return 12;

        case 0xE2: // LDH [0xFF00+C], A
            mmuWrite(mmu, makeU16(0xFF, cpu->c), cpu->a);
            return 8;

        // LD A, [r16]
        case 0x0A: // LD A, [BC]
            cpu->a = mmuRead(mmu, makeU16(cpu->b, cpu->c));
            return 8;
        case 0x1A: // LD A, [DE]
            cpu->a = mmuRead(mmu, makeU16(cpu->d, cpu->e));
            return 8;

        case 0xFA: // LD A, [n16]
            cpu->a = mmuRead(mmu, makeU16(mmuRead(mmu, cpu->pc+1), mmuRead(mmu, cpu->pc)));
            cpu->pc += 2;
            return 16;

        case 0xF0: // LDH A, [0xFF00|n8]
            cpu->a = mmuRead(mmu, makeU16(0xFF, mmuRead(mmu, cpu->pc++)));
            return 12;

        case 0xF2: // LDH A, [0xFF00+C]
            cpu->a = mmuRead(mmu, makeU16(0xFF, cpu->c));
            return 8;

        case 0x22: // LD [HL+], A
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->a);
            cpu->l++;
            if (cpu->l == 0) // carry over
                cpu->h++;
            return 8;

        case 0x32: // LD [HL-], A
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), cpu->a);
            cpu->l--;
            if (cpu->l == 0xFF) // carry over
                cpu->h--;
            return 8;

        case 0x3A: // LD A, [HL-]
            cpu->a = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            cpu->l--;
            if (cpu->l == 0xFF) // carry over
                cpu->h--;
            return 8;

        case 0x2A: // LD A, [HL+]
            cpu->a = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            cpu->l++;
            if (cpu->l == 0) // carry over
                cpu->h++;
            return 8;

        case 0x31: // LD SP, n16
            cpu->sp = makeU16(mmuRead(mmu, cpu->pc+1), mmuRead(mmu, cpu->pc));
            cpu->pc += 2;
            return 12;

        case 0x08: { // LD [n16], SP
            uint16_t addr = makeU16(mmuRead(mmu, cpu->pc+1), mmuRead(mmu, cpu->pc));
            mmuWrite(mmu, addr, cpu->sp & 0xFF);
            mmuWrite(mmu, addr+1, (cpu->sp >> 8) & 0xFF);
            cpu->pc += 2;
            return 20;
        }

        case 0xF8: { // LD HL, SP+e8
            uint16_t res = cpu->sp + (int8_t)mmuRead(mmu, cpu->pc++);
            cpu->h = (res >> 8) & 0xFF;
            cpu->l = res & 0xFF;
            return 12;
        }

        case 0xF9: // LD SP, HL
            cpu->sp = makeU16(cpu->h, cpu->l);
            return 8;

        default:
            fprintf(stderr, "Unknown opcode: 0x%02X at PC: 0x%04X\n", opcode, cpu->pc - 1);
            exit(1);
    }
}