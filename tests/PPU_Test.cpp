#include <iostream>

#include "PPU.hpp"
#include "Cartridge.hpp"

int main()
{
    Cartridge cart;

    if (!cart.load("roms/mario.nes"))
    {
        std::cout << "Failed to load ROM\n";
        return 1;
    }

    PPU ppu;
    ppu.insertCartridge(cart);

    bool passed = true;

    auto check = [&](const char* name, bool result)
        {
            std::cout << name << ": "
                << (result ? "PASSED" : "FAILED")
                << "\n";

            passed = passed && result;
        };

    // CHR ROM access
    check("CHR ROM read",
        ppu.ppuRead(0x0000) == cart.chrROM[0]);

    // CHR ROM write protection
    uint8_t original = ppu.ppuRead(0x0000);

    ppu.ppuWrite(0x0000, original ^ 0xFF);

    check("CHR ROM write protection",
        ppu.ppuRead(0x0000) == original);

    // Vertical mirroring
    cart.verticalMirroring = true;

    ppu.ppuWrite(0x2000, 42);
    ppu.ppuWrite(0x2400, 84);

    check("Vertical mirror A",
        ppu.ppuRead(0x2800) == 42);

    check("Vertical mirror B",
        ppu.ppuRead(0x2C00) == 84);

    // Horizontal mirroring
    cart.verticalMirroring = false;

    ppu.ppuWrite(0x2000, 21);
    ppu.ppuWrite(0x2800, 63);

    check("Horizontal mirror A",
        ppu.ppuRead(0x2400) == 21);

    check("Horizontal mirror B",
        ppu.ppuRead(0x2C00) == 63);

    // Nametable address mirroring
    check("Nametable address mirror",
        ppu.ppuRead(0x3000) == 21);

    // Palette memory
    ppu.ppuWrite(0x3F00, 0x21);

    check("Palette read",
        ppu.ppuRead(0x3F00) == 0x21);

    check("Palette special mirror",
        ppu.ppuRead(0x3F10) == 0x21);

    check("Palette address mirror",
        ppu.ppuRead(0x3F20) == 0x21);

    // Palette values are six bits
    ppu.ppuWrite(0x3F01, 0xFF);

    check("Palette value masking",
        ppu.ppuRead(0x3F01) == 0x3F);

    std::cout << "\n"
        << (passed ? "PPU TEST PASSED"
            : "PPU TEST FAILED")
        << "\n";

    return passed ? 0 : 1;
}