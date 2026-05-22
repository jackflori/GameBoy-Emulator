#include <stdio.h>
#include <stdlib.h>
#include "cartridge.h"

bool cartridgeLoad(Cartridge *cartridge, const char *file) {
    FILE *f = fopen(file, "rb");

    if (f == NULL) return false;

    // retrieve file size
    fseek(f, 0, SEEK_END);
    cartridge->romSize = ftell(f);
    rewind(f);

    // load contents into ROM
    cartridge->rom = malloc(cartridge->romSize);
    fread(cartridge->rom, 1, cartridge->romSize, f);
    fclose(f);

    cartridge->cartType = cartridge->rom[0x0147]; // straight from cartridge header
    printf("Cartridge type: 0x%02X\n", cartridge->cartType);

    cartridge->romBank = 1;
    cartridge->ramBank = 0; 
    cartridge->ramEnabled = false;

    // MBC1
    cartridge->upperBits = 0;
    cartridge->lowerBits = 1;
    cartridge->bankingMode = 0; // start with ROM banking

    return true;
}

void cartridgeFree(Cartridge *cartridge) {
    free(cartridge->rom);
}

uint8_t cartridgeRead(Cartridge *cartridge, uint16_t address) {
    switch (cartridge->cartType) {
        case 0x00: // no MBC 
            return cartridge->rom[address];
        
        case 0x01:
        case 0x02:
        case 0x03:   // MBC1
        case 0x11:
        case 0x12:
        case 0x13: { // MBC3
            if (address < 0x4000) { // ROM fixed-bank #0 read 
                return cartridge->rom[address]; 
            }

            if (address < 0x8000) { // switchable ROM bank read
                uint32_t maxBanks = cartridge->romSize / 0x4000;
                uint32_t safeBank = cartridge->romBank % maxBanks;
                uint32_t romAddress = (safeBank * 0x4000) + (address - 0x4000);
                return cartridge->rom[romAddress];
            }

            if (address >= 0xA000 && address < 0xC000) { // external RAM read
                if (cartridge->ramEnabled == false) return 0xFF;

                uint32_t ramAddress = (cartridge->ramBank * 0x2000) + (address - 0xA000);
                return cartridge->ram[ramAddress];
            }

            // should never get here
            return 0xFF;
        }

        default: // unknown cartridge type
            return 0xFF;
    }
}

void cartridgeWrite(Cartridge *cartridge, uint16_t address, uint8_t value) {
    switch (cartridge->cartType) {
        case 0x00: // no MBC
            return;

        case 0x01:
        case 0x02:
        case 0x03: { // MBC1
            if (address < 0x2000) // RAM switch
                cartridge->ramEnabled = ((value & 0x0F) == 0xA); 

            else if (address < 0x4000) { // ROM bank number (lower-bits)
                cartridge->lowerBits = value & 0x1F;
                if (cartridge->lowerBits == 0) cartridge->lowerBits = 1; // ROM bank #0 is fixed

                if (cartridge->bankingMode == 0)
                    cartridge->romBank = (cartridge->upperBits << 5) | cartridge->lowerBits;
                else 
                    cartridge->romBank = cartridge->lowerBits; // mode 1 ignores upper bits
            } 

            else if (address < 0x6000) { // RAM bank number (upper-bits)
                cartridge->upperBits = value & 0x03;

                if (cartridge->bankingMode == 0) {
                    cartridge->romBank = (cartridge->upperBits << 5) | cartridge->lowerBits;
                    cartridge->ramBank = 0;
                }
                else {
                    cartridge->romBank = cartridge->lowerBits;
                    cartridge->ramBank = cartridge->upperBits;
                }
            }

            else if (address < 0x8000) { // switch banking mode (how upperBits are utilized)
                cartridge->bankingMode = value & 0x1;

                if (cartridge->bankingMode == 0) {
                    cartridge->romBank = (cartridge->upperBits << 5) | cartridge->lowerBits;
                    cartridge->ramBank = 0;
                }
                else {
                    cartridge->romBank = cartridge->lowerBits;
                    cartridge->ramBank = cartridge->upperBits;
                }
            }

            else { // external RAM write
                if (cartridge->ramEnabled == false) return;

                uint32_t ramAddress = (cartridge->ramBank * 0x2000) + (address - 0xA000);
                cartridge->ram[ramAddress] = value;
            }

            break;
        }

        case 0x11:
        case 0x12:
        case 0x13: { // MBC3
            if (address < 0x2000) // RAM switch
                cartridge->ramEnabled = ((value & 0x0F) == 0xA); 
            
            else if (address < 0x4000) { // ROM bank number 
                cartridge->romBank = value & 0x7F;
                if (cartridge->romBank == 0) cartridge->romBank = 1;
            }

            else if (address < 0x6000) // RAM bank number 
                cartridge->ramBank = value & 0x03;

            else if (address < 0x8000) { // no-op (RTC unimplemented)
                return;
            }

            else { // external RAM write
                if (cartridge->ramEnabled == false) return;

                uint32_t ramAddress = (cartridge->ramBank * 0x2000) + (address - 0xA000);
                cartridge->ram[ramAddress] = value;
            }

            break;
        }
    }
}

bool cartridgeHasBattery(Cartridge *cartridge) {
    switch (cartridge->cartType) {
        case 0x00: 
        case 0x01:
        case 0x02:
        case 0x11:
        case 0x12: return false;
        case 0x03: 
        case 0x13: return true;
        default: return false;
    }
}

void cartridgeSaveRAM(Cartridge *cartridge, const char *file) {
    FILE *f = fopen(file, "wb");
    if (f == NULL) return;
    fwrite(cartridge->ram, 1, sizeof(cartridge->ram), f);
    fclose(f);
}

void cartridgeLoadRAM(Cartridge *cartridge, const char *file) {
    FILE *f = fopen(file, "rb");
    if (f == NULL) return; 
    fread(cartridge->ram, 1, sizeof(cartridge->ram), f);
    fclose(f);
}