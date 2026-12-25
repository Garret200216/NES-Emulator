#include <iostream>
#include "Bus.hpp"
#include "PPU.hpp"

int main()
{
    Bus bus;
    PPU ppu;

    bus.connectPPU(ppu);

    // Fill CPU memory with test data.
    for (int i = 0; i < 256; i++)
    {
        bus.cpuWrite(
            static_cast<uint16_t>(0x0200 + i),
            static_cast<uint8_t>(i)
        );
    }

    // Set the starting OAM address.
    bus.cpuWrite(0x2003, 0x00);

    // Trigger DMA from CPU page $02.
    bus.cpuWrite(0x4014, 0x02);

    bool passed = true;

    // Verify every transferred byte.
    for (int i = 0; i < 256; i++)
    {
        bus.cpuWrite(
            0x2003,
            static_cast<uint8_t>(i)
        );

        uint8_t value = bus.cpuRead(0x2004);

        if (value != static_cast<uint8_t>(i))
        {
            std::cout << "Mismatch at byte "
                << i << "\n";

            passed = false;
        }
    }

    std::cout << "DMA transfer: "
        << (passed ? "PASSED" : "FAILED")
        << "\n";

    std::cout << "DMA pending flag: "
        << (bus.dmaPending ? "PASSED" : "FAILED")
        << "\n";

    passed = passed && bus.dmaPending;

    std::cout << "\n"
        << (passed
            ? "DMA TEST PASSED"
            : "DMA TEST FAILED")
        << "\n";

    return passed ? 0 : 1;
}