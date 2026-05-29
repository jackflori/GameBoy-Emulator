#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <SDL.h>
#include "cpu.h"
#include "timer.h"
#include "mmu.h"
#include "ppu.h"
#include "joypad.h"

int main(int argc, char *argv[]) {
    if (argc < 2) { 
        fprintf(stderr, "Error: no ROM file provided\nUsage: %s <path/to/rom.gb>\n", argv[0]);
        return 1;
    }

    CPU cpu;
    cpuInit(&cpu);

    Timer timer;
    timerInit(&timer);

    Joypad joypad;
    joypadInit(&joypad);

    MMU mmu;
    mmuInit(&mmu, &timer, &joypad);
    if (!mmuLoadRom(&mmu, argv[1])) {
        fprintf(stderr, "Failed to load ROM\n");
        return 1;
    }

    PPU ppu;
    ppuInit(&ppu);

    // save file, if necessary
    char saveFile[256];
    strncpy(saveFile, argv[1], sizeof(saveFile)-1);
    saveFile[sizeof(saveFile)-1] = '\0'; // 256 character ROM file essentially impossible, but defend against it
    char *dot = strrchr(saveFile, '.');
    if (dot != NULL) *dot = '\0';
    strcat(saveFile, ".sav");
    bool hasBattery = cartridgeHasBattery(&mmu.cartridge);
    if (hasBattery)
        cartridgeLoadRAM(&mmu.cartridge, saveFile);

    // SDL2 window
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("GameBoy Emulator", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                                          160*3, 144*3, SDL_WINDOW_RESIZABLE); // 3x scale
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 160, 144);

    int saveTimer = 0;
    while (true) { // every frame
        SDL_Event event;
        while (SDL_PollEvent(&event)){
            switch(event.type) {
                case SDL_QUIT:
                    goto cleanup;
                case SDL_KEYDOWN:
                    keyDown(&joypad, event.key.keysym.sym);
                    break;
                case SDL_KEYUP:
                    keyUp(&joypad, event.key.keysym.sym);
                    break;
            }
        }

        int cyclesToRun = 70224;
        while (cyclesToRun > 0) { // every cpu instruction
            int cycles = cpuStep(&cpu, &mmu);
            timerStep(&timer, &cpu, &mmu, cycles);
            ppuStep(&ppu, &mmu, cycles); 

            saveTimer += cycles;
            if (hasBattery && saveTimer >= 3200000) {
                cartridgeSaveRAM(&mmu.cartridge, saveFile);
                saveTimer -= 3200000;
            }

            cyclesToRun -= cycles;
        }

        // push pixel data (framebuffer) to texture and clear rendering on the window
        SDL_UpdateTexture(texture, NULL, ppu.framebuffer, 160*sizeof(uint32_t));
        SDL_RenderClear(renderer);

        // calculate letterboxed rect to preserve gameboy's aspect ratio
        int windowW;
        int windowH;
        SDL_GetWindowSize(window, &windowW, &windowH);
        float scaleX = (float)windowW / 160;
        float scaleY = (float)windowH / 144;
        float scale;
        if (scaleX < scaleY)
            scale = scaleX;
        else
            scale = scaleY;
        SDL_Rect dst;
        dst.w = (int)(160 * scale);
        dst.h = (int)(144 * scale);
        dst.x = (windowW - dst.w) / 2;
        dst.y = (windowH - dst.h) / 2;

        // update rendering on the window
        SDL_RenderCopy(renderer, texture, NULL, &dst);
        SDL_RenderPresent(renderer);

        SDL_Delay(14); // cap at ~60 fps
    }

    cleanup:
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        cartridgeFree(&mmu.cartridge);
        return 0;
}
