#include <stdio.h>
#include <stdbool.h>
#include "mmu.h"
#include "cpu.h"

int main(int argc, char *argv[]) {
    if (argc < 2) { // no rom was inputted
        fprintf(stderr, "Usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }

    MMU mmu;
    mmuInit(&mmu);
    if (!mmuLoadRom(&mmu, argv[1])) {
        fprintf(stderr, "Failed to load ROM\n");
        return 1;
    }

    CPU cpu;
    cpuInit(&cpu);
    while (true) { 
        int cycles;
        if (cpu.halted) {
            cycles = 4;
        }
        else {
            cycles = cpuStep(&cpu, &mmu); // retrieve, decode, and execute one instruction
        }
        // ppuStep(&ppu, cycles);
        // timerStep(&timer, cycles);
        // handleInterrupts(&cpu, &mmu);
        // if vblank: render frame, check for input

    return 0;
    }
}
