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
    Mapper001 mapper(
        8, 0, true, Mirroring::Horizontal
    );

    uint32_t mapped = 0;

    check(
        mapper.isPRGRAMEnabled(),
        "PRG RAM enabled after initialization"
    );

    serialWrite(mapper, 0xE000, 0x10);

    check(
        !mapper.isPRGRAMEnabled(),
        "Bit 4 disables PRG RAM"
    );

    serialWrite(mapper, 0xE000, 0x00);

    check(
        mapper.isPRGRAMEnabled(),
        "Clearing bit 4 enables PRG RAM"
    );

    serialWrite(mapper, 0xE000, 0x03);

    check(
        mapper.isPRGRAMEnabled(),
        "PRG bank switching preserves enabled RAM"
    );

    serialWrite(mapper, 0xE000, 0x13);

    check(
        !mapper.isPRGRAMEnabled(),
        "Bank switching and RAM disabling combined"
    );

    check(
        mapper.cpuMapRead(0x8000, mapped)
        && mapped == 0xC000,
        "RAM control does not affect PRG ROM mapping"
    );

    serialWrite(mapper, 0x8000, 0x1C);

    check(
        !mapper.isPRGRAMEnabled(),
        "Control register preserves RAM state"
    );

    serialWrite(mapper, 0xA000, 0x01);
    serialWrite(mapper, 0xC000, 0x02);

    check(
        !mapper.isPRGRAMEnabled(),
        "CHR registers preserve RAM state"
    );

    mapper.cpuMapWrite(0x8000, mapped, 0x80);

    check(
        !mapper.isPRGRAMEnabled(),
        "Serial reset preserves RAM state"
    );

    // Begin an incomplete transmission
    // of PRG register value zero.

    for (int i = 0; i < 4; i++)
    {
        mapper.cpuMapWrite(0xE000, mapped, 0);
    }

    check(
        !mapper.isPRGRAMEnabled(),
        "Incomplete transmission preserves RAM state"
    );

    mapper.cpuMapWrite(0xE000, mapped, 0);

    check(
        mapper.isPRGRAMEnabled(),
        "Fifth write updates RAM state"
    );

    serialWrite(mapper, 0xE000, 0x10);

    mapper.reset();

    check(
        mapper.isPRGRAMEnabled(),
        "Full mapper reset enables PRG RAM"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MMC1 RAM TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}