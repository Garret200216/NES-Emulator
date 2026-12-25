#include <iostream>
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

void configurePulse(APU& apu)
{
    apu.cpuWrite(0x4015, 0x01);
    apu.cpuWrite(0x4000, 0xDF);
    apu.cpuWrite(0x4001, 0x00);
    apu.cpuWrite(0x4002, 0x40);

    // Length table index 3 = 2.
    apu.cpuWrite(0x4003, 0x18);
}

int main()
{
    Cartridge cartridge;

    cartridge.mapperID = 0;
    cartridge.prgBanks = 2;
    cartridge.prgROM.resize(32768, 0);

    Bus bus;
    bus.insertCartridge(cartridge);

    APU apu;

    apu.reset();
    apu.connectBus(bus);
    bus.connectAPU(apu);

    // Test 1: Reset state.
    check(
        !apu.isFrameIRQPending() &&
        !apu.isIRQPending(),
        "Reset clears interrupt flags"
    );

    // Test 2: No premature frame IRQ.
    advance(apu, 29827);

    check(
        !apu.isFrameIRQPending(),
        "No IRQ before cycle 29828"
    );

    // Test 3: First IRQ assertion.
    apu.clock();

    check(
        apu.isFrameIRQPending(),
        "Frame IRQ asserted at cycle 29828"
    );

    // Test 4: Combined IRQ signal.
    check(
        apu.isIRQPending(),
        "Frame IRQ asserts combined IRQ signal"
    );

    // Test 5: Reading status returns IRQ flag.
    uint8_t status = apu.cpuRead(0x4015);

    check(
        (status & 0x40) != 0,
        "Status register reports frame IRQ"
    );

    // Test 6: Reading status clears frame IRQ.
    check(
        !apu.isFrameIRQPending(),
        "Status read clears frame IRQ"
    );

    // Test 7: IRQ reassertion at cycle 29829.
    apu.clock();

    check(
        apu.isFrameIRQPending(),
        "IRQ reasserted at cycle 29829"
    );

    apu.cpuRead(0x4015);

    // Test 8: IRQ reassertion at cycle 29830.
    apu.clock();

    check(
        apu.isFrameIRQPending(),
        "IRQ reasserted at cycle 29830"
    );

    apu.cpuRead(0x4015);

    // Test 9: No IRQ after sequence restart.
    apu.clock();

    check(
        !apu.isFrameIRQPending(),
        "IRQ assertion ends after cycle 29830"
    );

    // Test 10: Repeating frame sequence.
    advance(apu, 29827);

    check(
        apu.isFrameIRQPending(),
        "Four-step sequence repeats correctly"
    );

    // Test 11: Interrupt inhibit clears flag.
    apu.cpuWrite(0x4017, 0x40);

    check(
        !apu.isFrameIRQPending(),
        "Interrupt inhibit immediately clears IRQ"
    );

    // Test 12: Interrupt inhibit prevents IRQ.
    advance(apu, 100000);

    check(
        !apu.isFrameIRQPending(),
        "Interrupt inhibit prevents new IRQs"
    );

    // Test 13: Five-step mode produces no IRQ.
    apu.reset();

    apu.cpuWrite(0x4017, 0x80);

    advance(apu, 150000);

    check(
        !apu.isFrameIRQPending(),
        "Five-step mode produces no frame IRQ"
    );

    // Test 14: Mode selection alone preserves IRQ.
    apu.reset();

    advance(apu, 29828);

    apu.cpuWrite(0x4017, 0x80);

    check(
        apu.isFrameIRQPending(),
        "Five-step selection preserves pending IRQ"
    );

    // Test 15: Status writes preserve frame IRQ.
    apu.cpuWrite(0x4015, 0x00);

    check(
        apu.isFrameIRQPending(),
        "Status write preserves frame IRQ"
    );

    // Test 16: Three-cycle reset delay.
    apu.reset();

    configurePulse(apu);

    apu.cpuWrite(0x4017, 0xC0);

    advance(apu, 2);

    bool correctDelay =
        (apu.cpuRead(0x4015) & 0x01) != 0;

    apu.clock();

    // The first half-frame reduces length to 1.
    correctDelay =
        correctDelay &&
        (apu.cpuRead(0x4015) & 0x01) != 0;

    // The next half-frame reduces length to 0.
    advance(apu, 14912);

    correctDelay =
        correctDelay &&
        (apu.cpuRead(0x4015) & 0x01) != 0;

    apu.clock();

    correctDelay =
        correctDelay &&
        (apu.cpuRead(0x4015) & 0x01) == 0;

    check(
        correctDelay,
        "Three-cycle delayed frame reset"
    );

    // Test 17: Four-cycle reset delay.
    apu.reset();

    apu.clock();

    configurePulse(apu);

    apu.cpuWrite(0x4017, 0xC0);

    advance(apu, 4 + 14912);

    bool correctOddDelay =
        (apu.cpuRead(0x4015) & 0x01) != 0;

    apu.clock();

    correctOddDelay =
        correctOddDelay &&
        (apu.cpuRead(0x4015) & 0x01) == 0;

    check(
        correctOddDelay,
        "Four-cycle delayed frame reset"
    );

    // Test 18: Four-step half-frame timing.
    apu.reset();

    configurePulse(apu);

    advance(apu, 29828);

    bool correctHalfFrame =
        (apu.cpuRead(0x4015) & 0x01) != 0;

    apu.clock();

    correctHalfFrame =
        correctHalfFrame &&
        (apu.cpuRead(0x4015) & 0x01) == 0;

    check(
        correctHalfFrame,
        "Four-step half-frame timing"
    );

    // Test 19: Frame IRQ and DMC IRQ coexist.
    apu.reset();

    apu.cpuWrite(0x4010, 0x8F);
    apu.cpuWrite(0x4012, 0x00);
    apu.cpuWrite(0x4013, 0x00);
    apu.cpuWrite(0x4015, 0x10);

    advance(apu, 29828);

    check(
        apu.isFrameIRQPending() &&
        apu.isDMCIRQPending() &&
        apu.isIRQPending(),
        "Frame and DMC IRQ coexist"
    );

    // Test 20: Reading status preserves DMC IRQ.
    status = apu.cpuRead(0x4015);

    check(
        (status & 0xC0) == 0xC0 &&
        !apu.isFrameIRQPending() &&
        apu.isDMCIRQPending() &&
        apu.isIRQPending(),
        "Frame acknowledgement preserves DMC IRQ"
    );

    // Test 21: Frame IRQ inhibit preserves DMC IRQ.
    apu.cpuWrite(0x4017, 0x40);

    check(
        !apu.isFrameIRQPending() &&
        apu.isDMCIRQPending(),
        "Frame IRQ inhibit preserves DMC IRQ"
    );

    // Test 22: Combined IRQ clears.
    apu.cpuWrite(0x4015, 0x00);

    check(
        !apu.isIRQPending(),
        "Combined IRQ clears when both sources clear"
    );

    // Test 23: Re-enabling frame interrupts.
    apu.reset();

    apu.cpuWrite(0x4017, 0x40);

    advance(apu, 40000);

    apu.cpuWrite(0x4017, 0x00);

    advance(apu, 40000);

    check(
        apu.isFrameIRQPending(),
        "Frame interrupts can be re-enabled"
    );

    // Test 24: IRQ remains pending until acknowledged.
    apu.reset();

    advance(apu, 40000);

    check(
        apu.isFrameIRQPending(),
        "Frame IRQ remains pending until acknowledged"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "APU FRAME TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}