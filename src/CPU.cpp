#include "CPU.hpp"
#include <iostream>

void CPU::connectBus(Bus& b)
{
    bus = &b;
}

uint8_t CPU::read(uint16_t address)
{
    return bus->cpuRead(address);
}

void CPU::write(uint16_t address, uint8_t data)
{
    bus->cpuWrite(address, data);
}

bool CPU::getFlag(Flags flag) const
{
    return (status & flag) != 0;
}

void CPU::setFlag(Flags flag, bool value)
{
    if (value)
    {
        status |= flag;
    }
    else
    {
        status &= ~flag;
    }
}

void CPU::reset()
{
    a = 0;
    x = 0;
    y = 0;

    sp = 0xFD;

    totalCycles = 0;

    status = U | I;

    uint16_t low = read(0xFFFC);
    uint16_t high = read(0xFFFD);

    pc = (high << 8) | low;
}

uint8_t CPU::fetchByte()
{
    uint8_t value = read(pc);
    pc++;
    return value;
}

void CPU::updateZeroNegative(uint8_t value)
{
    setFlag(Z, value == 0);
    setFlag(N, (value & 0x80) != 0);
}

bool CPU::step()
{
    uint16_t instructionAddress = pc;
    uint8_t opcode = fetchByte();

    pageCrossed = false;

    switch (opcode)
    {
    case 0x78: // SEI
        setFlag(I, true);
        totalCycles += 2;
        break;

    case 0xD8: // CLD
        setFlag(D, false);
        totalCycles += 2;
        break;

    case 0xA9: // LDA immediate
        a = fetchByte();
        updateZeroNegative(a);
        totalCycles += 2;
        break;

    case 0xA2: // LDX immediate
        x = fetchByte();
        updateZeroNegative(x);
        totalCycles += 2;
        break;

    case 0xA0: // LDY immediate
        y = fetchByte();
        updateZeroNegative(y);
        totalCycles += 2;
        break;

    case 0x9A: // TXS
        sp = x;
        totalCycles += 2;
        break;

    case 0xEA: // NOP
        totalCycles += 2;
        break;

        // STA - Store accumulator

    case 0x85: // Zero page
        write(zeroPage(), a);
        totalCycles += 3;
        break;

    case 0x95: // Zero page X
        write(zeroPageX(), a);
        totalCycles += 4;
        break;

    case 0x8D: // Absolute
        write(absolute(), a);
        totalCycles += 4;
        break;

    case 0x9D: // Absolute X
        write(absoluteX(), a);
        totalCycles += 5;
        break;

    case 0x99: // Absolute Y
        write(absoluteY(), a);
        totalCycles += 5;
        break;

        // STX - Store X register

    case 0x86:
        write(zeroPage(), x);
        totalCycles += 3;
        break;

    case 0x96:
        write(zeroPageY(), x);
        totalCycles += 4;
        break;

    case 0x8E:
        write(absolute(), x);
        totalCycles += 4;
        break;

        // STY - Store Y register

    case 0x84:
        write(zeroPage(), y);
        totalCycles += 3;
        break;

    case 0x94:
        write(zeroPageX(), y);
        totalCycles += 4;
        break;

    case 0x8C:
        write(absolute(), y);
        totalCycles += 4;
        break;

    case 0xA5: // Zero page
        a = read(zeroPage());
        updateZeroNegative(a);
        totalCycles += 3;
        break;

    case 0xB5: // Zero page X
        a = read(zeroPageX());
        updateZeroNegative(a);
        totalCycles += 4;
        break;

    case 0xAD: // Absolute
        a = read(absolute());
        updateZeroNegative(a);
        totalCycles += 4;
        break;

    case 0xBD: // Absolute X
        a = read(absoluteX());
        updateZeroNegative(a);
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xB9: // Absolute Y
        a = read(absoluteY());
        updateZeroNegative(a);
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xA1: // Indexed indirect
        a = read(indexedIndirect());
        updateZeroNegative(a);
        totalCycles += 6;
        break;

    case 0xB1: // Indirect indexed
        a = read(indirectIndexed());
        updateZeroNegative(a);
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

    case 0xA6: // Zero page
        x = read(zeroPage());
        updateZeroNegative(x);
        totalCycles += 3;
        break;

    case 0xB6: // Zero page Y
        x = read(zeroPageY());
        updateZeroNegative(x);
        totalCycles += 4;
        break;

    case 0xAE: // Absolute
        x = read(absolute());
        updateZeroNegative(x);
        totalCycles += 4;
        break;

    case 0xBE: // Absolute Y
        x = read(absoluteY());
        updateZeroNegative(x);
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xA4: // Zero page
        y = read(zeroPage());
        updateZeroNegative(y);
        totalCycles += 3;
        break;

    case 0xB4: // Zero page X
        y = read(zeroPageX());
        updateZeroNegative(y);
        totalCycles += 4;
        break;

    case 0xAC: // Absolute
        y = read(absolute());
        updateZeroNegative(y);
        totalCycles += 4;
        break;

    case 0xBC: // Absolute X
        y = read(absoluteX());
        updateZeroNegative(y);
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x81: // STA indexed indirect
        write(indexedIndirect(), a);
        totalCycles += 6;
        break;

    case 0x91: // STA indirect indexed
        write(indirectIndexed(), a);
        totalCycles += 6;
        break;

        // Branch instructions

    case 0x10: // BPL - Branch if plus
        branch(!getFlag(N));
        break;

    case 0x30: // BMI - Branch if minus
        branch(getFlag(N));
        break;

    case 0x50: // BVC - Branch if overflow clear
        branch(!getFlag(V));
        break;

    case 0x70: // BVS - Branch if overflow set
        branch(getFlag(V));
        break;

    case 0x90: // BCC - Branch if carry clear
        branch(!getFlag(C));
        break;

    case 0xB0: // BCS - Branch if carry set
        branch(getFlag(C));
        break;

    case 0xD0: // BNE - Branch if not equal
        branch(!getFlag(Z));
        break;

    case 0xF0: // BEQ - Branch if equal
        branch(getFlag(Z));
        break;

    case 0xC9: // Immediate
        compare(a, fetchByte());
        totalCycles += 2;
        break;

    case 0xC5: // Zero page
        compare(a, read(zeroPage()));
        totalCycles += 3;
        break;

    case 0xD5: // Zero page X
        compare(a, read(zeroPageX()));
        totalCycles += 4;
        break;

    case 0xCD: // Absolute
        compare(a, read(absolute()));
        totalCycles += 4;
        break;

    case 0xDD: // Absolute X
        compare(a, read(absoluteX()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xD9: // Absolute Y
        compare(a, read(absoluteY()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xC1: // Indexed indirect
        compare(a, read(indexedIndirect()));
        totalCycles += 6;
        break;

    case 0xD1: // Indirect indexed
        compare(a, read(indirectIndexed()));
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

    case 0xE0: // Immediate
        compare(x, fetchByte());
        totalCycles += 2;
        break;

    case 0xE4: // Zero page
        compare(x, read(zeroPage()));
        totalCycles += 3;
        break;

    case 0xEC: // Absolute
        compare(x, read(absolute()));
        totalCycles += 4;
        break;

    case 0xC0: // Immediate
        compare(y, fetchByte());
        totalCycles += 2;
        break;

    case 0xC4: // Zero page
        compare(y, read(zeroPage()));
        totalCycles += 3;
        break;

    case 0xCC: // Absolute
        compare(y, read(absolute()));
        totalCycles += 4;
        break;

    case 0xAA: // TAX - Transfer A to X
        x = a;
        updateZeroNegative(x);
        totalCycles += 2;
        break;

    case 0xA8: // TAY - Transfer A to Y
        y = a;
        updateZeroNegative(y);
        totalCycles += 2;
        break;

    case 0x8A: // TXA - Transfer X to A
        a = x;
        updateZeroNegative(a);
        totalCycles += 2;
        break;

    case 0x98: // TYA - Transfer Y to A
        a = y;
        updateZeroNegative(a);
        totalCycles += 2;
        break;

    case 0xBA: // TSX - Transfer SP to X
        x = sp;
        updateZeroNegative(x);
        totalCycles += 2;
        break;

        // ADC - Add with carry

    case 0x69: // Immediate
        adc(fetchByte());
        totalCycles += 2;
        break;

    case 0x65: // Zero page
        adc(read(zeroPage()));
        totalCycles += 3;
        break;

    case 0x75: // Zero page X
        adc(read(zeroPageX()));
        totalCycles += 4;
        break;

    case 0x6D: // Absolute
        adc(read(absolute()));
        totalCycles += 4;
        break;

    case 0x7D: // Absolute X
        adc(read(absoluteX()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x79: // Absolute Y
        adc(read(absoluteY()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x61: // Indexed indirect
        adc(read(indexedIndirect()));
        totalCycles += 6;
        break;

    case 0x71: // Indirect indexed
        adc(read(indirectIndexed()));
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

        // SBC - Subtract with carry

    case 0xE9: // Immediate
        sbc(fetchByte());
        totalCycles += 2;
        break;

    case 0xE5: // Zero page
        sbc(read(zeroPage()));
        totalCycles += 3;
        break;

    case 0xF5: // Zero page X
        sbc(read(zeroPageX()));
        totalCycles += 4;
        break;

    case 0xED: // Absolute
        sbc(read(absolute()));
        totalCycles += 4;
        break;

    case 0xFD: // Absolute X
        sbc(read(absoluteX()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xF9: // Absolute Y
        sbc(read(absoluteY()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0xE1: // Indexed indirect
        sbc(read(indexedIndirect()));
        totalCycles += 6;
        break;

    case 0xF1: // Indirect indexed
        sbc(read(indirectIndexed()));
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

    case 0x18: // CLC - Clear carry
        setFlag(C, false);
        totalCycles += 2;
        break;

    case 0x38: // SEC - Set carry
        setFlag(C, true);
        totalCycles += 2;
        break;

    case 0x58: // CLI - Clear interrupt disable
        setFlag(I, false);
        totalCycles += 2;
        break;

    case 0xB8: // CLV - Clear overflow
        setFlag(V, false);
        totalCycles += 2;
        break;

    case 0xF8: // SED - Set decimal flag
        setFlag(D, true);
        totalCycles += 2;
        break;

        // AND - Bitwise AND

    case 0x29: // Immediate
        andOp(fetchByte());
        totalCycles += 2;
        break;

    case 0x25: // Zero page
        andOp(read(zeroPage()));
        totalCycles += 3;
        break;

    case 0x35: // Zero page X
        andOp(read(zeroPageX()));
        totalCycles += 4;
        break;

    case 0x2D: // Absolute
        andOp(read(absolute()));
        totalCycles += 4;
        break;

    case 0x3D: // Absolute X
        andOp(read(absoluteX()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x39: // Absolute Y
        andOp(read(absoluteY()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x21: // Indexed indirect
        andOp(read(indexedIndirect()));
        totalCycles += 6;
        break;

    case 0x31: // Indirect indexed
        andOp(read(indirectIndexed()));
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

        // ORA - Bitwise OR

    case 0x09:
        ora(fetchByte());
        totalCycles += 2;
        break;

    case 0x05:
        ora(read(zeroPage()));
        totalCycles += 3;
        break;

    case 0x15:
        ora(read(zeroPageX()));
        totalCycles += 4;
        break;

    case 0x0D:
        ora(read(absolute()));
        totalCycles += 4;
        break;

    case 0x1D:
        ora(read(absoluteX()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x19:
        ora(read(absoluteY()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x01:
        ora(read(indexedIndirect()));
        totalCycles += 6;
        break;

    case 0x11:
        ora(read(indirectIndexed()));
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

        // EOR - Bitwise XOR

    case 0x49:
        eor(fetchByte());
        totalCycles += 2;
        break;

    case 0x45:
        eor(read(zeroPage()));
        totalCycles += 3;
        break;

    case 0x55:
        eor(read(zeroPageX()));
        totalCycles += 4;
        break;

    case 0x4D:
        eor(read(absolute()));
        totalCycles += 4;
        break;

    case 0x5D:
        eor(read(absoluteX()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x59:
        eor(read(absoluteY()));
        totalCycles += 4 + (pageCrossed ? 1 : 0);
        break;

    case 0x41:
        eor(read(indexedIndirect()));
        totalCycles += 6;
        break;

    case 0x51:
        eor(read(indirectIndexed()));
        totalCycles += 5 + (pageCrossed ? 1 : 0);
        break;

        // BIT - Bit test

    case 0x24: // Zero page
        bit(read(zeroPage()));
        totalCycles += 3;
        break;

    case 0x2C: // Absolute
        bit(read(absolute()));
        totalCycles += 4;
        break;

        // INC - Increment memory

    case 0xE6:
        inc(zeroPage());
        totalCycles += 5;
        break;

    case 0xF6:
        inc(zeroPageX());
        totalCycles += 6;
        break;

    case 0xEE:
        inc(absolute());
        totalCycles += 6;
        break;

    case 0xFE:
        inc(absoluteX());
        totalCycles += 7;
        break;

        // DEC - Decrement memory

    case 0xC6:
        dec(zeroPage());
        totalCycles += 5;
        break;

    case 0xD6:
        dec(zeroPageX());
        totalCycles += 6;
        break;

    case 0xCE:
        dec(absolute());
        totalCycles += 6;
        break;

    case 0xDE:
        dec(absoluteX());
        totalCycles += 7;
        break;

        // Register increments and decrements

    case 0xE8: // INX
        x++;
        updateZeroNegative(x);
        totalCycles += 2;
        break;

    case 0xCA: // DEX
        x--;
        updateZeroNegative(x);
        totalCycles += 2;
        break;

    case 0xC8: // INY
        y++;
        updateZeroNegative(y);
        totalCycles += 2;
        break;

    case 0x88: // DEY
        y--;
        updateZeroNegative(y);
        totalCycles += 2;
        break;

    case 0x0A: // Accumulator
        a = asl(a);
        totalCycles += 2;
        break;

    case 0x06: // Zero page
    {
        uint16_t address = zeroPage();
        write(address, asl(read(address)));
        totalCycles += 5;
        break;
    }

    case 0x16: // Zero page X
    {
        uint16_t address = zeroPageX();
        write(address, asl(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x0E: // Absolute
    {
        uint16_t address = absolute();
        write(address, asl(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x1E: // Absolute X
    {
        uint16_t address = absoluteX();
        write(address, asl(read(address)));
        totalCycles += 7;
        break;
    }

    case 0x4A:
        a = lsr(a);
        totalCycles += 2;
        break;

    case 0x46:
    {
        uint16_t address = zeroPage();
        write(address, lsr(read(address)));
        totalCycles += 5;
        break;
    }

    case 0x56:
    {
        uint16_t address = zeroPageX();
        write(address, lsr(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x4E:
    {
        uint16_t address = absolute();
        write(address, lsr(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x5E:
    {
        uint16_t address = absoluteX();
        write(address, lsr(read(address)));
        totalCycles += 7;
        break;
    }

    case 0x2A:
        a = rol(a);
        totalCycles += 2;
        break;

    case 0x26:
    {
        uint16_t address = zeroPage();
        write(address, rol(read(address)));
        totalCycles += 5;
        break;
    }

    case 0x36:
    {
        uint16_t address = zeroPageX();
        write(address, rol(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x2E:
    {
        uint16_t address = absolute();
        write(address, rol(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x3E:
    {
        uint16_t address = absoluteX();
        write(address, rol(read(address)));
        totalCycles += 7;
        break;
    }

    case 0x6A:
        a = ror(a);
        totalCycles += 2;
        break;

    case 0x66:
    {
        uint16_t address = zeroPage();
        write(address, ror(read(address)));
        totalCycles += 5;
        break;
    }

    case 0x76:
    {
        uint16_t address = zeroPageX();
        write(address, ror(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x6E:
    {
        uint16_t address = absolute();
        write(address, ror(read(address)));
        totalCycles += 6;
        break;
    }

    case 0x7E:
    {
        uint16_t address = absoluteX();
        write(address, ror(read(address)));
        totalCycles += 7;
        break;
    }

    case 0x48: // PHA
        push(a);
        totalCycles += 3;
        break;

    case 0x68: // PLA
        a = pull();
        updateZeroNegative(a);
        totalCycles += 4;
        break;

    case 0x08: // PHP
        push(static_cast<uint8_t>(status | B | U));
        totalCycles += 3;
        break;

    case 0x28: // PLP
        status = pull();
        setFlag(B, false);
        setFlag(U, true);
        totalCycles += 4;
        break;

    case 0x4C: // JMP Absolute
        pc = absolute();
        totalCycles += 3;
        break;

    case 0x6C: // JMP Indirect
        pc = indirect();
        totalCycles += 5;
        break;

    case 0x20: // JSR
    {
        uint16_t address = absolute();

        pushWord(static_cast<uint16_t>(pc - 1));

        pc = address;

        totalCycles += 6;
        break;
    }

    case 0x60: // RTS
        pc = static_cast<uint16_t>(pullWord() + 1);
        totalCycles += 6;
        break;

    case 0x00: // BRK
    {
        fetchByte();

        pushWord(pc);

        push(static_cast<uint8_t>(status | B | U));

        setFlag(I, true);

        uint16_t low = read(0xFFFE);
        uint16_t high = read(0xFFFF);

        pc = (high << 8) | low;

        totalCycles += 7;
        break;
    }

    case 0x40: // RTI
        status = pull();

        setFlag(B, false);
        setFlag(U, true);

        pc = pullWord();

        totalCycles += 6;
        break;

    default:
        std::cout << "Unimplemented opcode: $"
            << std::hex
            << static_cast<int>(opcode)
            << " at $" << instructionAddress
            << "\n";

        pc = instructionAddress;
        return false;
    }

    return true;
}

uint16_t CPU::fetchWord()
{
    uint16_t low = fetchByte();
    uint16_t high = fetchByte();

    return (high << 8) | low;
}

uint16_t CPU::zeroPage()
{
    return fetchByte();
}

uint16_t CPU::zeroPageX()
{
    return (fetchByte() + x) & 0xFF;
}

uint16_t CPU::zeroPageY()
{
    return (fetchByte() + y) & 0xFF;
}

uint16_t CPU::absolute()
{
    return fetchWord();
}

uint16_t CPU::absoluteX()
{
    uint16_t base = fetchWord();
    uint16_t address = static_cast<uint16_t>(base + x);

    pageCrossed = (base & 0xFF00) !=
        (address & 0xFF00);

    return address;
}

uint16_t CPU::absoluteY()
{
    uint16_t base = fetchWord();
    uint16_t address = static_cast<uint16_t>(base + y);

    pageCrossed = (base & 0xFF00) !=
        (address & 0xFF00);

    return address;
}

uint16_t CPU::indexedIndirect()
{
    uint8_t pointer =
        static_cast<uint8_t>(fetchByte() + x);

    uint16_t low = read(pointer);

    uint16_t high = read(
        static_cast<uint8_t>(pointer + 1)
    );

    return (high << 8) | low;
}

uint16_t CPU::indirectIndexed()
{
    uint8_t pointer = fetchByte();

    uint16_t low = read(pointer);

    uint16_t high = read(
        static_cast<uint8_t>(pointer + 1)
    );

    uint16_t base = (high << 8) | low;

    uint16_t address =
        static_cast<uint16_t>(base + y);

    pageCrossed = (base & 0xFF00) !=
        (address & 0xFF00);

    return address;
}

void CPU::branch(bool condition)
{
    int8_t offset = static_cast<int8_t>(fetchByte());

    totalCycles += 2;

    if (condition)
    {
        totalCycles++;

        uint16_t oldPC = pc;

        pc = static_cast<uint16_t>(pc + offset);

        if ((oldPC & 0xFF00) != (pc & 0xFF00))
        {
            totalCycles++;
        }
    }
}

void CPU::compare(uint8_t reg, uint8_t value)
{
    uint8_t result =
        static_cast<uint8_t>(reg - value);

    setFlag(C, reg >= value);

    updateZeroNegative(result);
}

void CPU::adc(uint8_t value)
{
    uint16_t sum = static_cast<uint16_t>(a)
        + value
        + (getFlag(C) ? 1 : 0);

    uint8_t result = static_cast<uint8_t>(sum);

    setFlag(C, sum > 0xFF);

    setFlag(V,
        (~(a ^ value) & (a ^ result) & 0x80) != 0
    );

    a = result;

    updateZeroNegative(a);
}

void CPU::sbc(uint8_t value)
{
    adc(static_cast<uint8_t>(value ^ 0xFF));
}

void CPU::andOp(uint8_t value)
{
    a &= value;
    updateZeroNegative(a);
}

void CPU::ora(uint8_t value)
{
    a |= value;
    updateZeroNegative(a);
}

void CPU::eor(uint8_t value)
{
    a ^= value;
    updateZeroNegative(a);
}

void CPU::bit(uint8_t value)
{
    setFlag(Z, (a & value) == 0);
    setFlag(V, (value & 0x40) != 0);
    setFlag(N, (value & 0x80) != 0);
}

void CPU::inc(uint16_t address)
{
    uint8_t value = read(address);

    value++;

    write(address, value);
    updateZeroNegative(value);
}

void CPU::dec(uint16_t address)
{
    uint8_t value = read(address);

    value--;

    write(address, value);
    updateZeroNegative(value);
}

uint8_t CPU::asl(uint8_t value)
{
    setFlag(C, (value & 0x80) != 0);

    value = static_cast<uint8_t>(value << 1);

    updateZeroNegative(value);

    return value;
}

uint8_t CPU::lsr(uint8_t value)
{
    setFlag(C, (value & 0x01) != 0);

    value >>= 1;

    updateZeroNegative(value);

    return value;
}

uint8_t CPU::rol(uint8_t value)
{
    bool oldCarry = getFlag(C);

    setFlag(C, (value & 0x80) != 0);

    value = static_cast<uint8_t>(
        (value << 1) | (oldCarry ? 1 : 0)
        );

    updateZeroNegative(value);

    return value;
}

uint8_t CPU::ror(uint8_t value)
{
    bool oldCarry = getFlag(C);

    setFlag(C, (value & 0x01) != 0);

    value = static_cast<uint8_t>(
        (value >> 1) | (oldCarry ? 0x80 : 0)
        );

    updateZeroNegative(value);

    return value;
}

void CPU::push(uint8_t value)
{
    write(0x0100 | sp, value);
    sp--;
}

uint8_t CPU::pull()
{
    sp++;
    return read(0x0100 | sp);
}

void CPU::pushWord(uint16_t value)
{
    push(static_cast<uint8_t>(value >> 8));
    push(static_cast<uint8_t>(value & 0xFF));
}

uint16_t CPU::pullWord()
{
    uint16_t low = pull();
    uint16_t high = pull();

    return (high << 8) | low;
}

uint16_t CPU::indirect()
{
    uint16_t pointer = fetchWord();

    uint16_t low = read(pointer);

    uint16_t highAddress =
        (pointer & 0xFF00) |
        ((pointer + 1) & 0x00FF);

    uint16_t high = read(highAddress);

    return (high << 8) | low;
}

void CPU::irq()
{
    if (getFlag(I))
    {
        return;
    }

    pushWord(pc);

    push(static_cast<uint8_t>((status & ~B) | U));

    setFlag(I, true);

    uint16_t low = read(0xFFFE);
    uint16_t high = read(0xFFFF);

    pc = (high << 8) | low;

    totalCycles += 7;
}

void CPU::nmi()
{
    pushWord(pc);

    push(static_cast<uint8_t>((status & ~B) | U));

    setFlag(I, true);

    uint16_t low = read(0xFFFA);
    uint16_t high = read(0xFFFB);

    pc = (high << 8) | low;

    totalCycles += 7;
}