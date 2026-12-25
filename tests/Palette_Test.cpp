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

    // Background palette.
    ppu.ppuWrite(0x3F01, 0x16);

    RGB color = ppu.getPaletteColor(0, 1);

    check("Background palette",
        color.r == 199 &&
        color.g == 46 &&
        color.b == 0);

    // Sprite palette.
    ppu.ppuWrite(0x3F11, 0x21);

    color = ppu.getPaletteColor(4, 1);

    check("Sprite palette",
        color.r == 83 &&
        color.g == 174 &&
        color.b == 255);

    // Universal background mirroring.
    ppu.ppuWrite(0x3F00, 0x30);

    color = ppu.getPaletteColor(4, 0);

    check("Palette mirroring",
        color.r == 255 &&
        color.g == 255 &&
        color.b == 255);

    // Six-bit colour index.
    ppu.ppuWrite(0x3F02, 0xD6);

    color = ppu.getPaletteColor(0, 2);

    check("Colour index masking",
        color.r == 199 &&
        color.g == 46 &&
        color.b == 0);

    // Grayscale mode.
    ppu.cpuWrite(0x2001, 0x01);

    color = ppu.getPaletteColor(0, 1);

    check("Grayscale mode",
        color.r == 171 &&
        color.g == 171 &&
        color.b == 171);

    std::cout << "\n"
        << (passed
            ? "PALETTE TEST PASSED"
            : "PALETTE TEST FAILED")
        << "\n";

    return passed ? 0 : 1;
}