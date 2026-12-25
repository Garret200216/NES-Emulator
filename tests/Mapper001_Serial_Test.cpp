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
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Initial control register state"
    );

    // Write four bits of value 2.
    mapper.cpuMapWrite(0x8000, mapped, 0);
    mapper.cpuMapWrite(0x8000, mapped, 1);
    mapper.cpuMapWrite(0x8000, mapped, 0);
    mapper.cpuMapWrite(0x8000, mapped, 0);

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Four writes do not commit register"
    );

    // Fifth bit completes the write.
    mapper.cpuMapWrite(0x8000, mapped, 0);

    check(
        mapper.getMirroring()
        == Mirroring::Vertical,
        "Fifth write commits register"
    );

    serialWrite(mapper, 0x8000, 3);

    check(
        mapper.getMirroring()
        == Mirroring::Horizontal,
        "Serial register automatically resets"
    );

    serialWrite(mapper, 0x8000, 1);

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenUpper,
        "Single-screen upper mirroring"
    );

    serialWrite(mapper, 0x8000, 0);

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Single-screen lower mirroring"
    );

    // Begin an incomplete write.
    mapper.cpuMapWrite(0x8000, mapped, 1);
    mapper.cpuMapWrite(0x8000, mapped, 1);

    // Abort it.
    mapper.cpuMapWrite(0x8000, mapped, 0x80);

    serialWrite(mapper, 0x8000, 2);

    check(
        mapper.getMirroring()
        == Mirroring::Vertical,
        "Bit 7 discards incomplete transmission"
    );

    mapper.cpuMapWrite(0x8000, mapped, 0x80);

    check(
        mapper.getMirroring()
        == Mirroring::Vertical,
        "Serial reset preserves mirroring bits"
    );

    // The fifth address determines the register.
    mapper.cpuMapWrite(0xE000, mapped, 1);
    mapper.cpuMapWrite(0xA000, mapped, 1);
    mapper.cpuMapWrite(0xC000, mapped, 0);
    mapper.cpuMapWrite(0xE000, mapped, 0);
    mapper.cpuMapWrite(0x8000, mapped, 0);

    check(
        mapper.getMirroring()
        == Mirroring::Horizontal,
        "Fifth write address selects register"
    );

    serialWrite(mapper, 0xA000, 0);
    serialWrite(mapper, 0xC000, 0);
    serialWrite(mapper, 0xE000, 0);

    check(
        mapper.getMirroring()
        == Mirroring::Horizontal,
        "Other registers do not change mirroring"
    );

    serialWrite(mapper, 0x7000, 0);

    check(
        mapper.getMirroring()
        == Mirroring::Horizontal,
        "Invalid CPU addresses ignored"
    );

    // Only bit zero contributes to the value.
    for (int i = 0; i < 5; i++)
    {
        mapper.cpuMapWrite(0x8000, mapped, 0x7E);
    }

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Only bit zero enters serial register"
    );

    serialWrite(mapper, 0x8000, 3);

    mapper.reset();

    check(
        mapper.getMirroring()
        == Mirroring::OneScreenLower,
        "Mapper reset restores initial state"
    );

    check(
        !mapper.isIRQPending(),
        "MMC1 generates no interrupts"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MMC1 SERIAL TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}