#include <iostream>
#include <algorithm>
#include "APU.hpp"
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

void advance(APU& apu, int cycles)
{
    for (int i = 0; i < cycles; i++)
    {
        apu.clock();
    }
}

void configureDMC(
    APU& apu,
    uint8_t control,
    uint8_t output,
    uint8_t address,
    uint8_t length)
{
    apu.cpuWrite(0x4010, control);
    apu.cpuWrite(0x4011, output);
    apu.cpuWrite(0x4012, address);
    apu.cpuWrite(0x4013, length);
    apu.cpuWrite(0x4015, 0x10);
}

int main()
{
    Cartridge cartridge;

    cartridge.mapperID = 0;
    cartridge.prgBanks = 2;
    cartridge.prgROM.resize(32768, 0);

    cartridge.initializeMapper();

    Bus bus;
    bus.insertCartridge(cartridge);

    APU apu;

    apu.reset();
    apu.connectBus(bus);
    bus.connectAPU(apu);

    // Test 1: Reset state.
    check(
        apu.getDMCOutput() == 0 &&
        (apu.cpuRead(0x4015) & 0x90) == 0 &&
        apu.consumeDMCStallCycles() == 0,
        "Correct DMC reset state"
    );

    // Test 2: Direct output.
    apu.cpuWrite(0x4011, 64);

    check(
        apu.getDMCOutput() == 64,
        "Direct output register"
    );

    // Test 3: Seven-bit output mask.
    apu.cpuWrite(0x4011, 0xFF);

    check(
        apu.getDMCOutput() == 127,
        "Output register limited to seven bits"
    );

    // Test 4: Output retained when disabled.
    apu.cpuWrite(0x4015, 0x00);

    advance(apu, 1000);

    check(
        apu.getDMCOutput() == 127,
        "Disabled DMC retains output level"
    );

    // Test 5: Enabling starts a sample.
    apu.reset();

    configureDMC(apu, 0x0F, 64, 0, 0);

    check(
        (apu.cpuRead(0x4015) & 0x10) != 0,
        "Enabling starts sample reader"
    );

    // Test 6: Fetching final byte clears active status.
    apu.clock();

    check(
        (apu.cpuRead(0x4015) & 0x10) == 0,
        "Final byte clears active status"
    );

    // Test 7: DMA stall.
    check(
        apu.consumeDMCStallCycles() == 4,
        "Sample fetch requests four CPU stall cycles"
    );

    // Test 8: Stall counter clears after consumption.
    check(
        apu.consumeDMCStallCycles() == 0,
        "Consumed stall cycles are cleared"
    );

    // Test 9: Sample address calculation.
    apu.reset();

    // $4012 = 1 means CPU address $C040.
    cartridge.prgROM[0x4000] = 0x00;
    cartridge.prgROM[0x4040] = 0xFF;

    configureDMC(apu, 0x0F, 64, 1, 0);

    advance(apu, 1 + 15 * 54);

    check(
        apu.getDMCOutput() == 80,
        "Correct sample starting address"
    );

    // Test 10: Decode all one bits.
    apu.reset();

    cartridge.prgROM[0x4000] = 0xFF;

    configureDMC(apu, 0x0F, 64, 0, 0);

    advance(apu, 1 + 15 * 54);

    check(
        apu.getDMCOutput() == 80,
        "One bits increase output by two"
    );

    // Test 11: Decode all zero bits.
    apu.reset();

    cartridge.prgROM[0x4000] = 0x00;

    configureDMC(apu, 0x0F, 64, 0, 0);

    advance(apu, 1 + 15 * 54);

    check(
        apu.getDMCOutput() == 48,
        "Zero bits decrease output by two"
    );

    // Test 12: Least significant bit first.
    apu.reset();

    cartridge.prgROM[0x4000] = 0x8B;

    configureDMC(apu, 0x0F, 64, 0, 0);

    const uint8_t expected[8] =
    {
        66, 68, 66, 68,
        66, 64, 62, 64
    };

    bool correctSequence = true;

    advance(apu, 1 + 7 * 54);

    for (int i = 0; i < 8; i++)
    {
        advance(apu, 54);

        if (apu.getDMCOutput() != expected[i])
        {
            correctSequence = false;
        }
    }

    check(
        correctSequence,
        "Correct least-significant-bit-first decoding"
    );

    // Test 13: Upper amplitude limit.
    apu.reset();

    cartridge.prgROM[0x4000] = 0xFF;

    configureDMC(apu, 0x0F, 124, 0, 0);

    advance(apu, 1 + 15 * 54);

    check(
        apu.getDMCOutput() == 126,
        "Output cannot overflow"
    );

    // Test 14: Lower amplitude limit.
    apu.reset();

    cartridge.prgROM[0x4000] = 0x00;

    configureDMC(apu, 0x0F, 3, 0, 0);

    advance(apu, 1 + 15 * 54);

    check(
        apu.getDMCOutput() == 1,
        "Output cannot underflow"
    );

    // Test 15: All sixteen timer periods.
    const int periods[16] =
    {
        428, 380, 340, 320,
        286, 254, 226, 214,
        190, 160, 142, 128,
        106, 84, 72, 54
    };

    bool correctPeriods = true;

    for (int i = 0; i < 16; i++)
    {
        apu.reset();

        cartridge.prgROM[0x4000] = 0xFF;

        configureDMC(
            apu,
            static_cast<uint8_t>(i),
            64,
            0,
            0
        );

        advance(apu, 1 + 7 * periods[i]);

        if (apu.getDMCOutput() != 64)
        {
            correctPeriods = false;
        }

        advance(apu, periods[i] - 1);

        if (apu.getDMCOutput() != 64)
        {
            correctPeriods = false;
        }

        apu.clock();

        if (apu.getDMCOutput() != 66)
        {
            correctPeriods = false;
        }

        advance(apu, periods[i]);

        if (apu.getDMCOutput() != 68)
        {
            correctPeriods = false;
        }
    }

    check(
        correctPeriods,
        "All sixteen DMC timer periods correct"
    );

    // Test 16: Sample length calculation.
    apu.reset();

    // Length register 1 means 17 bytes.
    configureDMC(apu, 0x0F, 64, 0, 1);

    advance(apu, 8000);

    check(
        apu.consumeDMCStallCycles() == 17 * 4 &&
        (apu.cpuRead(0x4015) & 0x10) == 0,
        "Correct sample length calculation"
    );

    // Test 17: Sample looping.
    apu.reset();

    cartridge.prgROM[0x4000] = 0xFF;

    configureDMC(apu, 0x4F, 64, 0, 0);

    advance(apu, 3000);

    check(
        (apu.cpuRead(0x4015) & 0x10) != 0 &&
        apu.consumeDMCStallCycles() > 4 &&
        apu.getDMCOutput() > 80,
        "Looping restarts sample"
    );

    // Test 18: Disabling stops further reads.
    apu.cpuWrite(0x4015, 0x00);

    advance(apu, 3000);

    check(
        apu.consumeDMCStallCycles() == 0 &&
        (apu.cpuRead(0x4015) & 0x10) == 0,
        "Disabling stops sample fetching"
    );

    // Test 19: IRQ generation.
    apu.reset();

    configureDMC(apu, 0x8F, 64, 0, 0);

    apu.clock();

    check(
        apu.isDMCIRQPending() &&
        (apu.cpuRead(0x4015) & 0x80) != 0,
        "Sample completion generates IRQ"
    );

    // Test 20: Reading status preserves IRQ.
    apu.cpuRead(0x4015);

    check(
        apu.isDMCIRQPending(),
        "Status read preserves DMC IRQ"
    );

    // Test 21: Status write clears IRQ.
    apu.cpuWrite(0x4015, 0x00);

    check(
        !apu.isDMCIRQPending(),
        "Status write clears DMC IRQ"
    );

    // Test 22: Disabling IRQ clears pending IRQ.
    apu.reset();

    configureDMC(apu, 0x8F, 64, 0, 0);

    apu.clock();

    apu.cpuWrite(0x4010, 0x0F);

    check(
        !apu.isDMCIRQPending(),
        "Disabling IRQ clears pending interrupt"
    );

    // Test 23: Looping takes priority over IRQ.
    apu.reset();

    configureDMC(apu, 0xCF, 64, 0, 0);

    advance(apu, 3000);

    check(
        !apu.isDMCIRQPending() &&
        (apu.cpuRead(0x4015) & 0x10) != 0,
        "Looping prevents completion IRQ"
    );

    // Test 24: Address wrapping.
    apu.reset();

    std::fill(
        cartridge.prgROM.begin(),
        cartridge.prgROM.end(),
        static_cast<uint8_t>(0x55)
    );

    // The first 64 bytes are balanced samples.
    // The 65th byte must come from $8000.
    cartridge.prgROM[0x0000] = 0xFF;

    // Start at $FFC0 with a 65-byte sample.
    configureDMC(apu, 0x0F, 64, 0xFF, 4);

    advance(apu, 1 + 527 * 54);

    check(
        apu.getDMCOutput() == 80 &&
        apu.consumeDMCStallCycles() == 65 * 4,
        "Sample address wraps from FFFF to 8000"
    );

    // Test 25: Silence retains final amplitude.
    advance(apu, 10000);

    check(
        apu.getDMCOutput() == 80,
        "Completed sample retains final amplitude"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "APU DMC TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}