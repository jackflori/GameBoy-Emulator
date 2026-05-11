#include <stdio.h>
#include <stdlib.h>
#include "mmu.h"
#include "cpu.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }

    MMU mmu;
    mmu_init(&mmu);
    if (!mmu_load_rom(&mmu, argv[1])) {
        fprintf(stderr, "Failed to load ROM\n");
        return 1;
    }

    CPU cpu;
    cpu_init(&cpu, &mmu);

    while (1) {
        int cycles = cpu_step(&cpu);      // retrieve, decode, execute one instruction
        // ppu_step(&ppu, cycles);
        // timer_step(&timer, cycles);
        // handle_interrupts(&cpu, &mmu);
        // if vblank: render frame, poll input
    }

    return 0;
}
