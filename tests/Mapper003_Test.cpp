#include <iostream>
#include "Mapper003.hpp"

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
    // 32 KB PRG ROM, 32 KB CHR ROM.
    Mapper003 mapper(
        2, 4, false, Mirroring::Vertical
    );

    uint32_t mapped = 0;

    // Test fixed PRG ROM mapping.
    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x0000,
        "PRG ROM start"
    );

    check(
        mapper.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x3FFF,
        "First PRG bank end"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x4000,
        "Second PRG bank start"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x7FFF,
        "PRG ROM end"
    );

    check(
        !mapper.cpuMapRead(0x7FFF, mapped),
        "Invalid CPU address rejected"
    );

    // Test initial CHR mapping.
    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "Initial CHR bank is zero"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x1FFF,
        "Initial CHR bank end"
    );

    // Select CHR bank 1.
    mapper.cpuMapWrite(0x8000, mapped, 1);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x2000,
        "CHR bank 1 start"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x3FFF,
        "CHR bank 1 end"
    );

    // Select CHR bank 2.
    mapper.cpuMapWrite(0x8000, mapped, 2);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x4000,
        "CHR bank 2 start"
    );

    check(
        mapper.ppuMapRead(0x0123, mapped)
        && mapped == 0x4123,
        "Offset preserved inside CHR bank"
    );

    // Select CHR bank 3.
    mapper.cpuMapWrite(0xFFFF, mapped, 3);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x6000,
        "Upper CPU address selects CHR bank"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x7FFF,
        "Final CHR ROM byte"
    );

    // PRG ROM remains unchanged.
    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x0000,
        "CHR switching preserves lower PRG mapping"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x4000,
        "CHR switching preserves upper PRG mapping"
    );

    // Test all CHR banks.
    bool allBanksCorrect = true;

    for (uint8_t bank = 0; bank < 4; bank++)
    {
        mapper.cpuMapWrite(0x8000, mapped, bank);

        if (!mapper.ppuMapRead(0x0000, mapped)
            || mapped != bank * 0x2000u)
        {
            allBanksCorrect = false;
        }
    }

    check(
        allBanksCorrect,
        "All four CHR banks selectable"
    );

    // Only lowest two bits select a bank.
    mapper.cpuMapWrite(0x8000, mapped, 0xFE);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x4000,
        "Upper register bits ignored"
    );

    // Invalid CPU register address.
    mapper.cpuMapWrite(0x7000, mapped, 1);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x4000,
        "Writes below PRG region ignored"
    );

    check(
        !mapper.cpuMapWrite(0x8000, mapped, 1),
        "Register write does not map writable ROM"
    );

    check(
        !mapper.ppuMapWrite(0x1000, mapped),
        "CHR ROM writes rejected"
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
        mapper.getMirroring() == Mirroring::Vertical,
        "Mirroring preserved"
    );

    check(
        !mapper.isIRQPending(),
        "CNROM generates no interrupts"
    );

    // Reset.
    mapper.cpuMapWrite(0x8000, mapped, 3);
    mapper.reset();

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "Reset restores CHR bank zero"
    );

    // 16 KB PRG ROM, 16 KB CHR ROM.
    Mapper003 smallMapper(
        1, 2, false, Mirroring::Horizontal
    );

    check(
        smallMapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x0000,
        "16 KB PRG ROM mirrored"
    );

    check(
        smallMapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x3FFF,
        "16 KB mirrored PRG end"
    );

    smallMapper.cpuMapWrite(0x8000, mapped, 3);

    check(
        smallMapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x2000,
        "Smaller CHR ROM bank selection wraps"
    );

    check(
        smallMapper.getMirroring() == Mirroring::Horizontal,
        "Horizontal mirroring preserved"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MAPPER 003 TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}