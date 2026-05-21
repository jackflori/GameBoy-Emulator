#include <stdio.h>
#include <stdbool.h>
#include "mmu.h"
#include "timer.h"
#include "cpu.h"

int main(int argc, char *argv[]) {
    if (argc < 2) { // no rom was inputted
        fprintf(stderr, "Usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }

    Timer timer;
    timerInit(&timer);

    MMU mmu;
    mmuInit(&mmu, &timer);
    if (!mmuLoadRom(&mmu, argv[1])) {
        fprintf(stderr, "Failed to load ROM\n");
        return 1;
    }

    CPU cpu;
    cpuInit(&cpu);

    while (true) { 
        int cycles = cpuStep(&cpu, &mmu); // retrieve, decode, and execute one instruction
        timerStep(&timer, &cpu, &mmu, cycles);
        // ppuStep(&ppu, cycles);
        // if vblank: render frame, check for input
    }

    return 0;
}
