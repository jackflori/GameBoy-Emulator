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
    cpu->haltBug = false;
    cpu->stopped = false;
    cpu->ime = false;
}

int handleInterrupts(CPU *cpu, MMU *mmu) {
    uint8_t pending = mmuRead(mmu, 0xFF0F) & mmu->ie;
    if (pending == 0) return 0;

    cpu->halted = false;      // wake from halt whenever anything is pending...
    cpu->stopped = false;     // ...and wake from stop...
    if (!cpu->ime) return 0;  // ...but only jump to handler if IME is on

    for (int i = 0; i < 5; i++) {
        if ((pending & (1 << i)) > 0) {
            cpu->ime = false;
            mmuWrite(mmu, 0xFF0F, mmuRead(mmu, 0xFF0F) & ~(1 << i)); // clear bit from interrupt flag
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);
            uint16_t vectors[] = {0x0040, 0x0048, 0x0050, 0x0058, 0x0060};
            cpu->pc = vectors[i];
            return 20; 
        }
    }

    return 0;
}

// opcode helper functions
uint16_t makeU16(uint8_t highByte, uint8_t lowByte) {
    uint16_t high = highByte << 8;
    uint16_t low = lowByte;
    return high | low;
}

uint8_t rlc(CPU *cpu, uint8_t byte) {
    uint8_t carry = (byte >> 7) & 0x1;
    byte = byte << 1;
    byte |= carry;

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 7 of the byte

    return byte;
}

uint8_t rrc(CPU *cpu, uint8_t byte) {
    uint8_t carry = byte & 0x1;
    byte = byte >> 1;
    byte |= carry << 7;

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 0 of the byte

    return byte;
}

uint8_t rl(CPU *cpu, uint8_t byte) {
    uint8_t carry = (byte >> 7) & 0x1;
    byte = byte << 1;
    byte |= (cpu->f >> 4) & 0x1;

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 7 of the byte

    return byte;
}

uint8_t rr(CPU *cpu, uint8_t byte) {
    uint8_t carry = byte & 0x1;
    byte = byte >> 1;
    byte |= ((cpu->f >> 4) & 0x1) << 7;

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 0 of the byte

    return byte;
}

uint8_t sla(CPU *cpu, uint8_t byte) {
    uint8_t carry = (byte >> 7) & 0x1;
    byte = byte << 1;

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 7 of the byte

    return byte;
}

uint8_t sra(CPU *cpu, uint8_t byte) {
    uint8_t carry = byte & 0x1;
    byte = (int8_t)byte >> 1; // bit 7 is unchanged (arithmetic right-shift)

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 0 of the byte

    return byte;
}

uint8_t srl(CPU *cpu, uint8_t byte) {
    uint8_t carry = byte & 0x1;
    byte = byte >> 1; // bit 7 is always zero (logical right-shift)

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero
    if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 0 of the byte

    return byte;
}

uint8_t swap(CPU *cpu, uint8_t byte) {
    uint8_t lowNibble = byte & 0x0F;
    uint8_t highNibble = byte & 0xF0;
    byte = (lowNibble << 4) | (highNibble >> 4);

    cpu->f = 0;
    if (byte == 0) cpu->f |= Z_FLAG; // set if result is zero

    return byte;
}

