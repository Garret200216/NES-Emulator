#include <iostream>
#include <iomanip>
#include "CPU.hpp"
#include "Bus.hpp"


bool testLogical()
{
    Bus bus;
    CPU cpu;

    cpu.connectBus(bus);
    cpu.reset();
    cpu.pc = 0x0200;

    bus.cpuWrite(0x0010, 0xC0);

    uint8_t program[] =
    {
        0xA9, 0xAA, // LDA #$AA
        0x29, 0xCC, // AND #$CC
        0x09, 0x11, // ORA #$11
        0x49, 0xFF, // EOR #$FF
        0x24, 0x10  // BIT $10
    };

    for (size_t i = 0; i < sizeof(program); i++)
    {
        bus.cpuWrite(
            static_cast<uint16_t>(0x0200 + i),
            program[i]
        );
    }

    uint8_t expected[] =
    {
        0xAA, 0x88, 0x99, 0x66, 0x66
    };

    bool passed = true;

    for (int i = 0; i < 5; i++)
    {
        if (!cpu.step())
        {
            return false;
        }

        std::cout << "Instruction " << i + 1
            << " | A: $"
            << std::hex << std::uppercase
            << static_cast<int>(cpu.a)
            << std::dec << "\n";

        if (cpu.a != expected[i])
        {
            passed = false;
        }
    }

    passed = passed &&
        cpu.totalCycles == 11 &&
        cpu.getFlag(CPU::N) &&
        cpu.getFlag(CPU::V) &&
        !cpu.getFlag(CPU::Z);

    std::cout << "Total cycles: "
        << cpu.totalCycles << "\n";

    std::cout << (passed ? "TEST PASSED" : "TEST FAILED")
        << "\n";

    return passed;
}


bool testShiftIncrement()
{
    Bus bus;
    CPU cpu;

    cpu.connectBus(bus);
    cpu.reset();
    cpu.pc = 0x0200;

    uint8_t program[] =
    {
        0xA9, 0x81, // LDA #$81
        0x0A,       // ASL A
        0x6A,       // ROR A
        0x4A,       // LSR A
        0x2A,       // ROL A
        0x85, 0x10, // STA $10
        0xE6, 0x10, // INC $10
        0xC6, 0x10, // DEC $10
        0xA2, 0xFF, // LDX #$FF
        0xE8,       // INX
        0xCA,       // DEX
        0xA0, 0x00, // LDY #$00
        0x88,       // DEY
        0xC8        // INY
    };

    for (size_t i = 0; i < sizeof(program); i++)
    {
        bus.cpuWrite(
            static_cast<uint16_t>(0x0200 + i),
            program[i]
        );
    }

    bool passed = true;

    uint8_t expectedA[] =
    {
        0x81, 0x02, 0x81, 0x40, 0x81
    };

    bool expectedCarry[] =
    {
        false, true, false, true, false
    };

    for (int i = 0; i < 14; i++)
    {
        if (!cpu.step())
        {
            return false;
        }

        if (i < 5)
        {
            passed = passed &&
                cpu.a == expectedA[i] &&
                cpu.getFlag(CPU::C) == expectedCarry[i];
        }

        std::cout << "Instruction " << i + 1
            << " | A: $"
            << std::hex << std::uppercase
            << static_cast<int>(cpu.a)
            << " | X: $"
            << static_cast<int>(cpu.x)
            << " | Y: $"
            << static_cast<int>(cpu.y)
            << " | Carry: "
            << cpu.getFlag(CPU::C)
            << std::dec << "\n";
    }

    passed = passed &&
        cpu.a == 0x81 &&
        cpu.x == 0xFF &&
        cpu.y == 0x00 &&
        bus.cpuRead(0x0010) == 0x81 &&
        cpu.getFlag(CPU::Z) &&
        !cpu.getFlag(CPU::N) &&
        !cpu.getFlag(CPU::C) &&
        cpu.totalCycles == 35;

    std::cout << "Total cycles: "
        << cpu.totalCycles << "\n";

    std::cout << (passed ? "TEST PASSED" : "TEST FAILED")
        << "\n";

    return passed;
}


