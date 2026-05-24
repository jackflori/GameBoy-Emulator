#include <string.h>
#include "ppu.h"

static const uint32_t colors[4] = {
    0xFFFFFFFF, // white:      R=255 G=255 B=255 A=255
    0xAAAAAAFF, // light gray: R=170 G=170 B=170 A=255
    0x555555FF, // dark gray:  R=85  G=85  B=85  A=255
    0x000000FF  // black:      R=0   G=0   B=0   A=255
};

void ppuInit(PPU *ppu) {
    memset(ppu->framebuffer, 0, sizeof(ppu->framebuffer));
    ppu->scanlineCounter = 0;
}

void setMode(MMU *mmu, uint8_t mode) {
    mmu->io[0x41] = (mmu->io[0x41] & 0xFC) | mode;
}

uint8_t getMode(MMU *mmu) {
    return mmu->io[0x41] & 0x03;
}

void ppuStep(PPU *ppu, MMU *mmu, int cycles) {
    if ((mmu->io[0x40] & 0x80) == 0) return; // LCD/PPU is off

    ppu->scanlineCounter += cycles;

    uint8_t ly = mmu->io[0x44]; // current LCD scanline

    if (ly < 144) { // scanline is visible
        if (ppu->scanlineCounter < 80)
            setMode(mmu, 2); // OAM scan
        else if (ppu->scanlineCounter < 252) 
            setMode(mmu, 3); // drawing
        else 
            setMode(mmu, 0); // HBlank
    }
    else 
        setMode(mmu, 1); // VBlank

    if (ppu->scanlineCounter >= 456) { // scanline complete, move down
        ppu->scanlineCounter -= 456;
        ly++;

        if (ly == 144) // past visible region, request VBlank interrupt
            mmu->io[0x0F] |= 0x01;

        if (ly >= 154) // reset at top
            ly = 0;

        mmu->io[0x44] = ly;
    }
}