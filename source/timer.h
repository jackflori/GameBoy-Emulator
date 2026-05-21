#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include "cpu.h"
#include "mmu.h"

typedef struct timer Timer;

struct timer {
    uint16_t divCounter;  // internal 16-bit counter
    uint16_t timaCounter; // cycles since last TIMA increment
};

void timerInit(Timer *timer);
void timerStep(Timer *timer, CPU *cpu, MMU *mmu, int cycles);

#endif