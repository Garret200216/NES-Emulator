#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <cstdint>

#include "CPU.hpp"
#include "Bus.hpp"
#include "Cartridge.hpp"

int main()
{
    Cartridge cartridge;

    if (!cartridge.load("roms/nestest.nes"))
    {
        std::cout << "Failed to load nestest ROM\n";
        return 1;
    }

    Bus bus;
    CPU cpu;

    bus.insertCartridge(cartridge);
    cpu.connectBus(bus);
    cpu.reset();

    // nestest automation mode.
    cpu.pc = 0xC000;
    cpu.totalCycles = 7;

    std::ifstream reference("tests/nestest.log");

    if (!reference)
    {
        std::cout << "Failed to open reference log\n";
        return 1;
    }

    std::string line;

    constexpr int testCount = 5003;

    for (int i = 0; i < testCount; i++)
    {
        if (!std::getline(reference, line))
        {
            std::cout << "Reference log ended early\n";
            return 1;
        }

        // Extract expected hexadecimal values.
        auto hexField = [&](const std::string& field)
            {
                size_t position = line.find(field);

                return std::stoul(
                    line.substr(position + field.size()),
                    nullptr,
                    16
                );
            };

        unsigned long expectedPC =
            std::stoul(line.substr(0, 4), nullptr, 16);

        unsigned long expectedOpcode =
            std::stoul(line.substr(6, 2), nullptr, 16);

        unsigned long expectedA = hexField("A:");
        unsigned long expectedX = hexField("X:");
        unsigned long expectedY = hexField("Y:");
        unsigned long expectedP = hexField("P:");
        unsigned long expectedSP = hexField("SP:");

        unsigned long long expectedCycles =
            std::stoull(
                line.substr(line.find("CYC:") + 4)
            );

        uint8_t opcode = bus.cpuRead(cpu.pc);

        bool matches =
            cpu.pc == expectedPC &&
            opcode == expectedOpcode &&
            cpu.a == expectedA &&
            cpu.x == expectedX &&
            cpu.y == expectedY &&
            cpu.status == expectedP &&
            cpu.sp == expectedSP &&
            cpu.totalCycles == expectedCycles;

        if (!matches)
        {
            std::cout << "\nMISMATCH AT LINE "
                << i + 1 << "\n\n";

            std::cout << "Expected:\n"
                << line << "\n\n";

            std::cout << "Actual:\n"
                << std::hex << std::uppercase
                << std::setfill('0')
                << std::setw(4) << cpu.pc
                << "  "
                << std::setw(2)
                << static_cast<int>(opcode)
                << "  A:" << std::setw(2)
                << static_cast<int>(cpu.a)
                << " X:" << std::setw(2)
                << static_cast<int>(cpu.x)
                << " Y:" << std::setw(2)
                << static_cast<int>(cpu.y)
                << " P:" << std::setw(2)
                << static_cast<int>(cpu.status)
                << " SP:" << std::setw(2)
                << static_cast<int>(cpu.sp)
                << " CYC:" << std::dec
                << cpu.totalCycles << "\n";

            std::cout << "\nMatched "
                << i << " instructions\n";

            return 1;
        }

        if (!cpu.step())
        {
            std::cout << "Execution failed at line "
                << i + 1 << "\n";
            return 1;
        }
    }

    std::cout << "\nNESTEST PASSED\n";
    std::cout << "Matched " << testCount
        << " reference entries\n";

    std::cout << "Official opcode error code: "
        << static_cast<int>(bus.cpuRead(0x0002))
        << "\n";

    return 0;
}