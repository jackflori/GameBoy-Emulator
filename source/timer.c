#include "timer.h"

void timerInit(Timer *timer) {
    timer->divCounter = 0;
    timer->timaCounter = 0;
}

void timerStep(Timer *timer, CPU *cpu, MMU *mmu, int cycles) {
    if (cpu->stopped) return;

    timer->divCounter += cycles;
    mmu->io[0x04] = (timer->divCounter >> 8) & 0xFF; // DIV = upper byte of internal counter

    uint8_t tac = mmu->io[0x07];
    if ((tac & (1 << 2)) == 0) return; // timer disabled (TAC bit 2)

    timer->timaCounter += cycles;
    uint16_t timaFrequency[] = {1024, 16, 64, 256};
    uint16_t threshold = timaFrequency[tac & 0x03]; // select frequency with TAC bits 0-1

    while (timer->timaCounter >= threshold) { // TIMA may be incremented more than once
        timer->timaCounter -= threshold;
        mmu->io[0x05]++; // increment TIMA

        uint8_t tima = mmu->io[0x05];
        if (tima == 0x00) { // TIMA overflowed
            mmu->io[0x05] = mmu->io[0x06]; // reload from TMA
            mmu->io[0x0F] |= (1 << 2); // request timer interrupt
        }
    }
}