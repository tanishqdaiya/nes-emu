#include "bus.h"

uint8_t Bus::Read(uint16_t addr)
{
    if (addr <= 0x1FFF)
        return memory[addr & 0x07FF];
    return 0x00;
}

void Bus::Write(uint16_t addr, uint8_t data)
{
    if (addr <= 0x1FFF)
        memory[addr & 0x07FF] = data;
}
