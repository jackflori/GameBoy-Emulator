# Game Boy Emulator

A Game Boy (DMG-01) emulator written in C, capable of playing commercial Game Boy games.

![Gameplay](screenshots/gameplay.gif)

## Tested Games

| Game | Cartridge | Screenshot |
|------|-----------|------------|
| Tetris | ROM Only | ![](screenshots/tetris.png)
| Super Mario Land | ROM + MBC1 | ![](screenshots/mario.png)
| Kirby's Dream Land | ROM + MBC1 | ![](screenshots/kirby.png)
| Link's Awakening | ROM + MBC1 + RAM + Battery | ![](screenshots/zelda.png)
| Pokémon Red | ROM + MBC3 + RAM + Battery | ![](screenshots/pokemon.png)

## Build Instructions

### Dependencies
- GCC
- SDL2
- Make

### macOS
```bash
brew install sdl2
git clone https://github.com/jackflori/GameBoy-Emulator.git
cd GameBoy-Emulator
make
```

### Running
```bash
./emulator path/to/rom.gb
```

## Controls

| Game Boy | Keyboard |
|----------|----------|
| A | X |
| B | Z |
| Start | Enter |
| Select | Backspace |
| D-Pad | Arrow Keys |

## Technical Overview

My system is structured around the major Game Boy hardware components:

- **CPU** (`cpu.c`) — Full implementation of the Sharp SM83 processor including all 512 opcodes, flags, interrupts, and the HALT bug
- **PPU** (`ppu.c`) — Scanline-based pixel processing unit with background, window, and sprite rendering. Implements correct mode timing (OAM scan, drawing, HBlank, VBlank) and STAT/LYC interrupts
- **MMU** (`mmu.c`) — Memory management unit handling the full 16-bit address space, I/O register side effects, and OAM DMA transfers
- **Cartridge** (`cartridge.c`) — MBC1 and MBC3 support with battery-backed RAM saves for applicable games via .sav files
- **Timer** (`timer.c`) — DIV and TIMA timer registers with correct overflow behavior
- **Controls** (`joypad.c`) — Keyboard input mapped to Game Boy buttons
- **SDL2** (`main.c`) — Library used for display rendering, keyboard event handling, and frame timing (capped at ~60 FPS). Includes resizable window and fullscreen support with Game Boy aspect ratio preservation

## Limitations

- No MBC2, MBC5, MBC6, or MBC7 cartridge support (less common)
- No audio (APU not implemented)
- No Game Boy Color support

## References

- [Pan Docs](https://gbdev.io/pandocs/) — Game Boy technical reference
- [SDL2 Docs](https://wiki.libsdl.org/SDL2/FrontPage) - SDL2 documentation
- [Data Crystal](https://datacrystal.tcrf.net/wiki/Data_Crystal) - ROM cartridge-type info
- [Blargg's Test ROMs](https://gbdev.gg8.se/wiki/articles/Test_ROMs) - passes all CPU instruction tests
- [Mooneye Test Suite](https://github.com/Gekkio/mooneye-gb) - passes all MBC1 tests

## Note on AI Usage

This project was built with the assistance of AI tools for conceptual guidance (Claude Web) and debugging (Claude Code). All code was written and understood by me, with AI used similarly to how one might use Stack Overflow or documentation: explanations, not code generation.

## Reflections

### Hardest Bugs
- **SDL_PollEvent in the inner loop** — calling SDL_PollEvent once per CPU instruction instead of once per frame caused 100% CPU usage and thermal throttling on my MacBook Air M1, dropping games to 20 FPS. Moving it outside the emulation loop and calling it on every frame fixed it instantly.
- **OAM DMA** — sprites were invisible in Pokémon Red until I realized most games never write to OAM directly, but rather use DMA transfers via 0xFF46 which I hadn't implemented.

### What I'd Do Differently
- Start with a GameBoy struct wrapping all components instead of passing individual pointers everywhere
- Implement a pixel FIFO renderer instead of scanline-based for better mid-scanline accuracy (some games rely on this, such as Donkey Kong)
- Write more targeted unit tests for each component rather than relying solely on test ROMs
