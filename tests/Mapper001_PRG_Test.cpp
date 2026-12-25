#include <iostream>
#include "Mapper001.hpp"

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
    Mapper001& mapper,
    uint16_t address,
    uint8_t value
)
{
    uint32_t mapped = 0;

    for (int i = 0; i < 5; i++)
    {
        mapper.cpuMapWrite(
            address,
            mapped,
            (value >> i) & 0x01
        );
    }
}

int main()
{
    // 128 KB PRG ROM, 8 KB CHR RAM.
    Mapper001 mapper(
        8, 0, true, Mirroring::Horizontal
    );

    uint32_t mapped = 0;

    // Default mode 3.

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Initial lower bank is zero"
    );

    check(
        mapper.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x03FFF,
        "Initial lower bank end"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Initial upper bank fixed to last bank"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x1FFFF,
        "Initial fixed bank end"
    );

    // Select PRG bank 3.

    serialWrite(mapper, 0xE000, 3);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x0C000,
        "Mode 3 switches lower bank"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Mode 3 preserves fixed upper bank"
    );

    check(
        mapper.cpuMapRead(0x8123, mapped)
        && mapped == 0x0C123,
        "Offset preserved within bank"
    );

    // All eight banks.

    bool allBanksCorrect = true;

    for (uint8_t bank = 0; bank < 8; bank++)
    {
        serialWrite(mapper, 0xE000, bank);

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

    // Mode 2: fixed first bank.

    serialWrite(mapper, 0x8000, 0x08);
    serialWrite(mapper, 0xE000, 4);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Mode 2 fixes first bank"
    );

    check(
        mapper.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x03FFF,
        "Mode 2 fixed bank end"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x10000,
        "Mode 2 switches upper bank"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x13FFF,
        "Mode 2 selected bank end"
    );

    // Mode 0: 32 KB switching.

    serialWrite(mapper, 0x8000, 0x00);
    serialWrite(mapper, 0xE000, 4);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x10000,
        "Mode 0 lower bank"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x14000,
        "Mode 0 upper bank"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x17FFF,
        "Mode 0 selected 32 KB bank end"
    );

    // Odd bank selection must select same pair.

    serialWrite(mapper, 0xE000, 5);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x10000,
        "32 KB mode ignores lowest bank bit"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x14000,
        "Odd selection preserves upper bank"
    );

    // Mode 1 behaves like mode 0.

    serialWrite(mapper, 0x8000, 0x04);
    serialWrite(mapper, 0xE000, 6);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x18000,
        "Mode 1 lower bank"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Mode 1 upper bank"
    );

    check(
        mapper.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x1FFFF,
        "Mode 1 final ROM byte"
    );

    // Bit 7 reset forces mode 3.

    mapper.cpuMapWrite(0x8000, mapped, 0x80);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x18000,
        "Serial reset preserves PRG selection"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Serial reset restores fixed last bank"
    );

    // Verify mode change with a different bank.

    serialWrite(mapper, 0xE000, 2);

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Serial reset forces mode 3"
    );

    // Bit 4 is not a PRG bank-selection bit.

    serialWrite(mapper, 0xE000, 0x13);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x0C000,
        "PRG RAM control bit ignored by ROM banking"
    );

    // Bank wrapping.

    serialWrite(mapper, 0xE000, 10);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x08000,
        "Bank selection wraps correctly"
    );

    // Incomplete transmission.

    mapper.cpuMapWrite(0xE000, mapped, 1);
    mapper.cpuMapWrite(0xE000, mapped, 1);
    mapper.cpuMapWrite(0xE000, mapped, 0);
    mapper.cpuMapWrite(0xE000, mapped, 0);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x08000,
        "Incomplete write preserves active bank"
    );

    mapper.cpuMapWrite(0xE000, mapped, 0);

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x0C000,
        "Fifth write activates new PRG bank"
    );

    // Invalid address.

    check(
        !mapper.cpuMapRead(0x7FFF, mapped),
        "Addresses below PRG ROM rejected"
    );

    // Full mapper reset.

    mapper.reset();

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0x00000,
        "Mapper reset restores bank zero"
    );

    check(
        mapper.cpuMapRead(0xC000, mapped)
        && mapped == 0x1C000,
        "Mapper reset restores fixed last bank"
    );

    // 256 KB cartridge.

    Mapper001 largeMapper(
        16, 0, true, Mirroring::Horizontal
    );

    serialWrite(largeMapper, 0xE000, 14);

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
        std::cout << "MMC1 PRG TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}