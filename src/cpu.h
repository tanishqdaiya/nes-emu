#pragma once
#include <cstdint>

#include "bus.h"

class CPU {
    uint8_t A;
    uint8_t X;
    uint8_t Y;
    uint8_t SR;
    uint8_t SP;
    uint16_t PC;

    Bus *bus;

    uint8_t opcode;
    uint8_t cycles;

    uint16_t addr_abs; // effective 16-bit address
    uint16_t addr_rel; // branch displacement (if any)

public:
    void ConnectBus(Bus *b);
    void Clock();
};

struct Instruction {
    const char *name; // debugging purposes only
    uint8_t (CPU::*operate)();
    uint8_t (CPU::*addrmode)();

    uint8_t cycles;
};

extern Instruction lookup[256]; // @todo(anshaj) decide whether we need a 2d of 1d table
