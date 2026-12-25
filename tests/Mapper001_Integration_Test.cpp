#include <iostream>
#include "Cartridge.hpp"

int passed = 0;
int failed = 0;

void check(bool condition, const char* name)
{
    if (condition)
    {
        std::cout << "[PASS] " << name << "\n";
        passed++;
    }
    else
    {
        std::cout << "[FAIL] " << name << "\n";
        failed++;
    }
}

void serialWrite(
    Cartridge& cartridge,
    uint16_t address,
    uint8_t value
)
{
    for (int i = 0; i < 5; i++)
    {
        cartridge.cpuWrite(
            address,
            (value >> i) & 0x01
        );
    }
}

int main()
{
    Cartridge cartridge;

    cartridge.mapperID = 1;
    cartridge.prgBanks = 8;
    cartridge.chrBanks = 0;
    cartridge.chrRAM = true;

    cartridge.prgROM.resize(128 * 1024, 0);
    cartridge.chrROM.resize(8 * 1024, 0);

    // Fill each PRG bank with its bank number.

    for (uint32_t i = 0;
        i < cartridge.prgROM.size();
        i++)
    {
        cartridge.prgROM[i] =
            static_cast<uint8_t>(i / 0x4000);
    }

    if (!cartridge.initializeMapper())
    {
        check(false, "MMC1 initializes successfully");
        return 1;
    }

    check(true, "MMC1 initializes successfully");

    check(
        cartridge.prgRAM.size() == 8192,
        "8 KB PRG RAM allocated"
    );

    uint8_t data = 0;

    // PRG ROM banking.

    check(
        cartridge.cpuRead(0x8000, data)
        && data == 0,
        "Initial lower PRG bank"
    );

    check(
        cartridge.cpuRead(0xC000, data)
        && data == 7,
        "Initial fixed upper PRG bank"
    );

    serialWrite(cartridge, 0xE000, 3);

    check(
        cartridge.cpuRead(0x8000, data)
        && data == 3,
        "Cartridge respects PRG bank switching"
    );

    check(
        cartridge.cpuRead(0xC000, data)
        && data == 7,
        "Fixed upper bank preserved"
    );

    // PRG RAM.

    check(
        cartridge.cpuRead(0x6000, data)
        && data == 0,
        "PRG RAM initially zero"
    );

    check(
        cartridge.cpuWrite(0x6000, 0xAB),
        "PRG RAM write accepted"
    );

    check(
        cartridge.cpuRead(0x6000, data)
        && data == 0xAB,
        "PRG RAM retains written value"
    );

    check(
        cartridge.cpuWrite(0x7FFF, 0xCD),
        "Final PRG RAM byte writable"
    );

    check(
        cartridge.cpuRead(0x7FFF, data)
        && data == 0xCD,
        "Final PRG RAM byte readable"
    );

    // Disable PRG RAM.

    serialWrite(cartridge, 0xE000, 0x10);

    check(
        !cartridge.cpuRead(0x6000, data),
        "Disabled PRG RAM rejects reads"
    );

    check(
        !cartridge.cpuWrite(0x6000, 0xFF),
        "Disabled PRG RAM rejects writes"
    );

    // Re-enable PRG RAM.

    serialWrite(cartridge, 0xE000, 0);

    check(
        cartridge.cpuRead(0x6000, data)
        && data == 0xAB,
        "RAM contents survive disabling"
    );

    check(
        cartridge.cpuRead(0x7FFF, data)
        && data == 0xCD,
        "Upper RAM contents preserved"
    );

    // CHR RAM.

    check(
        cartridge.ppuWrite(0x0000, 0x12),
        "CHR RAM write accepted"
    );

    check(
        cartridge.ppuWrite(0x1000, 0x34),
        "Upper CHR RAM write accepted"
    );

    check(
        cartridge.ppuRead(0x0000, data)
        && data == 0x12,
        "CHR RAM lower value retained"
    );

    check(
        cartridge.ppuRead(0x1000, data)
        && data == 0x34,
        "CHR RAM upper value retained"
    );

    // Swap the two 4 KB CHR RAM banks.

    serialWrite(cartridge, 0x8000, 0x1C);
    serialWrite(cartridge, 0xA000, 1);
    serialWrite(cartridge, 0xC000, 0);

    check(
        cartridge.ppuRead(0x0000, data)
        && data == 0x34,
        "Cartridge respects lower CHR banking"
    );

    check(
        cartridge.ppuRead(0x1000, data)
        && data == 0x12,
        "Cartridge respects upper CHR banking"
    );

    cartridge.ppuWrite(0x0000, 0x56);

    check(
        cartridge.chrROM[0x1000] == 0x56,
        "CHR writes respect bank mapping"
    );

    // Dynamic mirroring.

    serialWrite(cartridge, 0x8000, 0x0C);

    check(
        cartridge.getMirroring()
        == Mirroring::OneScreenLower,
        "Cartridge reports lower mirroring"
    );

    serialWrite(cartridge, 0x8000, 0x0D);

    check(
        cartridge.getMirroring()
        == Mirroring::OneScreenUpper,
        "Cartridge reports upper mirroring"
    );

    serialWrite(cartridge, 0x8000, 0x0E);

    check(
        cartridge.getMirroring()
        == Mirroring::Vertical,
        "Cartridge reports vertical mirroring"
    );

    serialWrite(cartridge, 0x8000, 0x0F);

    check(
        cartridge.getMirroring()
        == Mirroring::Horizontal,
        "Cartridge reports horizontal mirroring"
    );

    // Invalid addresses.

    check(
        !cartridge.cpuRead(0x5FFF, data),
        "Invalid cartridge CPU read rejected"
    );

    check(
        !cartridge.ppuRead(0x2000, data),
        "Invalid cartridge PPU read rejected"
    );

    // Regression: NROM should not have PRG RAM.

    Cartridge nrom;

    nrom.mapperID = 0;
    nrom.prgBanks = 2;
    nrom.chrBanks = 1;

    nrom.prgROM.resize(32768, 0);
    nrom.chrROM.resize(8192, 0);

    check(
        nrom.initializeMapper(),
        "NROM still initializes"
    );

    check(
        nrom.prgRAM.empty(),
        "NROM does not allocate PRG RAM"
    );

    check(
        !nrom.cpuWrite(0x6000, 0xFF),
        "NROM rejects PRG RAM writes"
    );

    check(
        !nrom.cpuRead(0x6000, data),
        "NROM rejects PRG RAM reads"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout
            << "MMC1 INTEGRATION TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}