#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "cpu.h"
#include "timer.h"
#include "mmu.h"
#include "ppu.h"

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

    PPU ppu;
    ppuInit(&ppu);

    char saveFile[256];
    strncpy(saveFile, argv[1], sizeof(saveFile)-1);
    saveFile[sizeof(saveFile)-1] = '\0'; // 256 character ROM file essentially impossible, but defend against it
    char *dot = strrchr(saveFile, '.');
    if (dot != NULL) *dot = '\0';
    strcat(saveFile, ".sav");
    bool hasBattery = cartridgeHasBattery(&mmu.cartridge);
    if (hasBattery)
        cartridgeLoadRAM(&mmu.cartridge, saveFile);

    int saveTimer = 0;
    while (true) { 
        int cycles = cpuStep(&cpu, &mmu); // retrieve, decode, and execute one instruction
        timerStep(&timer, &cpu, &mmu, cycles);
        ppuStep(&ppu, &mmu, cycles);

        saveTimer += cycles;
        if (hasBattery && saveTimer >= 3200000) {
            cartridgeSaveRAM(&mmu.cartridge, saveFile);
            saveTimer = 0;
        }
    }

    cartridgeFree(&mmu.cartridge);
    return 0;
}
