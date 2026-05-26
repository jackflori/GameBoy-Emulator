#ifndef PPU_H
#define PPU_H

#include <stdint.h>
#include "mmu.h"

typedef struct ppu PPU;

struct ppu {
    uint32_t framebuffer[144][160]; // 2-bit (0-3) color value for each pixel
    int scanlineCounter; // cycles spent on current scanline
};

void ppuInit(PPU *ppu);
void setMode(MMU *mmu, uint8_t mode);
uint8_t getMode(MMU *mmu);
void ppuStep(PPU *ppu, MMU *mmu, int cycles);
void renderScanline(PPU *ppu, MMU *mmu);
void renderBackground(PPU *ppu, MMU *mmu);
void renderWindow(PPU *ppu, MMU *mmu);
void renderSprites(PPU *ppu, MMU *mmu);

#endif