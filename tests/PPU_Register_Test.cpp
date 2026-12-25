#include <iostream>

#include "Bus.hpp"
#include "PPU.hpp"
#include "Cartridge.hpp"

int main()
{
    Bus bus;
    PPU ppu;
    Cartridge cart;

    bus.connectPPU(ppu);
    ppu.insertCartridge(cart);

    bool passed = true;

    auto check = [&](const char* name, bool result)
        {
            std::cout << name << ": "
                << (result ? "PASSED" : "FAILED")
                << "\n";

            passed = passed && result;
        };

    auto setAddress = [&](uint16_t address)
        {
            bus.cpuWrite(0x2006, address >> 8);
            bus.cpuWrite(0x2006, address & 0xFF);
        };

    // Write through CPU registers.
    setAddress(0x2105);

    bus.cpuWrite(0x2007, 0x42);

    check("VRAM register write",
        ppu.ppuRead(0x2105) == 0x42);

    // Automatic address increment.
    bus.cpuWrite(0x2007, 0x84);

    check("Address increment by 1",
        ppu.ppuRead(0x2106) == 0x84);

    // Buffered reads.
    setAddress(0x2105);

    bus.cpuRead(0x2007); // Dummy read

    check("Buffered VRAM read",
        bus.cpuRead(0x2007) == 0x42);

    check("Sequential VRAM read",
        bus.cpuRead(0x2007) == 0x84);

    // Increment by 32.
    bus.cpuWrite(0x2000, 0x04);

    setAddress(0x2200);

    bus.cpuWrite(0x2007, 0x11);
    bus.cpuWrite(0x2007, 0x22);

    check("Address increment by 32",
        ppu.ppuRead(0x2200) == 0x11 &&
        ppu.ppuRead(0x2220) == 0x22);

    bus.cpuWrite(0x2000, 0x00);

    // Palette reads bypass the buffer.
    ppu.ppuWrite(0x3F00, 0x21);

    setAddress(0x3F00);

    check("Immediate palette read",
        bus.cpuRead(0x2007) == 0x21);

    // OAM access.
    bus.cpuWrite(0x2003, 0x10);
    bus.cpuWrite(0x2004, 0x55);
    bus.cpuWrite(0x2004, 0x66);

    bus.cpuWrite(0x2003, 0x10);

    check("OAM read and write",
        bus.cpuRead(0x2004) == 0x55);

    bus.cpuWrite(0x2003, 0x11);

    check("OAM address increment",
        bus.cpuRead(0x2004) == 0x66);

    // Mirrored CPU registers.
    setAddress(0x2300);

    bus.cpuWrite(0x200F, 0x77);

    check("CPU register mirroring",
        ppu.ppuRead(0x2300) == 0x77);

    // Reading PPUSTATUS resets the write latch.
    bus.cpuWrite(0x2006, 0x12);

    bus.cpuRead(0x2002);

    setAddress(0x2301);

    bus.cpuWrite(0x2007, 0x99);

    check("Status read resets latch",
        ppu.ppuRead(0x2301) == 0x99);

    std::cout << "\n"
        << (passed ? "PPU REGISTER TEST PASSED"
            : "PPU REGISTER TEST FAILED")
        << "\n";

    return passed ? 0 : 1;
}