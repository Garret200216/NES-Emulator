#include <iostream>
#include "APU.hpp"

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

void configurePulse(
    APU& apu,
    uint16_t base,
    uint8_t control,
    uint16_t period,
    uint8_t lengthIndex = 0)
{
    apu.cpuWrite(base, control);
    apu.cpuWrite(base + 1, 0x00);

    apu.cpuWrite(
        base + 2,
        static_cast<uint8_t>(period & 0xFF)
    );

    apu.cpuWrite(
        base + 3,
        static_cast<uint8_t>(
            (lengthIndex << 3) |
            ((period >> 8) & 0x07)
            )
    );
}

int measurePeriod(APU& apu, bool firstChannel)
{
    auto output = [&]()
        {
            return firstChannel
                ? apu.getPulse1Output()
                : apu.getPulse2Output();
        };

    int firstEdge = -1;
    uint8_t previous = output();

    for (int i = 1; i <= 100000; i++)
    {
        apu.clock();

        uint8_t current = output();

        if (previous == 0 && current > 0)
        {
            if (firstEdge >= 0)
                return i - firstEdge;

            firstEdge = i;
        }

        previous = current;
    }

    return -1;
}

uint8_t peakOutput(APU& apu)
{
    uint8_t peak = 0;

    for (int i = 0; i < 256; i++)
    {
        apu.clock();

        uint8_t output = apu.getPulse1Output();

        if (output > peak)
            peak = output;
    }

    return peak;
}

int main()
{
    APU apu;

    // Test 1: Reset.
    apu.reset();

    check(
        apu.getPulse1Output() == 0 &&
        apu.getPulse2Output() == 0 &&
        apu.cpuRead(0x4015) == 0,
        "Reset produces silence"
    );

    // Test 2: Enable and load length.
    apu.cpuWrite(0x4015, 0x03);

    configurePulse(apu, 0x4000, 0xBF, 100);
    configurePulse(apu, 0x4004, 0xBF, 100);

    check(
        (apu.cpuRead(0x4015) & 0x03) == 0x03,
        "Both pulse channels active"
    );

    // Test 3: Disable channels.
    apu.cpuWrite(0x4015, 0x00);

    check(
        apu.cpuRead(0x4015) == 0 &&
        apu.getPulse1Output() == 0 &&
        apu.getPulse2Output() == 0,
        "Disabling clears length counters"
    );

    // Test 4: Duty cycles.
    const int expectedHigh[4] = { 1, 2, 4, 6 };

    for (int duty = 0; duty < 4; duty++)
    {
        apu.reset();
        apu.cpuWrite(0x4015, 0x01);

        configurePulse(
            apu,
            0x4000,
            static_cast<uint8_t>(
                (duty << 6) | 0x3F
                ),
            15
        );

        int highSamples = 0;

        for (int i = 0; i < 8; i++)
        {
            advance(apu, 32);

            if (apu.getPulse1Output() == 15)
                highSamples++;
        }

        check(
            highSamples == expectedHigh[duty],
            "Duty cycle pattern"
        );
    }

    // Test 5: Frequency.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0xBF, 100);

    check(
        measurePeriod(apu, true) == 16 * 101,
        "Pulse frequency period"
    );

    // Test 6: Length expiration.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0x9F, 100, 3);

    advance(apu, 29830);

    check(
        (apu.cpuRead(0x4015) & 0x01) == 0,
        "Length counter expires"
    );

    // Test 7: Length halt.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0xBF, 100, 3);

    advance(apu, 100000);

    check(
        (apu.cpuRead(0x4015) & 0x01) != 0,
        "Length halt prevents expiration"
    );

    // Test 8: Envelope decay.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0x80, 15, 1);

    advance(apu, 7457);

    check(
        peakOutput(apu) == 15,
        "Envelope starts at maximum volume"
    );

    advance(apu, 7457);

    check(
        peakOutput(apu) == 14,
        "Envelope volume decreases"
    );

    // Test 9: Envelope looping.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0xA0, 15);

    advance(apu, 119320);

    check(
        peakOutput(apu) == 0,
        "Envelope reaches zero"
    );

    advance(apu, 7457);

    check(
        peakOutput(apu) == 15,
        "Envelope loops to maximum"
    );

    // Test 10: Positive sweep.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0xBF, 100);

    apu.cpuWrite(0x4001, 0x81);

    advance(apu, 14913);

    check(
        measurePeriod(apu, true) == 16 * 151,
        "Positive sweep increases timer period"
    );

    // Test 11: Negative sweep difference.
    apu.reset();
    apu.cpuWrite(0x4015, 0x03);

    configurePulse(apu, 0x4000, 0xBF, 100);
    configurePulse(apu, 0x4004, 0xBF, 100);

    apu.cpuWrite(0x4001, 0x89);
    apu.cpuWrite(0x4005, 0x89);

    advance(apu, 14913);

    check(
        measurePeriod(apu, true) == 16 * 50,
        "Pulse 1 negative sweep"
    );

    check(
        measurePeriod(apu, false) == 16 * 51,
        "Pulse 2 negative sweep"
    );

    // Test 12: Sweep muting.
    apu.reset();
    apu.cpuWrite(0x4015, 0x01);

    configurePulse(apu, 0x4000, 0xBF, 1500);

    apu.cpuWrite(0x4001, 0x01);

    bool silent = true;

    for (int i = 0; i < 30000; i++)
    {
        apu.clock();

        if (apu.getPulse1Output() != 0)
            silent = false;
    }

    check(silent, "Sweep overflow mutes channel");

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "APU PULSE TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}