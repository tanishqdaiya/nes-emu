#include "cpu.h"

Instruction lookup[256];

uint8_t CPU::GetFlag(Flags flag) {
    return (SR & flag) ? 1 : 0;
}

void CPU::SetFlag(Flags flag, bool value) {
    if (value)
        SR = SR | flag;
    else
        SR = (SR & ~flag);
}

void CPU::Push(uint8_t data)
{
    bus->Write(0x0100 + SP, data);
    SP--;
}

uint8_t CPU::Pop()
{
    SP++;
    return bus->Read(0x0100 + SP);
}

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

        if (ins.addrmode == &CPU::REL)
            cycles += extracycle_2;
        else if (extracycle_1 && extracycle_2)
            cycles++;
    }

    cycles--;
}

uint8_t CPU::ABS()
{
    uint8_t lo = bus->Read(PC++);
    uint8_t hi = bus->Read(PC++);
    addr_abs = (hi << 8) | lo;
    return 0;
}

uint8_t CPU::ABX()
{
    uint8_t lo = bus->Read(PC++);
    uint8_t hi = bus->Read(PC++);
    uint16_t base = (hi << 8) | lo;
    addr_abs = base + X;
    return (addr_abs & 0xFF00) != (base & 0xFF00);
}

uint8_t CPU::ABY()
{
    uint8_t lo = bus->Read(PC++);
    uint8_t hi = bus->Read(PC++);
    uint16_t base = (hi << 8) | lo;
    addr_abs = base + Y;
    return (addr_abs & 0xFF00) != (base & 0xFF00);
}

uint8_t CPU::ACC()
{
    return 0;
}

uint8_t CPU::IMP()
{
    return 0;
}

uint8_t CPU::IMM()
{
    addr_abs = PC++;
    return 0;
}

uint8_t CPU::IND()
{
    uint8_t lo = bus->Read(PC++);
    uint8_t hi = bus->Read(PC++);

    uint16_t ptr = (hi << 8) | lo;

    uint8_t tlo = bus->Read(ptr);

    // the NMOS 6502 page-wrap bug
    uint8_t thi = bus->Read((ptr & 0xFF00) | uint8_t(ptr + 1));
    
    addr_abs = (uint16_t(thi) << 8) | tlo;

    return 0;
}

uint8_t CPU::IZX()
{
    uint8_t t = bus->Read(PC++);

    uint8_t lo = bus->Read(uint8_t(t + X));
    uint8_t hi = bus->Read(uint8_t(t + X + 1));
    addr_abs = (uint16_t(hi) << 8) | lo;

    return 0;
}

uint8_t CPU::IZY()
{
    uint8_t t = bus->Read(PC++);

    uint8_t lo = bus->Read(t);
    uint8_t hi = bus->Read(uint8_t(t + 1));

    uint16_t base = (uint16_t(hi) << 8) | lo;
    addr_abs = base + Y;

    return (addr_abs & 0xFF00) != (base & 0xFF00);
}

uint8_t CPU::REL()
{
    uint16_t off = bus->Read(PC++);
    if (off & 0x80) // if signed
        off |= 0xFF00; // convert
    addr_abs = PC + off;
    return 0;
}

uint8_t CPU::ZP0()
{
    addr_abs = bus->Read(PC++);
    return 0;
}

uint8_t CPU::ZPX()
{
    addr_abs = uint8_t(bus->Read(PC++) + X);
    return 0;
}

uint8_t CPU::ZPY()
{
    addr_abs = uint8_t(bus->Read(PC++) + Y);
    return 0;
}

uint8_t CPU::ADC()
{
    uint8_t m = bus->Read(addr_abs);
    uint16_t result = A + m + GetFlag(C);
    SetFlag(C, result & 0xFF00);
    SetFlag(Z, (result & 0x00FF) == 0);
    SetFlag(N, result & 0x0080);
    SetFlag(V, (~(A ^ m) & (A ^ result)) & 0x0080);
    A = result & 0x00FF;
    return 1;
}

uint8_t CPU::AND()
{
    uint8_t m = bus->Read(addr_abs);
    uint8_t result = A & m;

    SetFlag(Z, result == 0);
    SetFlag(N, result & 0x80);

    A = result;
    return 1;
}

