#include <stdio.h>
#include <string.h>
#include "mmu.h"
#include "timer.h"

void mmuInit(MMU *mmu, Timer *timer) {
    memset(mmu, 0, sizeof(MMU));  // zero-initialize all addresses

    mmu->timer = timer;
}

bool mmuLoadRom(MMU *mmu, const char *file) {
    FILE *f = fopen(file, "rb");

    if (f == NULL) return false;

    // retrieve file size
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    rewind(f);

    if (size > (long)sizeof(mmu->rom))
        fprintf(stderr, "warning: ROM larger than 32KB, MBC not yet supported\n");

    // load contents into memory
    fread(mmu->rom, 1, sizeof(mmu->rom), f);
    fclose(f);
    return true;
}

uint8_t mmuRead(MMU *mmu, uint16_t address) {
    if (address < 0x8000)
        return mmu->rom[address];

    if (address < 0xA000)
        return mmu->vram[address-0x8000];

    if (address < 0xC000)
        return mmu->eram[address-0xA000];

    if (address < 0xE000)
        return mmu->wram[address-0xC000];

    if (address < 0xFE00) 
        return mmu->wram[address-0xE000];

    if (address < 0xFEA0)
        return mmu->oam[address-0xFE00];

    if (address < 0xFF00) {
        fprintf(stderr, "Accessed prohibited memory\n");
        return 0xFF;
    }

    if (address < 0xFF80)
        return mmu->io[address-0xFF00];

    if (address < 0xFFFF)
        return mmu->hram[address-0xFF80];

    if (address == 0xFFFF)
        return mmu->ie;

    // should never get here
    return 0xFF;
}

void mmuWrite(MMU *mmu, uint16_t address, uint8_t value) {
    if (address < 0x8000)
        return;

    else if (address < 0xA000)
        mmu->vram[address-0x8000] = value;

    else if (address < 0xC000)
        mmu->eram[address-0xA000] = value;

    else if (address < 0xE000)
        mmu->wram[address-0xC000] = value;

    else if (address < 0xFE00) 
        mmu->wram[address-0xE000] = value;

    else if (address < 0xFEA0)
        mmu->oam[address-0xFE00] = value;

    else if (address < 0xFF00) 
        fprintf(stderr, "Accessed prohibited memory\n");

    else if (address < 0xFF80) {
        mmu->io[address-0xFF00] = value;
        if (address == 0xFF02 && value == 0x81) {
            printf("%c", mmu->io[0x01]); // see blargg's tests' output
            fflush(stdout);
        }
        if (address == 0xFF04) { // write to DIV causes reset
            mmu->timer->divCounter = 0;
            mmu->io[0x04] = 0;
        }
    }

    else if (address < 0xFFFF)
        mmu->hram[address-0xFF80] = value;

    else
        mmu->ie = value;
}