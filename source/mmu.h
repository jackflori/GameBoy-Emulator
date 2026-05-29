#ifndef MMU_H
#define MMU_H

#include <stdint.h>
#include <stdbool.h>
#include "cartridge.h"

typedef struct mmu MMU;
typedef struct timer Timer;
typedef struct joypad Joypad;

struct mmu {
    uint8_t vram[0x2000];  // video RAM (graphics memory)
    uint8_t wram[0x2000];  // work RAM
    uint8_t oam[0xA0];     // object attribute RAM (sprite info)
    uint8_t io[0x80];      // I/O registers
    uint8_t hram[0x7F];    // high RAM
    uint8_t ie;            // interrupt enable register

    Cartridge cartridge;
    Timer *timer; // back-pointer for register side effects
    Joypad *joypad; // back-pointer for reading joystick status
};

void mmuInit(MMU *mmu, Timer *timer, Joypad *joypad); 
bool mmuLoadRom(MMU *mmu, const char *file);
uint8_t mmuRead(MMU *mmu, uint16_t address);
void mmuWrite(MMU *mmu, uint16_t address, uint8_t value);

#endif