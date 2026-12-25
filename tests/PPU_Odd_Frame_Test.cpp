#include <iostream>
#include "PPU.hpp"

int countFrameCycles(PPU& ppu)
{
    ppu.frameComplete = false;

    int cycles = 0;

    while (!ppu.frameComplete && cycles < 90000)
    {
        ppu.clock();
        cycles++;
    }

    return cycles;
}

int main()
{
    PPU ppu;

    // Enable background and sprite rendering.
    ppu.cpuWrite(0x2001, 0x18);

    int evenFrame = countFrameCycles(ppu);
    int oddFrame = countFrameCycles(ppu);

    // Disable rendering.
    ppu.cpuWrite(0x2001, 0x00);

    int disabledEven = countFrameCycles(ppu);
    int disabledOdd = countFrameCycles(ppu);

    std::cout << "Even frame: "
        << evenFrame << "\n";

    std::cout << "Odd frame: "
        << oddFrame << "\n";

    std::cout << "Disabled rendering (even): "
        << disabledEven << "\n";

    std::cout << "Disabled rendering (odd): "
        << disabledOdd << "\n";

    if (evenFrame == 89342 &&
        oddFrame == 89341 &&
        disabledEven == 89342 &&
        disabledOdd == 89342)
    {
        std::cout << "\nODD FRAME TEST PASSED\n";
        return 0;
    }

    std::cout << "\nODD FRAME TEST FAILED\n";
    return 1;
}