bool testStackSubroutine()
{
    Bus bus;
    CPU cpu;

    cpu.connectBus(bus);
    cpu.reset();
    cpu.pc = 0x0200;

    uint8_t program[] =
    {
        0xA9, 0x05,       // LDA #$05
        0x48,             // PHA
        0xA9, 0x00,       // LDA #$00
        0x68,             // PLA
        0x20, 0x00, 0x03, // JSR $0300
        0x85, 0x10        // STA $10
    };

    uint8_t subroutine[] =
    {
        0x18,       // CLC
        0x69, 0x03, // ADC #$03
        0x60        // RTS
    };

    for (size_t i = 0; i < sizeof(program); i++)
    {
        bus.cpuWrite(
            static_cast<uint16_t>(0x0200 + i),
            program[i]
        );
    }

    for (size_t i = 0; i < sizeof(subroutine); i++)
    {
        bus.cpuWrite(
            static_cast<uint16_t>(0x0300 + i),
            subroutine[i]
        );
    }

    for (int i = 0; i < 9; i++)
    {
        if (!cpu.step())
        {
            return false;
        }

        std::cout << "Instruction " << i + 1
            << " | A: $"
            << std::hex << std::uppercase
            << static_cast<int>(cpu.a)
            << " | PC: $"
            << cpu.pc
            << " | SP: $"
            << static_cast<int>(cpu.sp)
            << std::dec << "\n";
    }

    bool passed =
        cpu.a == 8 &&
        cpu.sp == 0xFD &&
        cpu.pc == 0x020B &&
        bus.cpuRead(0x0010) == 8 &&
        cpu.totalCycles == 30;

    std::cout << "Total cycles: "
        << cpu.totalCycles << "\n";

    std::cout << (passed ? "TEST PASSED" : "TEST FAILED")
        << "\n";

    return passed;
}




int main()
{
    Bus bus;
    CPU cpu;

    cpu.connectBus(bus);
    cpu.reset();

    // Our test program starts at $0200.
    cpu.pc = 0x0200;

    uint8_t program[] =
    {
        0xA9, 0x05, // LDA #$05
        0x18,       // CLC
        0x69, 0x03, // ADC #$03
        0x38,       // SEC
        0xE9, 0x02, // SBC #$02
        0x85, 0x10  // STA $10
    };

    // Copy the program into NES RAM.
    for (size_t i = 0; i < sizeof(program); i++)
    {
        bus.cpuWrite(
            static_cast<uint16_t>(0x0200 + i),
            program[i]
        );
    }

    // Execute six instructions.
    for (int i = 0; i < 6; i++)
    {
        if (!cpu.step())
        {
            return 1;
        }

        std::cout << "Instruction " << i + 1
            << " | A: "
            << static_cast<int>(cpu.a)
            << " | Carry: "
            << cpu.getFlag(CPU::C)
            << "\n";
    }

    std::cout << "\nRAM result: "
        << static_cast<int>(bus.cpuRead(0x0010))
        << "\n";

    std::cout << "Total cycles: "
        << cpu.totalCycles << "\n";

    bool passed =
        cpu.a == 6 &&
        bus.cpuRead(0x0010) == 6 &&
        cpu.totalCycles == 13 &&
        cpu.getFlag(CPU::C);

    std::cout << (passed ? "TEST PASSED" : "TEST FAILED")
        << "\n";

    std::cout << "\n--- Logical Operations Test ---\n";

    bool logicalPassed = testLogical();

    std::cout << "\n--- Shift and Increment Test ---\n";

    bool shiftPassed = testShiftIncrement();

    std::cout << "\n--- Stack and Subroutine Test ---\n";

    bool stackPassed = testStackSubroutine();

    return (passed &&
        logicalPassed &&
        shiftPassed &&
        stackPassed) ? 0 : 1;
}