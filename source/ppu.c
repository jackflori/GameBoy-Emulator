#include <stdio.h>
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

    switch (mode) {
        case 0:
            if ((mmu->io[0x41] & 0x08) > 0) 
                mmu->io[0x0F] |= 0x02;
            break;
        case 1:
            if ((mmu->io[0x41] & 0x10) > 0) 
                mmu->io[0x0F] |= 0x02;
            break;
        case 2:
            if ((mmu->io[0x41] & 0x20) > 0) 
                mmu->io[0x0F] |= 0x02;
            break;
    }
}

uint8_t getMode(MMU *mmu) {
    return mmu->io[0x41] & 0x03;
}

void renderSprites(PPU *ppu, MMU *mmu) {
    uint8_t lcdc = mmu->io[0x40];
    if ((lcdc & 0x02) == 0) return; // sprites disabled 

    uint8_t ly = mmu->io[0x44];

    int spriteHeight; // sprites can be either 8x8 or 8x16
    if ((lcdc & 0x04) == 0) 
        spriteHeight = 8;
    else
        spriteHeight = 16;

    int spriteCount = 0;
    for (int sprite = 0; sprite < 40; sprite++) { // 40 possible sprites
        // each sprite's data contained in 4 bytes
        signed int spriteY = mmu->oam[sprite*4 + 0] - 16; // signed int to avoid wraparound
        signed int spriteX = mmu->oam[sprite*4 + 1] - 8;  // signed int to avoid wraparound
        uint8_t tileIndex = mmu->oam[sprite*4 + 2];
        uint8_t flags = mmu->oam[sprite*4 + 3];
        
        if (ly < spriteY || ly >= spriteY + spriteHeight) continue; // sprite not visible on this scanline
        
        spriteCount++;
        if (spriteCount > 10) break; // only first ten visible sprites can be displayed per scanline (hardware limitation)

        bool bgPriority;
        if ((flags & 0x80) > 0)
            bgPriority = true;
        else
            bgPriority = false;

        uint8_t sPalette;
        if ((flags & 0x10) == 0)
            sPalette = mmu->io[0x48];
        else
            sPalette = mmu->io[0x49];

        int row = ly - spriteY;
        if ((flags & 0x40) > 0) // sprite is vertically mirrored
            row = spriteHeight - 1 - row;

        if (spriteHeight == 16)
            tileIndex &= 0xFE; // make sure tileIndex points to top tile

        int tileDataAddress = tileIndex*16 + row*2;
        uint8_t byte0 = mmu->vram[tileDataAddress];
        uint8_t byte1 = mmu->vram[tileDataAddress + 1];

        for (int x = 0; x < 8; x++) { // for every pixel...
            int bit = 7 - x;
            if ((flags & 0x20) > 0) // sprite is horizontally mirrored
                bit = x;
            
            int colorIndex = (((byte1 >> bit) & 0x1) << 1) | ((byte0 >> bit) & 0x1);
            if (colorIndex == 0) continue; // transparent

            int screenX = spriteX + x;
            if (screenX < 0 || screenX >= 160) continue; // sprite goes off the left/right of the screen

            if (bgPriority && ppu->framebuffer[ly][screenX] != colors[0]) continue; // bg/window color indices 1-3 are drawn over this sprite

            int shade = (sPalette >> colorIndex*2) & 0x03;

            ppu->framebuffer[ly][screenX] = colors[shade];
        }
    }
}

