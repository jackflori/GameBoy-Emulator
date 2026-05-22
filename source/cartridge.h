#ifndef CARTRIDGE_H
#define CARTRIDGE_H

#include <stdint.h>
#include <stdbool.h>

typedef struct cartridge Cartridge;

struct cartridge {
    // universal (Tetris)
    uint8_t *rom;
    uint32_t romSize;
    uint8_t cartType;

    // MBC1 & MBC3 (Link's Awakening & Pokémon Red)
    uint8_t romBank;
    uint8_t ramBank;
    bool ramEnabled;
    uint8_t ram[0x8000];  // max external RAM (4 banks of 8KB)

    // MBC1-exclusive 
    uint8_t upperBits;
    uint8_t lowerBits;
    uint8_t bankingMode; // 0 = ROM banking, 1 = RAM banking
};

bool cartridgeLoad(Cartridge *cartridge, const char *file);
void cartridgeFree(Cartridge *cartridge);
uint8_t cartridgeRead(Cartridge *cartridge, uint16_t address);
void cartridgeWrite(Cartridge *cartridge, uint16_t address, uint8_t value);
bool cartridgeHasBattery(Cartridge *cartridge);
void cartridgeSaveRAM(Cartridge *cartridge, const char *file);
void cartridgeLoadRAM(Cartridge *cartridge, const char *file);

#endif