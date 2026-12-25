#pragma once

#include <cstdint>
#include "Bus.hpp"

class CPU
{
public:
    uint8_t a = 0;
    uint8_t x = 0;
    uint8_t y = 0;

    uint8_t sp = 0;
    uint16_t pc = 0;

    uint8_t status = 0;

    bool step();

    uint64_t totalCycles = 0;

    enum Flags : uint8_t
    {
        C = (1 << 0),
        Z = (1 << 1),
        I = (1 << 2),
        D = (1 << 3),
        B = (1 << 4),
        U = (1 << 5),
        V = (1 << 6),
        N = (1 << 7)
    };

    void connectBus(Bus& b);

    void reset();

    bool getFlag(Flags flag) const;
    void setFlag(Flags flag, bool value);
    void irq();
    void nmi();

private:
    Bus* bus = nullptr;

    bool pageCrossed = false;

    uint16_t indexedIndirect();
    uint16_t indirectIndexed();

    uint16_t fetchWord();

    uint16_t zeroPage();
    uint16_t zeroPageX();
    uint16_t zeroPageY();

    uint16_t absolute();
    uint16_t absoluteX();
    uint16_t absoluteY();

    uint8_t fetchByte();
    void updateZeroNegative(uint8_t value);

    uint8_t read(uint16_t address);
    void write(uint16_t address, uint8_t data);

    void branch(bool condition);
    void compare(uint8_t reg, uint8_t value);
    void adc(uint8_t value);
    void sbc(uint8_t value);
    void andOp(uint8_t value);
    void ora(uint8_t value);
    void eor(uint8_t value);
    void bit(uint8_t value);
    void inc(uint16_t address);
    void dec(uint16_t address);

    uint8_t asl(uint8_t value);
    uint8_t lsr(uint8_t value);
    uint8_t rol(uint8_t value);
    uint8_t ror(uint8_t value);

    void push(uint8_t value);
    uint8_t pull();

    void pushWord(uint16_t value);
    uint16_t pullWord();

    uint16_t indirect();
};