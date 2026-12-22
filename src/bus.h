#pragma once
#include <cstdint>

class Bus {
    uint8_t memory[2048]; // 2KB CPU addressable
    
public:
    uint8_t Read(uint16_t addr);
    void Write(uint16_t addr, uint8_t data);
};
