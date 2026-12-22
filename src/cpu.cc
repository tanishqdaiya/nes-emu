#include "cpu.h"

Instruction lookup[256];

void CPU::ConnectBus(Bus *b)
{
    bus = b;
}

void CPU::Clock()
{
    if (cycles == 0) {
        opcode = bus->Read(PC++);
        Instruction& ins = lookup[opcode];
        cycles = ins.cycles;

        uint8_t extracycle_1 = (this->*ins.addrmode)();
        uint8_t extracycle_2 = (this->*ins.operate)();

        if (extracycle_1 && extracycle_2)
            cycles++;
    }

    cycles--;
}
