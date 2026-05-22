#include <stdio.h>
#include <stdbool.h>
#include "cpu.h"
#include "timer.h"
#include "mmu.h"

int main(int argc, char *argv[]) {
    if (argc < 2) { // no rom was inputted
        fprintf(stderr, "Usage: %s <rom.gb>\n", argv[0]);
        return 1;
    }

    CPU cpu;
    cpuInit(&cpu);

    Timer timer;
    timerInit(&timer);

    MMU mmu;
    mmuInit(&mmu, &timer);
    if (!mmuLoadRom(&mmu, argv[1])) {
        fprintf(stderr, "Failed to load ROM\n");
        return 1;
    }

    char saveFile[256];
    snprintf(saveFile, sizeof(saveFile), "%s.sav", argv[1]);
    bool hasBattery = cartridgeHasBattery(&mmu.cartridge);
    if (hasBattery)
        cartridgeLoadRAM(&mmu.cartridge, saveFile);

    int vblankTimer = 0;
    int saveTimer = 0;
    while (true) { 
        int cycles = cpuStep(&cpu, &mmu); // retrieve, decode, and execute one instruction
        timerStep(&timer, &cpu, &mmu, cycles);
        // ppuStep(&ppu, cycles);

        vblankTimer += cycles;
        if (vblankTimer >= 70224) {
            vblankTimer -= 70224;
            mmu.io[0x0F] |= 0x01; // VBlank interrupt
        }
        mmu.io[0x44] = vblankTimer / 456; // LY scanline counter

        saveTimer += cycles;
        if (hasBattery && saveTimer >= 3200000) {
            cartridgeSaveRAM(&mmu.cartridge, saveFile);
            saveTimer = 0;
        }
    }

    cartridgeFree(&mmu.cartridge);
    return 0;
}