int cpuStep(CPU *cpu, MMU *mmu) {
    int iCycles = handleInterrupts(cpu, mmu);
    if (iCycles > 0) return iCycles;
    if (cpu->halted) return 4;

    uint8_t opcode;
    if (cpu->haltBug) {
        cpu->haltBug = false;
        opcode = mmuRead(mmu, cpu->pc); // don't increment PC
    }
    else
        opcode = mmuRead(mmu, cpu->pc++);

    switch (opcode) {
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
            int8_t e8 = (int8_t)mmuRead(mmu, cpu->pc++);
            uint16_t res = cpu->sp + e8;
            cpu->h = (res >> 8) & 0xFF;
            cpu->l = res & 0xFF;

            // flags (low-byte addition)
            cpu->f = 0;
            uint16_t lowFour = (cpu->sp & 0xF) + (e8 & 0xF);
            if (lowFour > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            uint16_t lowByte = (cpu->sp & 0xFF) + (e8 & 0xFF);
            if (lowByte > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            return 12;
        }

        case 0xF9: // LD SP, HL
            cpu->sp = makeU16(cpu->h, cpu->l);
            return 8;

        case 0xE9: // JP HL
            cpu->pc = makeU16(cpu->h, cpu->l);
            return 4;

        case 0xC3: { // JP n16
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);
            cpu->pc = makeU16(highByte, lowByte);
            return 16;
        }

        // JP cc, n16
        case 0xC2: { // JP NZ, n16
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);
            if (!(cpu->f & Z_FLAG)) {
                cpu->pc = makeU16(highByte, lowByte);
                return 16;
            }
            return 12;
        }
        case 0xCA: { // JP Z, n16
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);
            if (cpu->f & Z_FLAG) {
                cpu->pc = makeU16(highByte, lowByte);
                return 16;
            }
            return 12;
        }
        case 0xD2: { // JP NC, n16
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);
            if (!(cpu->f & C_FLAG)) {
                cpu->pc = makeU16(highByte, lowByte);
                return 16;
            }
            return 12;
        }
        case 0xDA: { // JP C, n16
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);
            if (cpu->f & C_FLAG) {
                cpu->pc = makeU16(highByte, lowByte);
                return 16;
            }
            return 12;
        }

        case 0x18: // JR e8
            cpu->pc += (int8_t)mmuRead(mmu, cpu->pc) + 1;
            return 12;

        // JR cc, e8
        case 0x20: // JR NZ, e8
            if (!(cpu->f & Z_FLAG)) {
                cpu->pc += (int8_t)mmuRead(mmu, cpu->pc) + 1;
                return 12;
            }
            cpu->pc++;
            return 8;
        case 0x28: // JR Z, e8
            if (cpu->f & Z_FLAG) {
                cpu->pc += (int8_t)mmuRead(mmu, cpu->pc) + 1;
                return 12;
            }
            cpu->pc++;
            return 8;
        case 0x30: // JR NC, e8
            if (!(cpu->f & C_FLAG)) {
                cpu->pc += (int8_t)mmuRead(mmu, cpu->pc) + 1;
                return 12;
            }
            cpu->pc++;
            return 8;
        case 0x38: // JR C, e8
            if (cpu->f & C_FLAG) {
                cpu->pc += (int8_t)mmuRead(mmu, cpu->pc) + 1;
                return 12;
            }
            cpu->pc++;
            return 8;
            
        case 0xCD: { // CALL [n16]
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);

            // save current position before the jump
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = makeU16(highByte, lowByte);
            return 24;
        }

        // CALL cc [n16]
        case 0xC4: { // CALL NZ [n16]
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);

            if (!(cpu->f & Z_FLAG)) {
                // save current position before the jump
                mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
                mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

                cpu->pc = makeU16(highByte, lowByte);
                return 24;
            }
            return 12;
        }
        case 0xCC: { // CALL Z [n16]
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);

            if (cpu->f & Z_FLAG) {
                // save current position before the jump
                mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
                mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

                cpu->pc = makeU16(highByte, lowByte);
                return 24;
            }
            return 12;
        }
        case 0xD4: { // CALL NC [n16]
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);

            if (!(cpu->f & C_FLAG)) {
                // save current position before the jump
                mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
                mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

                cpu->pc = makeU16(highByte, lowByte);
                return 24;
            }
            return 12;
        }
        case 0xDC: { // CALL C [n16]
            uint8_t lowByte = mmuRead(mmu, cpu->pc++);
            uint8_t highByte = mmuRead(mmu, cpu->pc++);

            if (cpu->f & C_FLAG) {
                // save current position before the jump
                mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
                mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

                cpu->pc = makeU16(highByte, lowByte);
                return 24;
            }
            return 12;
        }

        case 0xC9: { // RET
            uint8_t lowByte = mmuRead(mmu, cpu->sp++);
            uint8_t highByte = mmuRead(mmu, cpu->sp++);
            cpu->pc = makeU16(highByte, lowByte);
            return 16;
        }

        // RET cc
        case 0xC0: { // RET NZ
            if (!(cpu->f & Z_FLAG)) {
                uint8_t lowByte = mmuRead(mmu, cpu->sp++);
                uint8_t highByte = mmuRead(mmu, cpu->sp++);
                cpu->pc = makeU16(highByte, lowByte);
                return 20;
            }
            return 8;
        }
        case 0xC8: { // RET Z
            if (cpu->f & Z_FLAG) {
                uint8_t lowByte = mmuRead(mmu, cpu->sp++);
                uint8_t highByte = mmuRead(mmu, cpu->sp++);
                cpu->pc = makeU16(highByte, lowByte);
                return 20;
            }
            return 8;
        }
        case 0xD0: { // RET NC
            if (!(cpu->f & C_FLAG)) {
                uint8_t lowByte = mmuRead(mmu, cpu->sp++);
                uint8_t highByte = mmuRead(mmu, cpu->sp++);
                cpu->pc = makeU16(highByte, lowByte);
                return 20;
            }
            return 8;
        }
        case 0xD8: { // RET C
            if (cpu->f & C_FLAG) {
                uint8_t lowByte = mmuRead(mmu, cpu->sp++);
                uint8_t highByte = mmuRead(mmu, cpu->sp++);
                cpu->pc = makeU16(highByte, lowByte);
                return 20;
            }
            return 8;
        }

        case 0xD9: { // RETI
            uint8_t lowByte = mmuRead(mmu, cpu->sp++);
            uint8_t highByte = mmuRead(mmu, cpu->sp++);
            cpu->pc = makeU16(highByte, lowByte);
            cpu->ime = true;
            return 16;
        }

        // RST vec
        case 0xC7:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0000;
            return 16;
        case 0xCF:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0008;
            return 16;
        case 0xD7:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0010;
            return 16;
        case 0xDF:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0018;
            return 16;
        case 0xE7:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0020;
            return 16;
        case 0xEF:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0028;
            return 16;
        case 0xF7:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0030;
            return 16;
        case 0xFF:
            mmuWrite(mmu, --cpu->sp, (cpu->pc >> 8) & 0xFF);
            mmuWrite(mmu, --cpu->sp, cpu->pc & 0xFF);

            cpu->pc = 0x0038;
            return 16;

        case 0xF1: // POP AF
            cpu->f = mmuRead(mmu, cpu->sp++) & 0xF0;
            cpu->a = mmuRead(mmu, cpu->sp++);
            return 12;

        // POP r16
        case 0xC1: // POP BC
            cpu->c = mmuRead(mmu, cpu->sp++);
            cpu->b = mmuRead(mmu, cpu->sp++);
            return 12;
        case 0xD1: // POP DE
            cpu->e = mmuRead(mmu, cpu->sp++);
            cpu->d = mmuRead(mmu, cpu->sp++);
            return 12;
        case 0xE1: // POP HL
            cpu->l = mmuRead(mmu, cpu->sp++);
            cpu->h = mmuRead(mmu, cpu->sp++);
            return 12;

        case 0xF5: // PUSH AF
            mmuWrite(mmu, --cpu->sp, cpu->a);
            mmuWrite(mmu, --cpu->sp, cpu->f & 0xF0);
            return 16;

        // PUSH r16
        case 0xC5: // PUSH BC
            mmuWrite(mmu, --cpu->sp, cpu->b);
            mmuWrite(mmu, --cpu->sp, cpu->c);
            return 16;
        case 0xD5: // PUSH DE
            mmuWrite(mmu, --cpu->sp, cpu->d);
            mmuWrite(mmu, --cpu->sp, cpu->e);
            return 16;
        case 0xE5: // PUSH HL
            mmuWrite(mmu, --cpu->sp, cpu->h);
            mmuWrite(mmu, --cpu->sp, cpu->l);
            return 16;
        
        // INC r16
        case 0x03: // INC BC
            cpu->c++;
            if (cpu->c == 0) // carry over
                cpu->b++;
            return 8;
        case 0x13: // INC DE
            cpu->e++;
            if (cpu->e == 0) // carry over
                cpu->d++;
            return 8;
        case 0x23: // INC HL
            cpu->l++;
            if (cpu->l == 0) // carry over
                cpu->h++;
            return 8;

        case 0x33: // INC SP
            cpu->sp++;
            return 8;

        // INC r8
        case 0x04: // INC B
            cpu->b++;

            cpu->f &= C_FLAG;
            if (cpu->b == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->b & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;
        case 0x14: // INC D
            cpu->d++;

            cpu->f &= C_FLAG;
            if (cpu->d == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->d & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;
        case 0x24: // INC H
            cpu->h++;

            cpu->f &= C_FLAG;
            if (cpu->h == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->h & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;
        case 0x0C: // INC C
            cpu->c++;

            cpu->f &= C_FLAG;
            if (cpu->c == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->c & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;
        case 0x1C: // INC E
            cpu->e++;

            cpu->f &= C_FLAG;
            if (cpu->e == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->e & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;
        case 0x2C: // INC L
            cpu->l++;

            cpu->f &= C_FLAG;
            if (cpu->l == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->l & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;
        case 0x3C: // INC A
            cpu->a++;

            cpu->f &= C_FLAG;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->a & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 4;

        case 0x34: { // INC [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            byte++;
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), byte);

            cpu->f &= C_FLAG;
            if (byte == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((byte & 0xF) == 0) cpu->f |= H_FLAG; // set if overflow from bit 3

            return 12;
        }

        // DEC r16
        case 0x0B: // DEC BC
            cpu->c--;
            if (cpu->c == 0xFF) // carry over
                cpu->b--;
            return 8;
        case 0x1B: // DEC DE
            cpu->e--;
            if (cpu->e == 0xFF) // carry over
                cpu->d--;
            return 8;
        case 0x2B: // DEC HL
            cpu->l--;
            if (cpu->l == 0xFF) // carry over
                cpu->h--;
            return 8;

        case 0x3B: // DEC SP
            cpu->sp--;
            return 8;

        // DEC r8
        case 0x05: // DEC B
            cpu->b--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->b == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->b & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        case 0x15: // DEC D
            cpu->d--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->d == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->d & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        case 0x25: // DEC H
            cpu->h--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->h == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->h & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        case 0x0D: // DEC C
            cpu->c--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->c == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->c & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        case 0x1D: // DEC E
            cpu->e--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->e == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->e & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        case 0x2D: // DEC L
            cpu->l--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->l == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->l & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        case 0x3D: // DEC A
            cpu->a--;

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((cpu->a & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 4;
        
        case 0x35: { // DEC [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            byte--;
            mmuWrite(mmu, makeU16(cpu->h, cpu->l), byte);

            cpu->f &= C_FLAG;
            cpu->f |= N_FLAG;
            if (byte == 0) cpu->f |= Z_FLAG; // set if result is 0
            if ((byte & 0xF) == 0xF) cpu->f |= H_FLAG; // set if borrow from bit 4

            return 12;
        }

        // ADD A, r8
        case 0x80: { // ADD A, B
            uint16_t res = (uint16_t)cpu->a + cpu->b;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->b & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x81: { // ADD A, C
            uint16_t res = (uint16_t)cpu->a + cpu->c;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->c & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x82: { // ADD A, D
            uint16_t res = (uint16_t)cpu->a + cpu->d;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->d & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x83: { // ADD A, E
            uint16_t res = (uint16_t)cpu->a + cpu->e;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->e & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x84: { // ADD A, H
            uint16_t res = (uint16_t)cpu->a + cpu->h;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->h & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x85: { // ADD A, L
            uint16_t res = (uint16_t)cpu->a + cpu->l;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->l & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x87: { // ADD A, A
            uint16_t res = (uint16_t)cpu->a + cpu->a;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->a & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }

        case 0x86: { // ADD A, [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            uint16_t res = (uint16_t)cpu->a + byte;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (byte & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 8;
        }

        case 0xC6: { // ADD A, n8
            uint8_t byte = mmuRead(mmu, cpu->pc++);
            uint16_t res = (uint16_t)cpu->a + byte;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (byte & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 8;
        }

        // ADD HL, r16
        case 0x09: { // ADD HL, BC
            uint16_t HL = makeU16(cpu->h, cpu->l);
            uint16_t BC = makeU16(cpu->b, cpu->c);
            uint32_t res = (uint32_t)HL + BC;

            cpu->f &= ~N_FLAG; // always set to zero
            cpu->f &= ~(H_FLAG | C_FLAG);
            if (((HL & 0xFFF) + (BC & 0xFFF)) > 0xFFF) cpu->f |= H_FLAG;
            if (res > 0xFFFF) cpu->f |= C_FLAG;

            cpu->h = (res >> 8) & 0xFF;
            cpu->l = res & 0xFF;
            return 8;
        }
        case 0x19: { // ADD HL, DE
            uint16_t HL = makeU16(cpu->h, cpu->l);
            uint16_t DE = makeU16(cpu->d, cpu->e);
            uint32_t res = (uint32_t)HL + DE;

            cpu->f &= ~N_FLAG; // always set to zero
            cpu->f &= ~(H_FLAG | C_FLAG);
            if (((HL & 0xFFF) + (DE & 0xFFF)) > 0xFFF) cpu->f |= H_FLAG;
            if (res > 0xFFFF) cpu->f |= C_FLAG;

            cpu->h = (res >> 8) & 0xFF;
            cpu->l = res & 0xFF;
            return 8;
        }
        case 0x29: { // ADD HL, HL
            uint16_t HL = makeU16(cpu->h, cpu->l);
            uint32_t res = (uint32_t)HL + HL;

            cpu->f &= ~N_FLAG; // always set to zero
            cpu->f &= ~(H_FLAG | C_FLAG);
            if (((HL & 0xFFF) + (HL & 0xFFF)) > 0xFFF) cpu->f |= H_FLAG;
            if (res > 0xFFFF) cpu->f |= C_FLAG;

            cpu->h = (res >> 8) & 0xFF;
            cpu->l = res & 0xFF;
            return 8;
        }

        case 0x39: { // ADD HL, SP
            uint16_t HL = makeU16(cpu->h, cpu->l);
            uint32_t res = (uint32_t)HL + cpu->sp;

            cpu->f &= ~N_FLAG; // always set to zero
            cpu->f &= ~(H_FLAG | C_FLAG);
            if (((HL & 0xFFF) + (cpu->sp & 0xFFF)) > 0xFFF) cpu->f |= H_FLAG;
            if (res > 0xFFFF) cpu->f |= C_FLAG;

            cpu->h = (res >> 8) & 0xFF;
            cpu->l = res & 0xFF;
            return 8;
        }

        case 0xE8: { // ADD SP, e8
            int8_t e8 = (int8_t)mmuRead(mmu, cpu->pc++);

            cpu->f = 0;
            if (((cpu->sp & 0xF) + (e8 & 0xF)) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (((cpu->sp & 0xFF) + (e8 & 0xFF)) > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->sp += e8;
            return 16;
        }

        // ADC A, r8
        case 0x88: { // ADC A, B
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->b + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->b & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x89: { // ADC A, C
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->c + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->c & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x8A: { // ADC A, D
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->d + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->d & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x8B: { // ADC A, E
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->e + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->e & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x8C: { // ADC A, H
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->h + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->h & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x8D: { // ADC A, L
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->l + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->l & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x8F: { // ADC A, A
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + cpu->a + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (cpu->a & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 4;
        }

        case 0x8E: { // ADC A, [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + byte + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (byte & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 8;
        }

        case 0xCE: { // ADC A, n8
            uint8_t byte = mmuRead(mmu, cpu->pc++);
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a + byte + carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            if (((cpu->a & 0xF) + (byte & 0xF) + carry) > 0xF) cpu->f |= H_FLAG; // set if overflow from bit 3
            if (res > 0xFF) cpu->f |= C_FLAG; // set if overflow from bit 7

            cpu->a = res & 0xFF;
            return 8;
        }

        // SUB A, r8
        case 0x90: { // SUB A, B
            uint16_t res = (uint16_t)cpu->a - cpu->b;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->b & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->b > cpu->a) cpu->f |= C_FLAG; // set if B > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x91: { // SUB A, C
            uint16_t res = (uint16_t)cpu->a - cpu->c;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->c & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->c > cpu->a) cpu->f |= C_FLAG; // set if C > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x92: { // SUB A, D
            uint16_t res = (uint16_t)cpu->a - cpu->d;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->d & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->d > cpu->a) cpu->f |= C_FLAG; // set if D > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x93: { // SUB A, E
            uint16_t res = (uint16_t)cpu->a - cpu->e;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->e & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->e > cpu->a) cpu->f |= C_FLAG; // set if E > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x94: { // SUB A, H
            uint16_t res = (uint16_t)cpu->a - cpu->h;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->h & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->h > cpu->a) cpu->f |= C_FLAG; // set if H > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x95: { // SUB A, L
            uint16_t res = (uint16_t)cpu->a - cpu->l;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->l & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->l > cpu->a) cpu->f |= C_FLAG; // set if L > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x97: { // SUB A, A
            uint16_t res = (uint16_t)cpu->a - cpu->a;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->a & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            cpu->f &= ~C_FLAG;

            cpu->a = res & 0xFF;
            return 4;
        }

        case 0x96: { // SUB A, [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            uint16_t res = (uint16_t)cpu->a - byte;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((byte & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (byte > cpu->a) cpu->f |= C_FLAG; // set if [HL] > A

            cpu->a = res & 0xFF;
            return 8;
        }

        case 0xD6: { // SUB A, n8
            uint8_t byte = mmuRead(mmu, cpu->pc++);
            uint16_t res = (uint16_t)cpu->a - byte;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((byte & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (byte > cpu->a) cpu->f |= C_FLAG; // set if n8 > A

            cpu->a = res & 0xFF;
            return 8; 
        }

        // SBC A, r8
        case 0x98: { // SBC A, B
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->b - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->b & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->b + carry > cpu->a) cpu->f |= C_FLAG; // set if B + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x99: { // SBC A, C
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->c - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->c & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->c + carry > cpu->a) cpu->f |= C_FLAG; // set if C + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x9A: { // SBC A, D
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->d - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->d & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->d + carry > cpu->a) cpu->f |= C_FLAG; // set if D + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x9B: { // SBC A, E
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->e - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->e & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->e + carry > cpu->a) cpu->f |= C_FLAG; // set if E + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x9C: { // SBC A, H
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->h - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->h & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->h + carry > cpu->a) cpu->f |= C_FLAG; // set if H + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x9D: { // SBC A, L
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->l - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->l & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->l + carry > cpu->a) cpu->f |= C_FLAG; // set if L + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }
        case 0x9F: { // SBC A, A
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - cpu->a - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->a & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->a + carry > cpu->a) cpu->f |= C_FLAG; // set if A + carry > A

            cpu->a = res & 0xFF;
            return 4;
        }

        case 0x9E: { // SBC A, [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - byte - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((byte & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (byte + carry > cpu->a) cpu->f |= C_FLAG; // set if [HL] + carry > A

            cpu->a = res & 0xFF;
            return 8;
        }

        case 0xDE: { // SBC A, n8
            uint8_t byte = mmuRead(mmu, cpu->pc++);
            uint8_t carry = (cpu->f >> 4) & 0x1;
            uint16_t res = (uint16_t)cpu->a - byte - carry;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((byte & 0xF) + carry > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (byte + carry > cpu->a) cpu->f |= C_FLAG; // set if n8 + carry > A

            cpu->a = res & 0xFF;
            return 8;
        }

        // AND A, r8
        case 0xA0: // AND A, B
            cpu->a &= cpu->b;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;
        case 0xA1: // AND A, C
            cpu->a &= cpu->c;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;

        case 0xA2: // AND A, D
            cpu->a &= cpu->d;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;
        case 0xA3: // AND A, E
            cpu->a &= cpu->e;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;
        case 0xA4: // AND A, H
            cpu->a &= cpu->h;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;
        case 0xA5: // AND A, L
            cpu->a &= cpu->l;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;
        case 0xA7: // AND A, A
            cpu->a &= cpu->a;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 4;

        case 0xA6: // AND A, [HL]
            cpu->a &= mmuRead(mmu, makeU16(cpu->h, cpu->l));
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 8;

        case 0xE6: // AND A, n8
            cpu->a &= mmuRead(mmu, cpu->pc++);
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= H_FLAG;

            return 8;

        // XOR A, r8
        case 0xA8: // XOR A, B
            cpu->a ^= cpu->b;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xA9: // XOR A, C
            cpu->a ^= cpu->c;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xAA: // XOR A, D
            cpu->a ^= cpu->d;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xAB: // XOR A, E
            cpu->a ^= cpu->e;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xAC: // XOR A, H
            cpu->a ^= cpu->h;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xAD: // XOR A, L
            cpu->a ^= cpu->l;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xAF: // XOR A, A
            cpu->a ^= cpu->a;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        
        case 0xAE: // XOR A, [HL]
            cpu->a ^= mmuRead(mmu, makeU16(cpu->h, cpu->l));
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 8;

        case 0xEE: // XOR A, n8
            cpu->a ^= mmuRead(mmu, cpu->pc++);
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 8;

        // OR A, r8
        case 0xB0: // OR A, B
            cpu->a |= cpu->b;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xB1: // OR A, C
            cpu->a |= cpu->c;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xB2: // OR A, D
            cpu->a |= cpu->d;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xB3: // OR A, E
            cpu->a |= cpu->e;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xB4: // OR A, H
            cpu->a |= cpu->h;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xB5: // OR A, L
            cpu->a |= cpu->l;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;
        case 0xB7: // OR A, A
            cpu->a |= cpu->a;
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 4;

        case 0xB6: // OR A, [HL]
            cpu->a |= mmuRead(mmu, makeU16(cpu->h, cpu->l));
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 8;

        case 0xF6: // OR A, n8
            cpu->a |= mmuRead(mmu, cpu->pc++);
            
            cpu->f = 0;
            if (cpu->a == 0) cpu->f |= Z_FLAG; // set if result is 0

            return 8;

        // CP A, r8
        case 0xB8: { // CP A, B
            uint16_t res = (uint16_t)cpu->a - cpu->b;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->b & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->b > cpu->a) cpu->f |= C_FLAG; // set if B > A

            return 4;
        }
        case 0xB9: { // CP A, C
            uint16_t res = (uint16_t)cpu->a - cpu->c;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->c & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->c > cpu->a) cpu->f |= C_FLAG; // set if C > A

            return 4;
        }
        case 0xBA: { // CP A, D
            uint16_t res = (uint16_t)cpu->a - cpu->d;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->d & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->d > cpu->a) cpu->f |= C_FLAG; // set if D > A

            return 4;
        }
        case 0xBB: { // CP A, E
            uint16_t res = (uint16_t)cpu->a - cpu->e;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->e & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->e > cpu->a) cpu->f |= C_FLAG; // set if E > A

            return 4;
        }
        case 0xBC: { // CP A, H
            uint16_t res = (uint16_t)cpu->a - cpu->h;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->h & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->h > cpu->a) cpu->f |= C_FLAG; // set if H > A

            return 4;
        }
        case 0xBD: { // CP A, L
            uint16_t res = (uint16_t)cpu->a - cpu->l;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->l & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (cpu->l > cpu->a) cpu->f |= C_FLAG; // set if L > A

            return 4;
        }
        case 0xBF: { // CP A, A
            uint16_t res = (uint16_t)cpu->a - cpu->a;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((cpu->a & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            cpu->f &= ~C_FLAG; 

            return 4;
        }

        case 0xBE: { // CP A, [HL]
            uint8_t byte = mmuRead(mmu, makeU16(cpu->h, cpu->l));
            uint16_t res = (uint16_t)cpu->a - byte;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((byte & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (byte > cpu->a) cpu->f |= C_FLAG; // set if byte > A

            return 8;
        }

        case 0xFE: { // CP A, n8
            uint8_t byte = mmuRead(mmu, cpu->pc++);
            uint16_t res = (uint16_t)cpu->a - byte;

            cpu->f = 0;
            if ((res & 0xFF) == 0) cpu->f |= Z_FLAG; // set if result is 0
            cpu->f |= N_FLAG; // always set
            if ((byte & 0xF) > (cpu->a & 0xF)) cpu->f |= H_FLAG; // set if borrow from bit 4
            if (byte > cpu->a) cpu->f |= C_FLAG; // set if byte > A

            return 8;
        }

        case 0x00: // NOP
            return 4;

        case 0x76: // HALT
            if (cpu->ime)
                cpu->halted = true;
            else {
                uint8_t pending = mmuRead(mmu, 0xFF0F) & mmu->ie;
                if (pending == 0)
                    cpu->halted = true;
                else
                    cpu->haltBug = true; // don't halt!
            }
            return 4;

        case 0x10: // STOP
            cpu->pc++;
            cpu->halted = true;
            cpu->stopped = true;
            mmuWrite(mmu, 0xFF04, 0); // reset DIV
            return 4;

        case 0xF3: // DI
            cpu->ime = false;
            return 4;

        case 0xFB: // EI
            cpu->ime = true;
            return 4;

        case 0x37: // SCF
            cpu->f &= ~N_FLAG;
            cpu->f &= ~H_FLAG;
            cpu->f |= C_FLAG;
            return 4;

        case 0x3F: // CCF
            cpu->f &= ~N_FLAG;
            cpu->f &= ~H_FLAG;
            cpu->f ^= C_FLAG;
            return 4;

        case 0x2F: // CPL
            cpu->a = ~cpu->a;
            cpu->f |= N_FLAG;
            cpu->f |= H_FLAG;
            return 4;
        
        case 0x07: { // RLCA
            uint8_t carry = (cpu->a >> 7) & 0x1;
            cpu->a = cpu->a << 1;
            cpu->a |= carry;

            cpu->f = 0;
            if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 7 of register A

            return 4;
        }

        case 0x0F: { // RRCA
            uint8_t carry = cpu->a & 0x1;
            cpu->a = cpu->a >> 1;
            cpu->a |= carry << 7;

            cpu->f = 0;
            if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 0 of register A

            return 4;
        }

        case 0x17: { // RLA
            uint8_t carry = (cpu->a >> 7) & 0x1;
            cpu->a = cpu->a << 1;
            cpu->a |= (cpu->f >> 4) & 0x1;

            cpu->f = 0;
            if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 7 of register A

            return 4;
        }

        case 0x1F: { // RRA
            uint8_t carry = cpu->a & 0x1;
            cpu->a = cpu->a >> 1;
            cpu->a |= ((cpu->f >> 4) & 0x1) << 7;

            cpu->f = 0;
            if (carry == 0x1) cpu->f |= C_FLAG; // set according to bit 0 of register A

            return 4;
        }

        case 0x27: // DAA
            // adjusts ADD/SUB operations to be valid BCD (each nibble represents one decimal digit 0-9)
            // *rarely-used*
            if (!(cpu->f & N_FLAG)) {
                if ((cpu->f & C_FLAG) || cpu->a > 0x99) { cpu->a += 0x60; cpu->f |= C_FLAG; }
                if ((cpu->f & H_FLAG) || (cpu->a & 0x0F) > 0x09) cpu->a += 0x06;
            } else {
                if (cpu->f & C_FLAG) cpu->a -= 0x60;
                if (cpu->f & H_FLAG) cpu->a -= 0x06;
            }
            cpu->f &= ~H_FLAG;
            if (cpu->a == 0) cpu->f |= Z_FLAG; else cpu->f &= ~Z_FLAG;
            return 4;

        case 0xCB: { // CB-prefixed
            uint8_t cbOpcode = mmuRead(mmu, cpu->pc++);
            switch(cbOpcode) {
                // RLC r8
                case 0x00: // RLC B
                    cpu->b = rlc(cpu, cpu->b);
                    return 8;
                case 0x01: // RLC C
                    cpu->c = rlc(cpu, cpu->c);
                    return 8;
                case 0x02: // RLC D
                    cpu->d = rlc(cpu, cpu->d);
                    return 8;
                case 0x03: // RLC E
                    cpu->e = rlc(cpu, cpu->e);
                    return 8;
                case 0x04: // RLC H
                    cpu->h = rlc(cpu, cpu->h);
                    return 8;
                case 0x05: // RLC L
                    cpu->l = rlc(cpu, cpu->l);
                    return 8;
                case 0x07: // RLC A
                    cpu->a = rlc(cpu, cpu->a);
                    return 8;

                case 0x06: // RLC [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), rlc(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // RRC r8
                case 0x08: // RRC B
                    cpu->b = rrc(cpu, cpu->b);
                    return 8;
                case 0x09: // RRC C
                    cpu->c = rrc(cpu, cpu->c);
                    return 8;
                case 0x0A: // RRC D
                    cpu->d = rrc(cpu, cpu->d);
                    return 8;
                case 0x0B: // RRC E
                    cpu->e = rrc(cpu, cpu->e);
                    return 8;
                case 0x0C: // RRC H
                    cpu->h = rrc(cpu, cpu->h);
                    return 8;
                case 0x0D: // RRC L
                    cpu->l = rrc(cpu, cpu->l);
                    return 8;
                case 0x0F: // RRC A
                    cpu->a = rrc(cpu, cpu->a);
                    return 8;

                case 0x0E: // RRC [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), rrc(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // RL r8
                case 0x10: // RL B
                    cpu->b = rl(cpu, cpu->b);
                    return 8;
                case 0x11: // RL C
                    cpu->c = rl(cpu, cpu->c);
                    return 8;
                case 0x12: // RL D
                    cpu->d = rl(cpu, cpu->d);
                    return 8;
                case 0x13: // RL E
                    cpu->e = rl(cpu, cpu->e);
                    return 8;
                case 0x14: // RL H
                    cpu->h = rl(cpu, cpu->h);
                    return 8;
                case 0x15: // RL L
                    cpu->l = rl(cpu, cpu->l);
                    return 8;
                case 0x17: // RL A
                    cpu->a = rl(cpu, cpu->a);
                    return 8;

                case 0x16: // RL [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), rl(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // RR r8
                case 0x18: // RR B
                    cpu->b = rr(cpu, cpu->b);
                    return 8;
                case 0x19: // RR C
                    cpu->c = rr(cpu, cpu->c);
                    return 8;
                case 0x1A: // RR D
                    cpu->d = rr(cpu, cpu->d);
                    return 8;
                case 0x1B: // RR E
                    cpu->e = rr(cpu, cpu->e);
                    return 8;
                case 0x1C: // RR H
                    cpu->h = rr(cpu, cpu->h);
                    return 8;
                case 0x1D: // RR L
                    cpu->l = rr(cpu, cpu->l);
                    return 8;
                case 0x1F: // RR A
                    cpu->a = rr(cpu, cpu->a);
                    return 8;

                case 0x1E: // RR [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), rr(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // SLA r8
                case 0x20: // SLA B
                    cpu->b = sla(cpu, cpu->b);
                    return 8;
                case 0x21: // SLA C
                    cpu->c = sla(cpu, cpu->c);
                    return 8;
                case 0x22: // SLA D
                    cpu->d = sla(cpu, cpu->d);
                    return 8;
                case 0x23: // SLA E
                    cpu->e = sla(cpu, cpu->e);
                    return 8;
                case 0x24: // SLA H
                    cpu->h = sla(cpu, cpu->h);
                    return 8;
                case 0x25: // SLA L
                    cpu->l = sla(cpu, cpu->l);
                    return 8;
                case 0x27: // SLA A
                    cpu->a = sla(cpu, cpu->a);
                    return 8;

                case 0x26: // SLA [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), sla(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // SRA r8
                case 0x28: // SRA B
                    cpu->b = sra(cpu, cpu->b);
                    return 8;
                case 0x29: // SRA C
                    cpu->c = sra(cpu, cpu->c);
                    return 8;
                case 0x2A: // SRA D
                    cpu->d = sra(cpu, cpu->d);
                    return 8;
                case 0x2B: // SRA E
                    cpu->e = sra(cpu, cpu->e);
                    return 8;
                case 0x2C: // SRA H
                    cpu->h = sra(cpu, cpu->h);
                    return 8;
                case 0x2D: // SRA L
                    cpu->l = sra(cpu, cpu->l);
                    return 8;
                case 0x2F: // SRA A
                    cpu->a = sra(cpu, cpu->a);
                    return 8;

                case 0x2E: // SRA [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), sra(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // SRL r8
                case 0x38: // SRL B
                    cpu->b = srl(cpu, cpu->b);
                    return 8;
                case 0x39: // SRL C
                    cpu->c = srl(cpu, cpu->c);
                    return 8;
                case 0x3A: // SRL D
                    cpu->d = srl(cpu, cpu->d);
                    return 8;
                case 0x3B: // SRL E
                    cpu->e = srl(cpu, cpu->e);
                    return 8;
                case 0x3C: // SRL H
                    cpu->h = srl(cpu, cpu->h);
                    return 8;
                case 0x3D: // SRL L
                    cpu->l = srl(cpu, cpu->l);
                    return 8;
                case 0x3F: // SRL A
                    cpu->a = srl(cpu, cpu->a);
                    return 8;

                case 0x3E: // SRL [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), srl(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // SWAP r8
                case 0x30: // SWAP B
                    cpu->b = swap(cpu, cpu->b);
                    return 8;
                case 0x31: // SWAP C
                    cpu->c = swap(cpu, cpu->c);
                    return 8;
                case 0x32: // SWAP D
                    cpu->d = swap(cpu, cpu->d);
                    return 8;
                case 0x33: // SWAP E
                    cpu->e = swap(cpu, cpu->e);
                    return 8;
                case 0x34: // SWAP H
                    cpu->h = swap(cpu, cpu->h);
                    return 8;
                case 0x35: // SWAP L
                    cpu->l = swap(cpu, cpu->l);
                    return 8;
                case 0x37: // SWAP A
                    cpu->a = swap(cpu, cpu->a);
                    return 8;

                case 0x36: // SWAP [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), swap(cpu, mmuRead(mmu, makeU16(cpu->h, cpu->l))));
                    return 16;

                // BIT 0, r8
                case 0x40: // BIT 0, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x41: // BIT 0, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x42: // BIT 0, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x43: // BIT 0, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x44: // BIT 0, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x45: // BIT 0, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x47: // BIT 0, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x46: // BIT 0, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 0)) == 0) cpu->f |= Z_FLAG; // set if bit 0 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 1, r8
                case 0x48: // BIT 1, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x49: // BIT 1, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x4A: // BIT 1, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x4B: // BIT 1, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x4C: // BIT 1, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x4D: // BIT 1, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x4F: // BIT 1, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x4E: // BIT 1, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 1)) == 0) cpu->f |= Z_FLAG; // set if bit 1 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 2, r8
                case 0x50: // BIT 2, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x51: // BIT 2, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x52: // BIT 2, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x53: // BIT 2, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x54: // BIT 2, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x55: // BIT 2, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x57: // BIT 2, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x56: // BIT 2, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 2)) == 0) cpu->f |= Z_FLAG; // set if bit 2 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 3, r8
                case 0x58: // BIT 3, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x59: // BIT 3, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x5A: // BIT 3, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x5B: // BIT 3, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x5C: // BIT 3, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x5D: // BIT 3, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x5F: // BIT 3, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x5E: // BIT 3, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 3)) == 0) cpu->f |= Z_FLAG; // set if bit 3 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 4, r8
                case 0x60: // BIT 4, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x61: // BIT 4, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x62: // BIT 4, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x63: // BIT 4, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x64: // BIT 4, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x65: // BIT 4, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x67: // BIT 4, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x66: // BIT 4, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 4)) == 0) cpu->f |= Z_FLAG; // set if bit 4 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 5, r8
                case 0x68: // BIT 5, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x69: // BIT 5, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x6A: // BIT 5, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x6B: // BIT 5, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x6C: // BIT 5, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x6D: // BIT 5, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x6F: // BIT 5, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x6E: // BIT 5, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 5)) == 0) cpu->f |= Z_FLAG; // set if bit 5 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 6, r8
                case 0x70: // BIT 6, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x71: // BIT 6, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x72: // BIT 6, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x73: // BIT 6, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x74: // BIT 6, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x75: // BIT 6, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x77: // BIT 6, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x76: // BIT 6, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 6)) == 0) cpu->f |= Z_FLAG; // set if bit 6 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // BIT 7, r8
                case 0x78: // BIT 7, B
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->b & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x79: // BIT 7, C
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->c & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x7A: // BIT 7, D
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->d & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x7B: // BIT 7, E
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->e & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x7C: // BIT 7, H
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->h & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x7D: // BIT 7, L
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->l & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;
                case 0x7F: // BIT 7, A
                    cpu->f &= ~Z_FLAG;
                    if ((cpu->a & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 8;

                case 0x7E: // BIT 7, [HL]
                    cpu->f &= ~Z_FLAG;
                    if ((mmuRead(mmu, makeU16(cpu->h, cpu->l)) & (1 << 7)) == 0) cpu->f |= Z_FLAG; // set if bit 7 is 0
                    cpu->f &= ~N_FLAG;
                    cpu->f |= H_FLAG; // always set
                    return 12;

                // RES 0, r8
                case 0x80: // RES 0, B
                    cpu->b &= ~(1 << 0);
                    return 8;
                case 0x81: // RES 0, C
                    cpu->c &= ~(1 << 0);
                    return 8;
                case 0x82: // RES 0, D
                    cpu->d &= ~(1 << 0);
                    return 8;
                case 0x83: // RES 0, E
                    cpu->e &= ~(1 << 0);
                    return 8;
                case 0x84: // RES 0, H
                    cpu->h &= ~(1 << 0);
                    return 8;
                case 0x85: // RES 0, L
                    cpu->l &= ~(1 << 0);
                    return 8;
                case 0x87: // RES 0, A
                    cpu->a &= ~(1 << 0);
                    return 8;

                case 0x86: // RES 0, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 0));
                    return 16;

                // RES 1, r8
                case 0x88: // RES 1, B
                    cpu->b &= ~(1 << 1);
                    return 8;
                case 0x89: // RES 1, C
                    cpu->c &= ~(1 << 1);
                    return 8;
                case 0x8A: // RES 1, D
                    cpu->d &= ~(1 << 1);
                    return 8;
                case 0x8B: // RES 1, E
                    cpu->e &= ~(1 << 1);
                    return 8;
                case 0x8C: // RES 1, H
                    cpu->h &= ~(1 << 1);
                    return 8;
                case 0x8D: // RES 1, L
                    cpu->l &= ~(1 << 1);
                    return 8;
                case 0x8F: // RES 1, A
                    cpu->a &= ~(1 << 1);
                    return 8;

                case 0x8E: // RES 1, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 1));
                    return 16;

                // RES 2, r8
                case 0x90: // RES 2, B
                    cpu->b &= ~(1 << 2);
                    return 8;
                case 0x91: // RES 2, C
                    cpu->c &= ~(1 << 2);
                    return 8;
                case 0x92: // RES 2, D
                    cpu->d &= ~(1 << 2);
                    return 8;
                case 0x93: // RES 2, E
                    cpu->e &= ~(1 << 2);
                    return 8;
                case 0x94: // RES 2, H
                    cpu->h &= ~(1 << 2);
                    return 8;
                case 0x95: // RES 2, L
                    cpu->l &= ~(1 << 2);
                    return 8;
                case 0x97: // RES 2, A
                    cpu->a &= ~(1 << 2);
                    return 8;

                case 0x96: // RES 2, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 2));
                    return 16;

                // RES 3, r8
                case 0x98: // RES 3, B
                    cpu->b &= ~(1 << 3);
                    return 8;
                case 0x99: // RES 3, C
                    cpu->c &= ~(1 << 3);
                    return 8;
                case 0x9A: // RES 3, D
                    cpu->d &= ~(1 << 3);
                    return 8;
                case 0x9B: // RES 3, E
                    cpu->e &= ~(1 << 3);
                    return 8;
                case 0x9C: // RES 3, H
                    cpu->h &= ~(1 << 3);
                    return 8;
                case 0x9D: // RES 3, L
                    cpu->l &= ~(1 << 3);
                    return 8;
                case 0x9F: // RES 3, A
                    cpu->a &= ~(1 << 3);
                    return 8;

                case 0x9E: // RES 3, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 3));
                    return 16;

                // RES 4, r8
                case 0xA0: // RES 4, B
                    cpu->b &= ~(1 << 4);
                    return 8;
                case 0xA1: // RES 4, C
                    cpu->c &= ~(1 << 4);
                    return 8;
                case 0xA2: // RES 4, D
                    cpu->d &= ~(1 << 4);
                    return 8;
                case 0xA3: // RES 4, E
                    cpu->e &= ~(1 << 4);
                    return 8;
                case 0xA4: // RES 4, H
                    cpu->h &= ~(1 << 4);
                    return 8;
                case 0xA5: // RES 4, L
                    cpu->l &= ~(1 << 4);
                    return 8;
                case 0xA7: // RES 4, A
                    cpu->a &= ~(1 << 4);
                    return 8;

                case 0xA6: // RES 4, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 4));
                    return 16;

                // RES 5, r8
                case 0xA8: // RES 5, B
                    cpu->b &= ~(1 << 5);
                    return 8;
                case 0xA9: // RES 5, C
                    cpu->c &= ~(1 << 5);
                    return 8;
                case 0xAA: // RES 5, D
                    cpu->d &= ~(1 << 5);
                    return 8;
                case 0xAB: // RES 5, E
                    cpu->e &= ~(1 << 5);
                    return 8;
                case 0xAC: // RES 5, H
                    cpu->h &= ~(1 << 5);
                    return 8;
                case 0xAD: // RES 5, L
                    cpu->l &= ~(1 << 5);
                    return 8;
                case 0xAF: // RES 5, A
                    cpu->a &= ~(1 << 5);
                    return 8;

                case 0xAE: // RES 5, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 5));
                    return 16;

                // RES 6, r8
                case 0xB0: // RES 6, B
                    cpu->b &= ~(1 << 6);
                    return 8;
                case 0xB1: // RES 6, C
                    cpu->c &= ~(1 << 6);
                    return 8;
                case 0xB2: // RES 6, D
                    cpu->d &= ~(1 << 6);
                    return 8;
                case 0xB3: // RES 6, E
                    cpu->e &= ~(1 << 6);
                    return 8;
                case 0xB4: // RES 6, H
                    cpu->h &= ~(1 << 6);
                    return 8;
                case 0xB5: // RES 6, L
                    cpu->l &= ~(1 << 6);
                    return 8;
                case 0xB7: // RES 6, A
                    cpu->a &= ~(1 << 6);
                    return 8;

                case 0xB6: // RES 6, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 6));
                    return 16;

                // RES 7, r8
                case 0xB8: // RES 7, B
                    cpu->b &= ~(1 << 7);
                    return 8;
                case 0xB9: // RES 7, C
                    cpu->c &= ~(1 << 7);
                    return 8;
                case 0xBA: // RES 7, D
                    cpu->d &= ~(1 << 7);
                    return 8;
                case 0xBB: // RES 7, E
                    cpu->e &= ~(1 << 7);
                    return 8;
                case 0xBC: // RES 7, H
                    cpu->h &= ~(1 << 7);
                    return 8;
                case 0xBD: // RES 7, L
                    cpu->l &= ~(1 << 7);
                    return 8;
                case 0xBF: // RES 7, A
                    cpu->a &= ~(1 << 7);
                    return 8;

                case 0xBE: // RES 7, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) & ~(1 << 7));
                    return 16;

                // SET 0, r8
                case 0xC0: // SET 0, B
                    cpu->b |= 1 << 0;
                    return 8;
                case 0xC1: // SET 0, C
                    cpu->c |= 1 << 0;
                    return 8;
                case 0xC2: // SET 0, D
                    cpu->d |= 1 << 0;
                    return 8;
                case 0xC3: // SET 0, E
                    cpu->e |= 1 << 0;
                    return 8;
                case 0xC4: // SET 0, H
                    cpu->h |= 1 << 0;
                    return 8;
                case 0xC5: // SET 0, L
                    cpu->l |= 1 << 0;
                    return 8;
                case 0xC7: // SET 0, A
                    cpu->a |= 1 << 0;
                    return 8;

                case 0xC6: // SET 0, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 0));
                    return 16;

                // SET 1, r8
                case 0xC8: // SET 1, B
                    cpu->b |= 1 << 1;
                    return 8;
                case 0xC9: // SET 1, C
                    cpu->c |= 1 << 1;
                    return 8;
                case 0xCA: // SET 1, D
                    cpu->d |= 1 << 1;
                    return 8;
                case 0xCB: // SET 1, E
                    cpu->e |= 1 << 1;
                    return 8;
                case 0xCC: // SET 1, H
                    cpu->h |= 1 << 1;
                    return 8;
                case 0xCD: // SET 1, L
                    cpu->l |= 1 << 1;
                    return 8;
                case 0xCF: // SET 1, A
                    cpu->a |= 1 << 1;
                    return 8;

                case 0xCE: // SET 1, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 1));
                    return 16;

                // SET 2, r8
                case 0xD0: // SET 2, B
                    cpu->b |= 1 << 2;
                    return 8;
                case 0xD1: // SET 2, C
                    cpu->c |= 1 << 2;
                    return 8;
                case 0xD2: // SET 2, D
                    cpu->d |= 1 << 2;
                    return 8;
                case 0xD3: // SET 2, E
                    cpu->e |= 1 << 2;
                    return 8;
                case 0xD4: // SET 2, H
                    cpu->h |= 1 << 2;
                    return 8;
                case 0xD5: // SET 2, L
                    cpu->l |= 1 << 2;
                    return 8;
                case 0xD7: // SET 2, A
                    cpu->a |= 1 << 2;
                    return 8;

                case 0xD6: // SET 2, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 2));
                    return 16;

                // SET 3, r8
                case 0xD8: // SET 3, B
                    cpu->b |= 1 << 3;
                    return 8;
                case 0xD9: // SET 3, C
                    cpu->c |= 1 << 3;
                    return 8;
                case 0xDA: // SET 3, D
                    cpu->d |= 1 << 3;
                    return 8;
                case 0xDB: // SET 3, E
                    cpu->e |= 1 << 3;
                    return 8;
                case 0xDC: // SET 3, H
                    cpu->h |= 1 << 3;
                    return 8;
                case 0xDD: // SET 3, L
                    cpu->l |= 1 << 3;
                    return 8;
                case 0xDF: // SET 3, A
                    cpu->a |= 1 << 3;
                    return 8;

                case 0xDE: // SET 3, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 3));
                    return 16;

                // SET 4, r8
                case 0xE0: // SET 4, B
                    cpu->b |= 1 << 4;
                    return 8;
                case 0xE1: // SET 4, C
                    cpu->c |= 1 << 4;
                    return 8;
                case 0xE2: // SET 4, D
                    cpu->d |= 1 << 4;
                    return 8;
                case 0xE3: // SET 4, E
                    cpu->e |= 1 << 4;
                    return 8;
                case 0xE4: // SET 4, H
                    cpu->h |= 1 << 4;
                    return 8;
                case 0xE5: // SET 4, L
                    cpu->l |= 1 << 4;
                    return 8;
                case 0xE7: // SET 4, A
                    cpu->a |= 1 << 4;
                    return 8;

                case 0xE6: // SET 4, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 4));
                    return 16;

                // SET 5, r8
                case 0xE8: // SET 5, B
                    cpu->b |= 1 << 5;
                    return 8;
                case 0xE9: // SET 5, C
                    cpu->c |= 1 << 5;
                    return 8;
                case 0xEA: // SET 5, D
                    cpu->d |= 1 << 5;
                    return 8;
                case 0xEB: // SET 5, E
                    cpu->e |= 1 << 5;
                    return 8;
                case 0xEC: // SET 5, H
                    cpu->h |= 1 << 5;
                    return 8;
                case 0xED: // SET 5, L
                    cpu->l |= 1 << 5;
                    return 8;
                case 0xEF: // SET 5, A
                    cpu->a |= 1 << 5;
                    return 8;

                case 0xEE: // SET 5, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 5));
                    return 16;

                // SET 6, r8
                case 0xF0: // SET 6, B
                    cpu->b |= 1 << 6;
                    return 8;
                case 0xF1: // SET 6, C
                    cpu->c |= 1 << 6;
                    return 8;
                case 0xF2: // SET 6, D
                    cpu->d |= 1 << 6;
                    return 8;
                case 0xF3: // SET 6, E
                    cpu->e |= 1 << 6;
                    return 8;
                case 0xF4: // SET 6, H
                    cpu->h |= 1 << 6;
                    return 8;
                case 0xF5: // SET 6, L
                    cpu->l |= 1 << 6;
                    return 8;
                case 0xF7: // SET 6, A
                    cpu->a |= 1 << 6;
                    return 8;

                case 0xF6: // SET 6, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 6));
                    return 16;

                // SET 7, r8
                case 0xF8: // SET 7, B
                    cpu->b |= 1 << 7;
                    return 8;
                case 0xF9: // SET 7, C
                    cpu->c |= 1 << 7;
                    return 8;
                case 0xFA: // SET 7, D
                    cpu->d |= 1 << 7;
                    return 8;
                case 0xFB: // SET 7, E
                    cpu->e |= 1 << 7;
                    return 8;
                case 0xFC: // SET 7, H
                    cpu->h |= 1 << 7;
                    return 8;
                case 0xFD: // SET 7, L
                    cpu->l |= 1 << 7;
                    return 8;
                case 0xFF: // SET 7, A
                    cpu->a |= 1 << 7;
                    return 8;

                case 0xFE: // SET 7, [HL]
                    mmuWrite(mmu, makeU16(cpu->h, cpu->l), mmuRead(mmu, makeU16(cpu->h, cpu->l)) | (1 << 7));
                    return 16;

                default:
                    fprintf(stderr, "Unknown opcode: 0x%02X at PC: 0x%04X\n", cbOpcode, cpu->pc - 1);
                    exit(1);
            }
        }

        default:
            fprintf(stderr, "Unknown opcode: 0x%02X at PC: 0x%04X\n", opcode, cpu->pc - 1);
            exit(1);
    }
}