uint8_t CPU::ASL()
{
    uint8_t m = (opcode == 0x0A) ? A : bus->Read(addr_abs);
    uint16_t result = m << 1;

    SetFlag(C, result & 0xFF00);
    SetFlag(Z, (result & 0x00FF) == 0);
    SetFlag(N, result & 0x0080);

    // @Think if this is the right way to do things
    if (opcode == 0x0A)
        A = result & 0x00FF;
    else
        bus->Write(addr_abs, result & 0x00FF);
    
    return 0;
}

/* @Note on branching.  We already handled the signed case and used addr_abs to
 * resolve calculations.  Yes, This also made me adjust the Fetch Decode Execute
 * cycle logic for cycle calculations */
uint8_t CPU::BCC()
{
    if (GetFlag(C) == 0) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }
    
    return 0;
}

uint8_t CPU::BCS()
{
    if (GetFlag(C) == 1) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::BEQ()
{
    if (GetFlag(Z) == 1) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::BIT()
{
    uint8_t m = bus->Read(addr_abs);
    uint8_t result = A & m;

    SetFlag(Z, result == 0);
    SetFlag(N, (m & 0x80));
    SetFlag(V, (m & 0x40));

    return 0;
}

uint8_t CPU::BMI()
{
    if (GetFlag(N) == 1) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::BNE()
{
    if (GetFlag(Z) == 0) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::BPL()
{
    if (GetFlag(N) == 0) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::BRK()
{
    PC++; // skip padding

    SetFlag(B, 1);
    SetFlag(O, 1);

    Push(PC >> 8);
    Push(PC & 0x00FF);
    Push(SR | B | O);

    SetFlag(B, 0);
    SetFlag(I, 1);

    uint8_t lo = bus->Read(0xFFFE);
    uint8_t hi = bus->Read(0xFFFF);
    PC = (hi << 8) | lo;
    
    return 0;
}

uint8_t CPU::BVC()
{
    if (GetFlag(V) == 0) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::BVS()
{
    if (GetFlag(V) == 1) {
        uint16_t old_pc = PC;
        PC = addr_abs;
        return 1 + ((old_pc & 0xFF00) != (PC & 0xFF00));
    }

    return 0;
}

uint8_t CPU::CLC()
{
    SetFlag(C, 0);
    return 0;
}

uint8_t CPU::CLD()
{
    SetFlag(D, 0);
    return 0;
}

uint8_t CPU::CLI()
{
    SetFlag(I, 0);
    return 0;
}

uint8_t CPU::CLV()
{
    SetFlag(O, 0);
    return 0;
}

uint8_t CPU::CMP()
{
    uint8_t m = bus->Read(addr_abs);
    uint8_t result = A - m;

    SetFlag(Z, result == 0);
    SetFlag(N, result & 0x80);
    SetFlag(C, A >= m);
    
    return 1;
}

uint8_t CPU::CPX()
{
    uint8_t m = bus->Read(addr_abs);
    uint8_t result = X - m;

    SetFlag(Z, result == 0);
    SetFlag(N, result & 0x80);
    SetFlag(C, X >= m);
    
    return 0;
}

uint8_t CPU::CPY()
{
    uint8_t m = bus->Read(addr_abs);
    uint8_t result = Y - m;

    SetFlag(Z, result == 0);
    SetFlag(N, result & 0x80);
    SetFlag(C, Y >= m);
    
    return 0;
}

uint8_t CPU::DEC()
{
    uint8_t m = bus->Read(addr_abs);
    bus->Write(addr_abs, --m);

    SetFlag(Z, m == 0);
    SetFlag(N, m & 0x80);
    
    return 0;
}

uint8_t CPU::DEX()
{
    X = X - 1;
    SetFlag(Z, X == 0);
    SetFlag(N, X & 0x80);
    
    return 0;
}

uint8_t CPU::DEY()
{
    Y = Y - 1;
    SetFlag(Z, Y == 0);
    SetFlag(N, Y & 0x80);
    
    return 0;
}

uint8_t CPU::EOR()
{
    uint8_t m = bus->Read(addr_abs);
    A = A ^ m;
    SetFlag(Z, A == 0);
    SetFlag(N, A & 0x80);

    return 1;
}

uint8_t CPU::INC()
{
    uint8_t m = bus->Read(addr_abs);
    bus->Write(addr_abs, ++m);
    SetFlag(Z, m == 0);
    SetFlag(N, m & 0x80);
    return 0;
}

uint8_t CPU::INX()
{
    X = X + 1;
    SetFlag(Z, X == 0);
    SetFlag(N, X & 0x80);
    return 0;
}

uint8_t CPU::INY()
{
    Y = Y + 1;
    SetFlag(Z, Y == 0);
    SetFlag(N, Y & 0x80);
    return 0;
}

uint8_t CPU::JMP()
{
    PC = addr_abs;
    return 0;
}

uint8_t CPU::JSR()
{
    PC--;

    Push(PC >> 8);
    Push(PC & 0x00FF);

    PC = addr_abs;
    
    return 0;
}

uint8_t CPU::LDA()
{
    uint8_t m = bus->Read(addr_abs);
    A = m;
    SetFlag(Z, A == 0);
    SetFlag(N, A & 0x80);
    return 1;
}

uint8_t CPU::LDX()
{
    uint8_t m = bus->Read(addr_abs);
    X = m;
    SetFlag(Z, X == 0);
    SetFlag(N, X & 0x80);
    return 1;
}

uint8_t CPU::LDY()
{
    uint8_t m = bus->Read(addr_abs);
    Y = m;
    SetFlag(Z, Y == 0);
    SetFlag(N, Y & 0x80);
    return 1;
}

uint8_t CPU::LSR()
{
    uint8_t m = (opcode == 0x4A) ? A : bus->Read(addr_abs);
    uint8_t result = m >> 1;

    SetFlag(C, m & 0x01);
    SetFlag(Z, result == 0);
    SetFlag(N, 0);

    // @Think whether this is the right way to do things
    if (opcode == 0x4A)
        A = result;
    else
        bus->Write(addr_abs, result);
    return 0;
}

uint8_t CPU::NOP()
{
    return 0;
}

uint8_t CPU::ORA()
{
    uint8_t m = bus->Read(addr_abs);
    A = A | m;
    SetFlag(Z, A == 0);
    SetFlag(N, A & 0x80);
    return 1;
}

uint8_t CPU::PHA()
{
    Push(A);
    return 0;
}

uint8_t CPU::PHP()
{
    Push(SR | B | O);
    return 0;
}

uint8_t CPU::PLA()
{
    A = Pop();

    SetFlag(Z, A == 0);
    SetFlag(N, A & 0x80);
    
    return 0;
}

uint8_t CPU::PLP()
{
    SR = Pop();
    SetFlag(B, 0);
    SetFlag(O, 1);
    return 0;
}

uint8_t CPU::ROL()
{
    uint8_t m = (opcode == 0x2A) ? A : bus->Read(addr_abs);
    uint16_t result = (m << 1) | GetFlag(C);

    SetFlag(C, result & 0xFF00);
    SetFlag(Z, (result & 0x00FF) == 0);
    SetFlag(N, result & 0x0080);

    // @Think whether this is the right way to do things
    if (opcode == 0x2A)
        A = result;
    else
        bus->Write(addr_abs, result & 0x00FF);
    return 0;
}

uint8_t CPU::ROR()
{
    uint8_t m = (opcode == 0x6A) ? A : bus->Read(addr_abs);
    uint16_t result = (GetFlag(C) << 7) | (m >> 1);

    SetFlag(C, m & 0x01);
    SetFlag(Z, result == 0);
    SetFlag(N, result & 0x80);

    // @Think whether this is the right way to do things
    if (opcode == 0x6A)
        A = result;
    else
        bus->Write(addr_abs, result);
    return 0;
}

uint8_t CPU::RTI()
{
    SetFlag(B, 0);
    SetFlag(O, 1);

    SR = Pop();

    SetFlag(B, 0);
    SetFlag(O, 1);

    uint8_t lo = Pop();
    uint8_t hi = Pop();

    PC = (hi << 8) | lo;
    
    return 0;
}

uint8_t CPU::RTS()
{
    uint8_t lo = Pop();
    uint8_t hi = Pop();

    PC = (hi << 8) | lo;
    PC++;
    return 0;
}

uint8_t CPU::SBC()
{
    uint8_t m = bus->Read(addr_abs);
    uint16_t result = A + (m ^ 0xFF) + GetFlag(C);

    SetFlag(C, result & 0xFF00);
    SetFlag(Z, (result & 0x00FF) == 0);
    SetFlag(V, (result ^ A) & (result ^ m) & 0x0080);
    SetFlag(N, result & 0x0080);

    A = result & 0x00FF;
    return 1;
}

uint8_t CPU::SEC()
{
    SetFlag(C, 1);
    return 0;
}

uint8_t CPU::SED()
{
    SetFlag(D, 1);
    return 0;
}

uint8_t CPU::SEI()
{
    SetFlag(I, 1);
    return 0;
}

uint8_t CPU::STA()
{
    bus->Write(addr_abs, A);
    return 0;
}

uint8_t CPU::STX()
{
    bus->Write(addr_abs, X);
    return 0;
}

uint8_t CPU::STY()
{
    bus->Write(addr_abs, Y);
    return 0;
}

uint8_t CPU::TAX()
{
    X = A;
    SetFlag(Z, X == 0);
    SetFlag(N, X & 0x80);
    return 0;
}

uint8_t CPU::TAY()
{
    Y = A;
    SetFlag(Z, Y == 0);
    SetFlag(N, Y & 0x80);
    return 0;
}

uint8_t CPU::TSX()
{
    X = SP;
    SetFlag(Z, X == 0);
    SetFlag(N, X & 0x80);
    return 0;
}

uint8_t CPU::TXA()
{
    A = X;
    SetFlag(Z, A == 0);
    SetFlag(N, A & 0x80);
    return 0;
}

uint8_t CPU::TXS()
{
    SP = X;
    return 0;
}

uint8_t CPU::TYA()
{
    A = Y;
    SetFlag(Z, A == 0);
    SetFlag(N, A & 0x80);
    return 0;
}

uint8_t CPU::XXX()
{
    return 0;
}

void CPU::InitializeLookup()
{
    for (int i = 0; i < 256; ++i)
        lookup[i] = { "???", &CPU::XXX, &CPU::IMP, 2 };

     // ADC
    lookup[0x69] = { "ADC", &CPU::ADC, &CPU::IMM, 2 };
    lookup[0x65] = { "ADC", &CPU::ADC, &CPU::ZP0, 3 };
    lookup[0x75] = { "ADC", &CPU::ADC, &CPU::ZPX, 4 };
    lookup[0x6D] = { "ADC", &CPU::ADC, &CPU::ABS, 4 };
    lookup[0x7D] = { "ADC", &CPU::ADC, &CPU::ABX, 4 };
    lookup[0x79] = { "ADC", &CPU::ADC, &CPU::ABY, 4 };
    lookup[0x61] = { "ADC", &CPU::ADC, &CPU::IZX, 6 };
    lookup[0x71] = { "ADC", &CPU::ADC, &CPU::IZY, 5 };

    // AND
    lookup[0x29] = { "AND", &CPU::AND, &CPU::IMM, 2 };
    lookup[0x25] = { "AND", &CPU::AND, &CPU::ZP0, 3 };
    lookup[0x35] = { "AND", &CPU::AND, &CPU::ZPX, 4 };
    lookup[0x2D] = { "AND", &CPU::AND, &CPU::ABS, 4 };
    lookup[0x3D] = { "AND", &CPU::AND, &CPU::ABX, 4 };
    lookup[0x39] = { "AND", &CPU::AND, &CPU::ABY, 4 };
    lookup[0x21] = { "AND", &CPU::AND, &CPU::IZX, 6 };
    lookup[0x31] = { "AND", &CPU::AND, &CPU::IZY, 5 };

    // ASL
    lookup[0x0A] = { "ASL", &CPU::ASL, &CPU::ACC, 2 };
    lookup[0x06] = { "ASL", &CPU::ASL, &CPU::ZP0, 5 };
    lookup[0x16] = { "ASL", &CPU::ASL, &CPU::ZPX, 6 };
    lookup[0x0E] = { "ASL", &CPU::ASL, &CPU::ABS, 6 };
    lookup[0x1E] = { "ASL", &CPU::ASL, &CPU::ABX, 7 };

    // Branches
    lookup[0x90] = { "BCC", &CPU::BCC, &CPU::REL, 2 };
    lookup[0xB0] = { "BCS", &CPU::BCS, &CPU::REL, 2 };
    lookup[0xF0] = { "BEQ", &CPU::BEQ, &CPU::REL, 2 };
    lookup[0x30] = { "BMI", &CPU::BMI, &CPU::REL, 2 };
    lookup[0xD0] = { "BNE", &CPU::BNE, &CPU::REL, 2 };
    lookup[0x10] = { "BPL", &CPU::BPL, &CPU::REL, 2 };
    lookup[0x50] = { "BVC", &CPU::BVC, &CPU::REL, 2 };
    lookup[0x70] = { "BVS", &CPU::BVS, &CPU::REL, 2 };

    // BIT
    lookup[0x24] = { "BIT", &CPU::BIT, &CPU::ZP0, 3 };
    lookup[0x2C] = { "BIT", &CPU::BIT, &CPU::ABS, 4 };

    // BRK
    lookup[0x00] = { "BRK", &CPU::BRK, &CPU::IMP, 7 };

    // CLC, CLD, CLI, CLV
    lookup[0x18] = { "CLC", &CPU::CLC, &CPU::IMP, 2 };
    lookup[0xD8] = { "CLD", &CPU::CLD, &CPU::IMP, 2 };
    lookup[0x58] = { "CLI", &CPU::CLI, &CPU::IMP, 2 };
    lookup[0xB8] = { "CLV", &CPU::CLV, &CPU::IMP, 2 };

    // CMP
    lookup[0xC9] = { "CMP", &CPU::CMP, &CPU::IMM, 2 };
    lookup[0xC5] = { "CMP", &CPU::CMP, &CPU::ZP0, 3 };
    lookup[0xD5] = { "CMP", &CPU::CMP, &CPU::ZPX, 4 };
    lookup[0xCD] = { "CMP", &CPU::CMP, &CPU::ABS, 4 };
    lookup[0xDD] = { "CMP", &CPU::CMP, &CPU::ABX, 4 };
    lookup[0xD9] = { "CMP", &CPU::CMP, &CPU::ABY, 4 };
    lookup[0xC1] = { "CMP", &CPU::CMP, &CPU::IZX, 6 };
    lookup[0xD1] = { "CMP", &CPU::CMP, &CPU::IZY, 5 };

    // CPX
    lookup[0xE0] = { "CPX", &CPU::CPX, &CPU::IMM, 2 };
    lookup[0xE4] = { "CPX", &CPU::CPX, &CPU::ZP0, 3 };
    lookup[0xEC] = { "CPX", &CPU::CPX, &CPU::ABS, 4 };

    // CPY
    lookup[0xC0] = { "CPY", &CPU::CPY, &CPU::IMM, 2 };
    lookup[0xC4] = { "CPY", &CPU::CPY, &CPU::ZP0, 3 };
    lookup[0xCC] = { "CPY", &CPU::CPY, &CPU::ABS, 4 };

    // DEC
    lookup[0xC6] = { "DEC", &CPU::DEC, &CPU::ZP0, 5 };
    lookup[0xD6] = { "DEC", &CPU::DEC, &CPU::ZPX, 6 };
    lookup[0xCE] = { "DEC", &CPU::DEC, &CPU::ABS, 6 };
    lookup[0xDE] = { "DEC", &CPU::DEC, &CPU::ABX, 7 };

    // DEX, DEY
    lookup[0xCA] = { "DEX", &CPU::DEX, &CPU::IMP, 2 };
    lookup[0x88] = { "DEY", &CPU::DEY, &CPU::IMP, 2 };

    // EOR
    lookup[0x49] = { "EOR", &CPU::EOR, &CPU::IMM, 2 };
    lookup[0x45] = { "EOR", &CPU::EOR, &CPU::ZP0, 3 };
    lookup[0x55] = { "EOR", &CPU::EOR, &CPU::ZPX, 4 };
    lookup[0x4D] = { "EOR", &CPU::EOR, &CPU::ABS, 4 };
    lookup[0x5D] = { "EOR", &CPU::EOR, &CPU::ABX, 4 };
    lookup[0x59] = { "EOR", &CPU::EOR, &CPU::ABY, 4 };
    lookup[0x41] = { "EOR", &CPU::EOR, &CPU::IZX, 6 };
    lookup[0x51] = { "EOR", &CPU::EOR, &CPU::IZY, 5 };

    // INC
    lookup[0xE6] = { "INC", &CPU::INC, &CPU::ZP0, 5 };
    lookup[0xF6] = { "INC", &CPU::INC, &CPU::ZPX, 6 };
    lookup[0xEE] = { "INC", &CPU::INC, &CPU::ABS, 6 };
    lookup[0xFE] = { "INC", &CPU::INC, &CPU::ABX, 7 };

    // INX, INY
    lookup[0xE8] = { "INX", &CPU::INX, &CPU::IMP, 2 };
    lookup[0xC8] = { "INY", &CPU::INY, &CPU::IMP, 2 };

    // JMP
    lookup[0x4C] = { "JMP", &CPU::JMP, &CPU::ABS, 3 };
    lookup[0x6C] = { "JMP", &CPU::JMP, &CPU::IND, 5 };

    // JSR
    lookup[0x20] = { "JSR", &CPU::JSR, &CPU::ABS, 6 };

    // LDA
    lookup[0xA9] = { "LDA", &CPU::LDA, &CPU::IMM, 2 };
    lookup[0xA5] = { "LDA", &CPU::LDA, &CPU::ZP0, 3 };
    lookup[0xB5] = { "LDA", &CPU::LDA, &CPU::ZPX, 4 };
    lookup[0xAD] = { "LDA", &CPU::LDA, &CPU::ABS, 4 };
    lookup[0xBD] = { "LDA", &CPU::LDA, &CPU::ABX, 4 };
    lookup[0xB9] = { "LDA", &CPU::LDA, &CPU::ABY, 4 };
    lookup[0xA1] = { "LDA", &CPU::LDA, &CPU::IZX, 6 };
    lookup[0xB1] = { "LDA", &CPU::LDA, &CPU::IZY, 5 };

    // LDX
    lookup[0xA2] = { "LDX", &CPU::LDX, &CPU::IMM, 2 };
    lookup[0xA6] = { "LDX", &CPU::LDX, &CPU::ZP0, 3 };
    lookup[0xB6] = { "LDX", &CPU::LDX, &CPU::ZPY, 4 };
    lookup[0xAE] = { "LDX", &CPU::LDX, &CPU::ABS, 4 };
    lookup[0xBE] = { "LDX", &CPU::LDX, &CPU::ABY, 4 };

    // LDY
    lookup[0xA0] = { "LDY", &CPU::LDY, &CPU::IMM, 2 };
    lookup[0xA4] = { "LDY", &CPU::LDY, &CPU::ZP0, 3 };
    lookup[0xB4] = { "LDY", &CPU::LDY, &CPU::ZPX, 4 };
    lookup[0xAC] = { "LDY", &CPU::LDY, &CPU::ABS, 4 };
    lookup[0xBC] = { "LDY", &CPU::LDY, &CPU::ABX, 4 };

    // LSR
    lookup[0x4A] = { "LSR", &CPU::LSR, &CPU::ACC, 2 };
    lookup[0x46] = { "LSR", &CPU::LSR, &CPU::ZP0, 5 };
    lookup[0x56] = { "LSR", &CPU::LSR, &CPU::ZPX, 6 };
    lookup[0x4E] = { "LSR", &CPU::LSR, &CPU::ABS, 6 };
    lookup[0x5E] = { "LSR", &CPU::LSR, &CPU::ABX, 7 };

    // NOP
    lookup[0xEA] = { "NOP", &CPU::NOP, &CPU::IMP, 2 };

    // ORA
    lookup[0x09] = { "ORA", &CPU::ORA, &CPU::IMM, 2 };
    lookup[0x05] = { "ORA", &CPU::ORA, &CPU::ZP0, 3 };
    lookup[0x15] = { "ORA", &CPU::ORA, &CPU::ZPX, 4 };
    lookup[0x0D] = { "ORA", &CPU::ORA, &CPU::ABS, 4 };
    lookup[0x1D] = { "ORA", &CPU::ORA, &CPU::ABX, 4 };
    lookup[0x19] = { "ORA", &CPU::ORA, &CPU::ABY, 4 };
    lookup[0x01] = { "ORA", &CPU::ORA, &CPU::IZX, 6 };
    lookup[0x11] = { "ORA", &CPU::ORA, &CPU::IZY, 5 };

    // Stack
    lookup[0x48] = { "PHA", &CPU::PHA, &CPU::IMP, 3 };
    lookup[0x08] = { "PHP", &CPU::PHP, &CPU::IMP, 3 };
    lookup[0x68] = { "PLA", &CPU::PLA, &CPU::IMP, 4 };
    lookup[0x28] = { "PLP", &CPU::PLP, &CPU::IMP, 4 };

    // ROL
    lookup[0x2A] = { "ROL", &CPU::ROL, &CPU::ACC, 2 };
    lookup[0x26] = { "ROL", &CPU::ROL, &CPU::ZP0, 5 };
    lookup[0x36] = { "ROL", &CPU::ROL, &CPU::ZPX, 6 };
    lookup[0x2E] = { "ROL", &CPU::ROL, &CPU::ABS, 6 };
    lookup[0x3E] = { "ROL", &CPU::ROL, &CPU::ABX, 7 };

    // ROR
    lookup[0x6A] = { "ROR", &CPU::ROR, &CPU::ACC, 2 };
    lookup[0x66] = { "ROR", &CPU::ROR, &CPU::ZP0, 5 };
    lookup[0x76] = { "ROR", &CPU::ROR, &CPU::ZPX, 6 };
    lookup[0x6E] = { "ROR", &CPU::ROR, &CPU::ABS, 6 };
    lookup[0x7E] = { "ROR", &CPU::ROR, &CPU::ABX, 7 };

    // RTI, RTS
    lookup[0x40] = { "RTI", &CPU::RTI, &CPU::IMP, 6 };
    lookup[0x60] = { "RTS", &CPU::RTS, &CPU::IMP, 6 };

    // SBC
    lookup[0xE9] = { "SBC", &CPU::SBC, &CPU::IMM, 2 };
    lookup[0xE5] = { "SBC", &CPU::SBC, &CPU::ZP0, 3 };
    lookup[0xF5] = { "SBC", &CPU::SBC, &CPU::ZPX, 4 };
    lookup[0xED] = { "SBC", &CPU::SBC, &CPU::ABS, 4 };
    lookup[0xFD] = { "SBC", &CPU::SBC, &CPU::ABX, 4 };
    lookup[0xF9] = { "SBC", &CPU::SBC, &CPU::ABY, 4 };
    lookup[0xE1] = { "SBC", &CPU::SBC, &CPU::IZX, 6 };
    lookup[0xF1] = { "SBC", &CPU::SBC, &CPU::IZY, 5 };

    // SEC, SED, SEI
    lookup[0x38] = { "SEC", &CPU::SEC, &CPU::IMP, 2 };
    lookup[0xF8] = { "SED", &CPU::SED, &CPU::IMP, 2 };
    lookup[0x78] = { "SEI", &CPU::SEI, &CPU::IMP, 2 };

    // STA
    lookup[0x85] = { "STA", &CPU::STA, &CPU::ZP0, 3 };
    lookup[0x95] = { "STA", &CPU::STA, &CPU::ZPX, 4 };
    lookup[0x8D] = { "STA", &CPU::STA, &CPU::ABS, 4 };
    lookup[0x9D] = { "STA", &CPU::STA, &CPU::ABX, 5 };
    lookup[0x99] = { "STA", &CPU::STA, &CPU::ABY, 5 };
    lookup[0x81] = { "STA", &CPU::STA, &CPU::IZX, 6 };
    lookup[0x91] = { "STA", &CPU::STA, &CPU::IZY, 6 };

    // STX
    lookup[0x86] = { "STX", &CPU::STX, &CPU::ZP0, 3 };
    lookup[0x96] = { "STX", &CPU::STX, &CPU::ZPY, 4 };
    lookup[0x8E] = { "STX", &CPU::STX, &CPU::ABS, 4 };

    // STY
    lookup[0x84] = { "STY", &CPU::STY, &CPU::ZP0, 3 };
    lookup[0x94] = { "STY", &CPU::STY, &CPU::ZPX, 4 };
    lookup[0x8C] = { "STY", &CPU::STY, &CPU::ABS, 4 };

    // Transfers
    lookup[0xAA] = { "TAX", &CPU::TAX, &CPU::IMP, 2 };
    lookup[0xA8] = { "TAY", &CPU::TAY, &CPU::IMP, 2 };
    lookup[0xBA] = { "TSX", &CPU::TSX, &CPU::IMP, 2 };
    lookup[0x8A] = { "TXA", &CPU::TXA, &CPU::IMP, 2 };
    lookup[0x9A] = { "TXS", &CPU::TXS, &CPU::IMP, 2 };
    lookup[0x98] = { "TYA", &CPU::TYA, &CPU::IMP, 2 };
}
