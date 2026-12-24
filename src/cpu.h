#pragma once
#include <cstdint>

#include "bus.h"

enum Flags {
    C = (1 << 0), // carry
    Z = (1 << 1), // zero
    I = (1 << 2), // interrupt disable
    D = (1 << 3), // decimal
    B = (1 << 4), // NMI or IRQ => 0; BRK or PHP => 1
    O = (1 << 5), // always 1
    V = (1 << 6), // overflow
    N = (1 << 7)  // negative
};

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
    void InitializeLookup();
    void Clock();

private:
    uint8_t GetFlag(Flags flag);
    void SetFlag(Flags flag, bool value);
    void Push(uint8_t data);
    uint8_t Pop();

private:
    // addressing modes
    uint8_t ABS();
    uint8_t ABX();
    uint8_t ABY();
    uint8_t ACC();
    uint8_t IMP();
    uint8_t IMM();
    uint8_t IND();
    uint8_t IZX();
    uint8_t IZY();
    uint8_t REL();
    uint8_t ZP0();
    uint8_t ZPX();
    uint8_t ZPY();

    // operations
    uint8_t ADC();
    uint8_t AND();
    uint8_t ASL();
    uint8_t BCC();
    uint8_t BCS();
    uint8_t BEQ();
    uint8_t BIT();
    uint8_t BMI();
    uint8_t BNE();
    uint8_t BPL();
    uint8_t BRK();
    uint8_t BVC();
    uint8_t BVS();
    uint8_t CLC();
    uint8_t CLD();
    uint8_t CLI();
    uint8_t CLV();
    uint8_t CMP();
    uint8_t CPX();
    uint8_t CPY();
    uint8_t DEC();
    uint8_t DEX();
    uint8_t DEY();
    uint8_t EOR();
    uint8_t INC();
    uint8_t INX();
    uint8_t INY();
    uint8_t JMP();
    uint8_t JSR();
    uint8_t LDA();
    uint8_t LDX();
    uint8_t LDY();
    uint8_t LSR();
    uint8_t NOP();
    uint8_t ORA();
    uint8_t PHA();
    uint8_t PHP();
    uint8_t PLA();
    uint8_t PLP();
    uint8_t ROL();
    uint8_t ROR();
    uint8_t RTI();
    uint8_t RTS();
    uint8_t SBC();
    uint8_t SEC();
    uint8_t SED();
    uint8_t SEI();
    uint8_t STA();
    uint8_t STX();
    uint8_t STY();
    uint8_t TAX();
    uint8_t TAY();
    uint8_t TSX();
    uint8_t TXA();
    uint8_t TXS();
    uint8_t TYA();
    
    uint8_t XXX(); // fallback

};

struct Instruction {
    const char *name; // debugging purposes only
    uint8_t (CPU::*operate)();
    uint8_t (CPU::*addrmode)();

    uint8_t cycles;
};

extern Instruction lookup[256];
