#include <stdio.h>
#include <string.h>
#include "mmu.h"
#include "timer.h"
#include "joypad.h"

void mmuInit(MMU *mmu, Timer *timer, Joypad *joypad) {
    memset(mmu, 0, sizeof(MMU));  // zero-initialize all addresses

    // post-boot values
    mmu->io[0x00] = 0xFF; // joypad - no buttons pressed
    mmu->io[0x40] = 0x91; // LCDC
    mmu->io[0x41] = 0x85; // STAT
    mmu->io[0x47] = 0xFC; // BGP
    mmu->io[0x48] = 0xFF; // OBP0
    mmu->io[0x49] = 0xFF; // OBP1
    mmu->io[0x0F] = 0xE1; // IF

    mmu->timer = timer;
    mmu->joypad = joypad;
}

bool mmuLoadRom(MMU *mmu, const char *file) {
    return cartridgeLoad(&mmu->cartridge, file);
}

uint8_t mmuRead(MMU *mmu, uint16_t address) {
    if (address < 0x8000)
        return cartridgeRead(&mmu->cartridge, address);

    if (address < 0xA000)
        return mmu->vram[address-0x8000];

    if (address < 0xC000)
        return cartridgeRead(&mmu->cartridge, address);

    if (address < 0xE000)
        return mmu->wram[address-0xC000];

    if (address < 0xFE00) 
        return mmu->wram[address-0xE000];

    if (address < 0xFEA0)
        return mmu->oam[address-0xFE00];

    if (address < 0xFF00)
        return 0xFF;

    if (address < 0xFF80) {
        if (address == 0xFF00)
            return joypadRead(mmu->joypad, mmu->io[0x00]);

        return mmu->io[address-0xFF00];
    }

    if (address < 0xFFFF)
        return mmu->hram[address-0xFF80];

    if (address == 0xFFFF)
        return mmu->ie;

    // should never get here
    return 0xFF;
}

void mmuWrite(MMU *mmu, uint16_t address, uint8_t value) {
    if (address < 0x8000)
        cartridgeWrite(&mmu->cartridge, address, value);

    else if (address < 0xA000)
        mmu->vram[address-0x8000] = value;

    else if (address < 0xC000)
        cartridgeWrite(&mmu->cartridge, address, value);

    else if (address < 0xE000)
        mmu->wram[address-0xC000] = value;

    else if (address < 0xFE00) 
        mmu->wram[address-0xE000] = value;

    else if (address < 0xFEA0)
        mmu->oam[address-0xFE00] = value;

    else if (address < 0xFF00) 
        return;

    else if (address < 0xFF80) {
        mmu->io[address-0xFF00] = value;
        if (address == 0xFF02 && value == 0x81) { // blargg tests' output
            printf("%c", mmu->io[0x01]);
            fflush(stdout);
        }
        if (address == 0xFF04) { // write to DIV causes reset
            mmu->timer->divCounter = 0;
            mmu->io[0x04] = 0;
        }
        if (address == 0xFF46) { // DMA transfer (copy sprite data into OAM)
            uint16_t source = value << 8;
            for (int i = 0; i < 160; i++) {
                mmu->oam[i] = mmuRead(mmu, source+i);
            }
        }
    }

    else if (address < 0xFFFF)
        mmu->hram[address-0xFF80] = value;

    else
        mmu->ie = value;
}