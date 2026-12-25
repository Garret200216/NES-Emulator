#include <iostream>
#include "Mapper007.hpp"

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

int main()
{
    // 256 KB PRG ROM, 8 KB CHR RAM.
    Mapper007 mapper(
        16, 0, true, Mirroring::Horizontal
    );

    uint32_t mapped = 0;

    // Initial PRG mapping.
    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Initial PRG bank start"
    );

    check(
        mapper.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x03FFF,
        "Initial lower PRG region end"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x04000,
        "Initial upper PRG region start"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x07FFF,
        "Initial PRG bank end"
    );

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Initial mirroring is single-screen lower"
    );

    // Select bank 3.
    mapper.cpuMapWrite(0x8000, mapped, 3);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x18000,
        "Bank switching selects bank 3"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Upper PRG region switches with lower region"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x1FFFF,
        "Selected 32 KB bank end"
    );

    check(
        mapper.cpuMapRead(0x8123, mapped)
        && mapped == 0x18123,
        "Offset preserved inside selected bank"
    );

    // Test all eight PRG banks.
    bool allBanksCorrect = true;

    for (uint8_t bank = 0; bank < 8; bank++)
    {
        mapper.cpuMapWrite(0x8000, mapped, bank);

        if (!mapper.cpuMapRead(0x8000, mapped)
            || mapped != bank * 0x8000u)
        {
            allBanksCorrect = false;
        }

        if (!mapper.cpuMapRead(0xFFFF, mapped)
            || mapped != bank * 0x8000u + 0x7FFF)
        {
            allBanksCorrect = false;
        }
    }

    check(
        allBanksCorrect,
        "All eight 32 KB banks selectable"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x3FFFF,
        "Final PRG ROM byte"
    );

    // Dynamic mirroring.
    mapper.cpuMapWrite(0x8000, mapped, 0x10);

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenUpper,
        "Bit 4 selects upper nametable"
    );

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Mirroring bit does not affect PRG bank"
    );

    mapper.cpuMapWrite(0x8000, mapped, 0x15);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x28000,
        "Bank and mirroring selected simultaneously"
    );

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenUpper,
        "Bank selection preserves requested upper mirroring"
    );

    mapper.cpuMapWrite(0x8000, mapped, 0x05);

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Clearing bit 4 selects lower nametable"
    );

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x28000,
        "Mirroring change preserves requested bank"
    );

    // Unused bits.
    mapper.cpuMapWrite(0x8000, mapped, 0xE8);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000
        && mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Unused register bits ignored"
    );

    // Upper CPU address writes.
    mapper.cpuMapWrite(0xFFFF, mapped, 0x13);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x18000
        && mapper.getMirroring()
        == Mirroring::OneScreenUpper,
        "Upper CPU address updates mapper register"
    );

    // Invalid register address.
    mapper.cpuMapWrite(0x7000, mapped, 0);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x18000
        && mapper.getMirroring()
        == Mirroring::OneScreenUpper,
        "Writes below PRG region ignored"
    );

    check(
        !mapper.cpuMapRead(0x7FFF, mapped),
        "Invalid CPU reads rejected"
    );

    check(
        !mapper.cpuMapWrite(0x8000, mapped, 0),
        "Register writes do not map writable ROM"
    );

    // CHR RAM.
    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "CHR RAM start"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x1FFF,
        "CHR RAM end"
    );

    check(
        mapper.ppuMapWrite(0x1234, mapped)
        && mapped == 0x1234,
        "CHR RAM writes accepted"
    );

    check(
        !mapper.ppuMapRead(0x2000, mapped),
        "Invalid PPU reads rejected"
    );

    check(
        !mapper.ppuMapWrite(0x2000, mapped),
        "Invalid PPU writes rejected"
    );

    check(
        !mapper.isIRQPending(),
        "AxROM generates no interrupts"
    );

    // Reset.
    mapper.cpuMapWrite(0x8000, mapped, 0x17);
    mapper.reset();

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Reset restores PRG bank zero"
    );

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Reset restores lower mirroring"
    );

    // Smaller 128 KB cartridge.
    Mapper007 smallMapper(
        8, 0, true, Mirroring::Horizontal
    );

    smallMapper.cpuMapWrite(0x8000, mapped, 3);

    check(
        smallMapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x18000,
        "128 KB cartridge bank switching"
    );

    check(
        smallMapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x1FFFF,
        "128 KB cartridge final byte"
    );

    smallMapper.cpuMapWrite(0x8000, mapped, 5);

    check(
        smallMapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x08000,
        "Smaller cartridge bank selection wraps"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MAPPER 007 TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}