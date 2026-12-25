#include <iostream>
#include "Mapper000.hpp"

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
    Mapper000 nrom128(
        1, 1, false, Mirroring::Horizontal
    );

    Mapper000 nrom256(
        2, 1, false, Mirroring::Vertical
    );

    Mapper000 nromRAM(
        1, 0, true, Mirroring::Horizontal
    );

    uint32_t mapped = 0;

    // NROM-128

    check(
        nrom128.cpuMapRead(0x8000, mapped)
        && mapped == 0x0000,
        "NROM-128 lower bank start"
    );

    check(
        nrom128.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x3FFF,
        "NROM-128 lower bank end"
    );

    check(
        nrom128.cpuMapRead(0xC000, mapped)
        && mapped == 0x0000,
        "NROM-128 upper bank mirrors lower bank"
    );

    check(
        nrom128.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x3FFF,
        "NROM-128 mirrored bank end"
    );

    // NROM-256

    check(
        nrom256.cpuMapRead(0x8000, mapped)
        && mapped == 0x0000,
        "NROM-256 first bank start"
    );

    check(
        nrom256.cpuMapRead(0xBFFF, mapped)
        && mapped == 0x3FFF,
        "NROM-256 first bank end"
    );

    check(
        nrom256.cpuMapRead(0xC000, mapped)
        && mapped == 0x4000,
        "NROM-256 second bank start"
    );

    check(
        nrom256.cpuMapRead(0xFFFF, mapped)
        && mapped == 0x7FFF,
        "NROM-256 second bank end"
    );

    // CPU address restrictions

    check(
        !nrom256.cpuMapRead(0x7FFF, mapped),
        "Reject CPU address below PRG ROM"
    );

    check(
        !nrom256.cpuMapWrite(0x8000, mapped, 0xFF),
        "PRG ROM writes rejected"
    );

    // CHR memory

    check(
        nrom256.ppuMapRead(0x0000, mapped)
        && mapped == 0x0000,
        "CHR memory start"
    );

    check(
        nrom256.ppuMapRead(0x1FFF, mapped)
        && mapped == 0x1FFF,
        "CHR memory end"
    );

    check(
        !nrom256.ppuMapRead(0x2000, mapped),
        "Reject PPU address outside CHR memory"
    );

    check(
        !nrom256.ppuMapWrite(0x1000, mapped),
        "CHR ROM writes rejected"
    );

    check(
        nromRAM.ppuMapWrite(0x1000, mapped)
        && mapped == 0x1000,
        "CHR RAM writes accepted"
    );

    check(
        nromRAM.ppuMapRead(0x1000, mapped)
        && mapped == 0x1000,
        "CHR RAM reads accepted"
    );

    check(
        !nromRAM.ppuMapWrite(0x2000, mapped),
        "Reject CHR RAM writes outside range"
    );

    // Mirroring

    check(
        nrom128.getMirroring()
        == Mirroring::Horizontal,
        "Horizontal mirroring preserved"
    );

    check(
        nrom256.getMirroring()
        == Mirroring::Vertical,
        "Vertical mirroring preserved"
    );

    // IRQ

    check(
        !nrom256.isIRQPending(),
        "NROM generates no interrupts"
    );

    // Reset

    nrom256.reset();

    check(
        nrom256.cpuMapRead(0xC000, mapped)
        && mapped == 0x4000,
        "Reset preserves fixed NROM mapping"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "MAPPER 000 TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}