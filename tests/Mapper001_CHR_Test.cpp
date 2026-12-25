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
    // 128 KB PRG ROM, 32 KB CHR ROM.
    Mapper001 mapper(
        8, 4, false, Mirroring::Horizontal
    );

    uint32_t mapped = 0;

    // Default 8 KB mode.

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "Initial CHR bank start"
    );

    check(
        mapper.ppuMapRead(0x0FFF, mapped)
        && mapped == 0x0FFF,
        "Initial lower CHR region end"
    );

    check(
        mapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x1000,
        "Initial upper CHR region start"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x1FFF,
        "Initial CHR bank end"
    );

    // Select 8 KB pair starting at bank 4.

    serialWrite(mapper, 0xA000, 4);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x4000,
        "8 KB mode switches lower region"
    );

    check(
        mapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x5000,
        "8 KB mode switches upper region"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x5FFF,
        "Selected 8 KB bank end"
    );

    // Odd bank selection.

    serialWrite(mapper, 0xA000, 5);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x4000,
        "8 KB mode ignores lowest bank bit"
    );

    // CHR bank 1 ignored in 8 KB mode.

    serialWrite(mapper, 0xC000, 7);

    check(
        mapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x5000,
        "8 KB mode ignores CHR register 1"
    );

    // Enable independent 4 KB banking.

    serialWrite(mapper, 0x8000, 0x1C);

    serialWrite(mapper, 0xA000, 2);
    serialWrite(mapper, 0xC000, 6);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x2000,
        "4 KB mode selects lower bank"
    );

    check(
        mapper.ppuMapRead(0x0FFF, mapped)
        && mapped == 0x2FFF,
        "4 KB lower bank end"
    );

    check(
        mapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x6000,
        "4 KB mode selects upper bank"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x6FFF,
        "4 KB upper bank end"
    );

    // Independent switching.

    serialWrite(mapper, 0xA000, 3);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x3000,
        "Lower CHR bank switches independently"
    );

    check(
        mapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x6000,
        "Lower switching preserves upper bank"
    );

    serialWrite(mapper, 0xC000, 7);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x3000,
        "Upper switching preserves lower bank"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x7FFF,
        "Final CHR ROM byte"
    );

    check(
        mapper.ppuMapRead(0x1234, mapped)
        && mapped == 0x7234,
        "Offset preserved inside CHR bank"
    );

    // Bank wrapping.

    serialWrite(mapper, 0xA000, 10);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x2000,
        "CHR bank selection wraps correctly"
    );

    // ROM protection.

    check(
        !mapper.ppuMapWrite(0x0000, mapped),
        "CHR ROM writes rejected"
    );

    check(
        !mapper.ppuMapWrite(0x1FFF, mapped),
        "Upper CHR ROM writes rejected"
    );

    check(
        !mapper.ppuMapRead(0x2000, mapped),
        "Invalid PPU reads rejected"
    );

    // Return to 8 KB mode.

    serialWrite(mapper, 0x8000, 0x0C);
    serialWrite(mapper, 0xA000, 6);

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x6000,
        "Returning to 8 KB mode"
    );

    check(
        mapper.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x7FFF,
        "Final 8 KB CHR bank end"
    );

    // Reset.

    mapper.reset();

    check(
        mapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "Reset restores initial CHR bank"
    );

    check(
        mapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x1000,
        "Reset restores 8 KB mode"
    );

    // Zelda-style cartridge:
    // 128 KB PRG ROM, 8 KB CHR RAM.

    Mapper001 ramMapper(
        8, 0, true, Mirroring::Horizontal
    );

    check(
        ramMapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "CHR RAM initial read"
    );

    check(
        ramMapper.ppuMapWrite(0x0000, mapped)
        && mapped == 0x0000,
        "CHR RAM writes accepted"
    );

    check(
        ramMapper.ppuMapWrite(0x1FFF, mapped)
        && mapped == 0x1FFF,
        "CHR RAM final byte writable"
    );

    // Independent CHR RAM banking.

    serialWrite(ramMapper, 0x8000, 0x1C);
    serialWrite(ramMapper, 0xA000, 1);
    serialWrite(ramMapper, 0xC000, 0);

    check(
        ramMapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x1000,
        "CHR RAM lower bank switched"
    );

    check(
        ramMapper.ppuMapRead(0x1000, mapped)
        && mapped == 0x0000,
        "CHR RAM upper bank switched"
    );

    check(
        ramMapper.ppuMapWrite(0x0234, mapped)
        && mapped == 0x1234,
        "CHR RAM writes respect lower banking"
    );

    check(
        ramMapper.ppuMapWrite(0x1234, mapped)
        && mapped == 0x0234,
        "CHR RAM writes respect upper banking"
    );

    check(
        !ramMapper.ppuMapWrite(0x2000, mapped),
        "Invalid CHR RAM writes rejected"
    );

    serialWrite(ramMapper, 0xA000, 31);

    check(
        ramMapper.ppuMapRead(0x0000, mapped)
        && mapped == 0x1000,
        "CHR RAM bank selection wraps"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MMC1 CHR TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}