#include <iostream>
#include "Bus.hpp"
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

void serialWrite(Bus& bus, uint16_t address, uint8_t value)
{
    for (int i = 0; i < 5; i++)
    {
        bus.cpuWrite(address, (value >> i) & 1);
    }
}

int main()
{
    std::cout << "--- Bus PRG RAM Tests ---\n\n";

    Cartridge cartridge;

    cartridge.mapperID = 1;
    cartridge.prgBanks = 8;
    cartridge.chrBanks = 0;
    cartridge.chrRAM = true;

    cartridge.prgROM.resize(128 * 1024, 0);
    cartridge.chrROM.resize(8 * 1024, 0);

    if (!cartridge.initializeMapper())
    {
        std::cout << "Mapper initialization failed.\n";
        return 1;
    }

    Bus bus;
    bus.insertCartridge(cartridge);

    // Initial RAM state.
    check(cartridge.prgRAM.size() == 8192,
        "PRG RAM allocation");

    check(bus.cpuRead(0x6000) == 0,
        "Initial PRG RAM value");

    // Basic reads and writes.
    bus.cpuWrite(0x6000, 0x42);

    check(bus.cpuRead(0x6000) == 0x42,
        "PRG RAM first address");

    bus.cpuWrite(0x7FFF, 0xAB);

    check(bus.cpuRead(0x7FFF) == 0xAB,
        "PRG RAM last address");

    bus.cpuWrite(0x7000, 0x55);

    check(bus.cpuRead(0x7000) == 0x55,
        "PRG RAM middle address");

    // Verify the Zelda failure address.
    bus.cpuWrite(0x6EE9, 0xA9);

    check(bus.cpuRead(0x6EE9) == 0xA9,
        "Zelda instruction fetch regression");

    // Verify independent addresses.
    check(bus.cpuRead(0x6000) == 0x42,
        "Independent first address");

    check(bus.cpuRead(0x7FFF) == 0xAB,
        "Independent last address");

    // Verify RAM disable.
    serialWrite(bus, 0xE000, 0x10);

    check(bus.cpuRead(0x6000) == 0,
        "Disabled PRG RAM read");

    bus.cpuWrite(0x6000, 0x99);

    // Re-enable RAM.
    serialWrite(bus, 0xE000, 0x00);

    check(bus.cpuRead(0x6000) == 0x42,
        "Disabled PRG RAM write ignored");

    check(bus.cpuRead(0x6EE9) == 0xA9,
        "PRG RAM retained after re-enable");

    // Verify PRG bank switching preserves RAM.
    serialWrite(bus, 0xE000, 0x03);

    check(bus.cpuRead(0x7000) == 0x55,
        "PRG RAM survives bank switching");

    // Verify internal CPU RAM remains independent.
    bus.cpuWrite(0x0000, 0x77);

    check(bus.cpuRead(0x0000) == 0x77,
        "Internal CPU RAM");

    check(bus.cpuRead(0x0800) == 0x77,
        "Internal CPU RAM mirroring");

    check(bus.cpuRead(0x6000) == 0x42,
        "Internal RAM does not affect PRG RAM");

    // Test instruction execution from PRG RAM.
    // LDA #$80
    // STA $0604
    // NOP

    bus.cpuWrite(0x6EE9, 0xA9);
    bus.cpuWrite(0x6EEA, 0x80);
    bus.cpuWrite(0x6EEB, 0x8D);
    bus.cpuWrite(0x6EEC, 0x04);
    bus.cpuWrite(0x6EED, 0x06);
    bus.cpuWrite(0x6EEE, 0xEA);

    check(bus.cpuRead(0x6EE9) == 0xA9 &&
        bus.cpuRead(0x6EEA) == 0x80 &&
        bus.cpuRead(0x6EEB) == 0x8D &&
        bus.cpuRead(0x6EEC) == 0x04 &&
        bus.cpuRead(0x6EED) == 0x06 &&
        bus.cpuRead(0x6EEE) == 0xEA,
        "Executable instruction bytes in PRG RAM");

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    return failed == 0 ? 0 : 1;
}