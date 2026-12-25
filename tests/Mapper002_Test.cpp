#include <iostream>
#include "Mapper002.hpp"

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
    // 128 KB PRG ROM, 8 KB CHR RAM.
    Mapper002 mapper(
        8, 0, true, Mirroring::Vertical
    );

    uint32_t mapped = 0;

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Initial switchable bank is zero"
    );

    check(
        mapper.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x03FFF,
        "Initial switchable bank end"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Upper bank fixed to final bank"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x1FFFF,
        "Fixed bank end"
    );

    // Select bank 3.
    mapper.cpuMapWrite(0x8000, mapped, 3);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x0C000,
        "Bank switching selects bank 3"
    );

    check(
        mapper.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x0FFFF,
        "Selected bank end"
    );

    check(
        mapper.cpuMapRead(0x8123, mapped)
        && mapped == 0x0C123,
        "Offset preserved inside selected bank"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Fixed bank unaffected by switching"
    );

    // Test every selectable bank.
    bool allBanksCorrect = true;

    for (uint8_t bank = 0; bank < 8; bank++)
    {
        mapper.cpuMapWrite(0x8000, mapped, bank);

        if (!mapper.cpuMapRead(0x8000, mapped)
            || mapped != bank * 0x4000u)
        {
            allBanksCorrect = false;
        }
    }

    check(
        allBanksCorrect,
        "All eight PRG banks selectable"
    );

    // Writes anywhere in the PRG region.
    mapper.cpuMapWrite(0xFFFF, mapped, 5);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x14000,
        "Upper address writes select banks"
    );

    mapper.cpuMapWrite(0xB123, mapped, 2);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x08000,
        "Lower address writes select banks"
    );

    // Out-of-range bank values.
    mapper.cpuMapWrite(0x8000, mapped, 10);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x08000,
        "Bank selection wraps correctly"
    );

    // Invalid register address.
    mapper.cpuMapWrite(0x7000, mapped, 6);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x08000,
        "Writes below PRG region ignored"
    );

    check(
        !mapper.cpuMapRead(0x7FFF, mapped),
        "CPU reads below PRG region rejected"
    );

    check(
        !mapper.cpuMapWrite(0x8000, mapped, 1),
        "Bank register write does not map writable ROM"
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
        mapper.ppuMapWrite(0x1000, mapped)
        && mapped == 0x1000,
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
        mapper.getMirroring() == Mirroring::Vertical,
        "Mirroring preserved"
    );

    check(
        !mapper.isIRQPending(),
        "UxROM generates no interrupts"
    );

    // Reset.
    mapper.cpuMapWrite(0x8000, mapped, 6);
    mapper.reset();

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Reset restores initial bank"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Reset preserves fixed bank"
    );

    // Larger 256 KB cartridge.
    Mapper002 largeMapper(
        16, 0, true, Mirroring::Horizontal
    );

    largeMapper.cpuMapWrite(0x8000, mapped, 14);

    check(
        largeMapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x38000,
        "256 KB cartridge bank switching"
    );

    check(
        largeMapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x3C000,
        "256 KB cartridge fixed bank"
    );

    check(
        largeMapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x3FFFF,
        "256 KB cartridge final byte"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MAPPER 002 TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}