void renderWindow(PPU *ppu, MMU *mmu) {
    uint8_t lcdc = mmu->io[0x40];
    if ((lcdc & 0x20) == 0) return; // window disabled 

    uint8_t ly = mmu->io[0x44];
    signed int wx = mmu->io[0x4B] - 7; // signed int to avoid wraparound
    signed int wy = mmu->io[0x4A];     // signed int for consistency

    if (ly < wy) return; // window not visible at this row

    uint16_t tileMapBase;
    if ((lcdc & 0x40) == 0) 
        tileMapBase = 0x1800;
    else 
        tileMapBase = 0x1C00;
    
    uint16_t tileDataBase;
    bool sign;
    if ((lcdc & 0x10) == 0) {
        tileDataBase = 0x1000;
        sign = true;
    }
    else {
        tileDataBase = 0x0000;
        sign = false;
    }

    uint8_t bgPalette = mmu->io[0x47];

    for (int x = 0; x < 160; x++) { // for every pixel...
        if (x < wx) continue; // window not visible at this column

        int winX = x - wx;
        int winY = ly - wy;

        int tileX = winX / 8;
        int tileY = winY / 8;
        int tileIndex;
        if (sign)
            tileIndex = (int8_t)mmu->vram[tileMapBase + tileY*32 + tileX];
        else
            tileIndex = mmu->vram[tileMapBase + tileY*32 + tileX];
        
        int rowInTile = winY % 8;
        int tileDataAddress = tileDataBase + tileIndex*16 + rowInTile*2;

        uint8_t byte0 = mmu->vram[tileDataAddress];
        uint8_t byte1 = mmu->vram[tileDataAddress+1];
        int bit = 7 - (winX % 8);
        int colorIndex = (((byte1 >> bit) & 0x1) << 1) | ((byte0 >> bit) & 0x1);

        int shade = (bgPalette >> colorIndex*2) & 0x03;

        ppu->framebuffer[ly][x] = colors[shade];
    }
}

void renderBackground(PPU *ppu, MMU *mmu) {
    uint8_t lcdc = mmu->io[0x40];
    if ((lcdc & 0x01) == 0) return; // background disabled

    uint8_t ly = mmu->io[0x44];
    uint8_t scx = mmu->io[0x43];
    uint8_t scy = mmu->io[0x42];

    uint16_t tileMapBase;
    if ((lcdc & 0x08) == 0) 
        tileMapBase = 0x1800;
    else 
        tileMapBase = 0x1C00;

    uint16_t tileDataBase;
    bool sign;
    if ((lcdc & 0x10) == 0) {
        tileDataBase = 0x1000;
        sign = true;
    }
    else {
        tileDataBase = 0x0000;
        sign = false;
    }

    uint8_t bgPalette = mmu->io[0x47];

    for (int x = 0; x < 160; x++) { // for every pixel...
        int bgX = (scx + x) % 256;
        int bgY = (scy + ly) % 256;

        int tileX = bgX / 8;
        int tileY = bgY / 8;
        int tileIndex;
        if (sign)
            tileIndex = (int8_t)mmu->vram[tileMapBase + tileY*32 + tileX];
        else
            tileIndex = mmu->vram[tileMapBase + tileY*32 + tileX];

        int rowInTile = bgY % 8;
        int tileDataAddress = tileDataBase + tileIndex*16 + rowInTile*2;

        uint8_t byte0 = mmu->vram[tileDataAddress];
        uint8_t byte1 = mmu->vram[tileDataAddress+1];
        int bit = 7 - (bgX % 8);
        int colorIndex = (((byte1 >> bit) & 0x1) << 1) | ((byte0 >> bit) & 0x1);

        int shade = (bgPalette >> colorIndex*2) & 0x03;

        ppu->framebuffer[ly][x] = colors[shade];
    }
}

void renderScanline(PPU *ppu, MMU *mmu) {
    renderBackground(ppu, mmu);
    renderWindow(ppu, mmu);
    renderSprites(ppu, mmu);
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
        else {
            if (getMode(mmu) != 0) {
                renderScanline(ppu, mmu); // on transition into HBlank
            }
            setMode(mmu, 0); // HBlank
        }
    }
    else 
        setMode(mmu, 1); // VBlank

    if (ppu->scanlineCounter >= 456) { // scanline complete, move down
        ppu->scanlineCounter -= 456;
        ly++;

        // LYC coincidence
        if (ly == mmu->io[0x45]) {
            mmu->io[0x41] |= 0x04;
            if ((mmu->io[0x41] & 0x40))
                mmu->io[0x0F] |= 0x02;
        }
        else
            mmu->io[0x41] &= ~0x04;

        if (ly == 144) // past visible region, request VBlank interrupt
            mmu->io[0x0F] |= 0x01;

        if (ly >= 154) // reset at top
            ly = 0;

        mmu->io[0x44] = ly;
    }
}