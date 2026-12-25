#include <iostream>

#include "PPU.hpp"

int main()
{
    PPU ppu;

    bool passed = true;

    auto check = [&](const char* name, bool result)
        {
            std::cout << name << ": "
                << (result ? "PASSED" : "FAILED")
                << "\n";

            passed = passed && result;
        };

    // Enable NMI generation.
    ppu.cpuWrite(0x2000, 0x80);

    // Advance to the beginning of VBlank.
    for (int i = 0; i < 241 * 341 + 1; i++)
    {
        ppu.clock();
    }

    check("VBlank scanline",
        ppu.scanline == 241);

    check("VBlank cycle",
        ppu.cycle == 1);

    check("No premature NMI",
        !ppu.nmiPending);

    // Process cycle 1 of scanline 241.
    ppu.clock();

    check("NMI generated",
        ppu.nmiPending);

    uint8_t status = ppu.cpuRead(0x2002);

    check("VBlank flag set",
        (status & 0x80) != 0);

    check("Status read clears VBlank",
        (ppu.cpuRead(0x2002) & 0x80) == 0);

    // Acknowledge the pending NMI.
    ppu.nmiPending = false;

    // Finish the frame.
    while (!ppu.frameComplete)
    {
        ppu.clock();
    }

    check("Frame completed",
        ppu.frameCount == 1);

    check("Scanline reset",
        ppu.scanline == 0);

    check("Cycle reset",
        ppu.cycle == 0);

    check("No repeated NMI",
        !ppu.nmiPending);

    // Verify the length of a complete frame.
    ppu.frameComplete = false;

    int clocks = 0;

    while (!ppu.frameComplete)
    {
        ppu.clock();
        clocks++;
    }

    check("Frame cycle count",
        clocks == 89342);

    check("Second frame completed",
        ppu.frameCount == 2);

    std::cout << "\n"
        << (passed ? "PPU TIMING TEST PASSED"
            : "PPU TIMING TEST FAILED")
        << "\n";

    return passed ? 0 : 1;
}