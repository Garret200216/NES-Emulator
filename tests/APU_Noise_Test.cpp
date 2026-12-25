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
        apu.clock();
}

void configureNoise(
    APU& apu,
    uint8_t control,
    uint8_t period,
    bool shortMode = false,
    uint8_t lengthIndex = 0)
{
    apu.cpuWrite(0x400C, control);

    apu.cpuWrite(
        0x400E,
        static_cast<uint8_t>(
            (shortMode ? 0x80 : 0x00) |
            (period & 0x0F)
            )
    );

    apu.cpuWrite(
        0x400F,
        static_cast<uint8_t>(lengthIndex << 3)
    );
}

uint8_t peakOutput(APU& apu, int cycles = 256)
{
    uint8_t peak = 0;

    for (int i = 0; i < cycles; i++)
    {
        apu.clock();

        uint8_t output = apu.getNoiseOutput();

        if (output > peak)
            peak = output;
    }

    return peak;
}

bool verifySequence(
    APU& apu,
    bool shortMode,
    int period,
    int steps)
{
    uint16_t reference = 1;

    for (int i = 0; i < steps; i++)
    {
        uint16_t feedback =
            (reference ^
                (reference >> (shortMode ? 6 : 1))) & 1;

        reference = static_cast<uint16_t>(
            (reference >> 1) | (feedback << 14)
            );

        advance(apu, i == 0 ? 1 : period);

        uint8_t expected =
            (reference & 1) ? 0 : 15;

        if (apu.getNoiseOutput() != expected)
            return false;
    }

    return true;
}

int main()
{
    APU apu;

    // Test 1: Reset.
    apu.reset();

    check(
        peakOutput(apu) == 0 &&
        apu.cpuRead(0x4015) == 0,
        "Reset produces silence"
    );

    // Test 2: Enable and load length.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x3F, 0);

    check(
        (apu.cpuRead(0x4015) & 0x08) != 0,
        "Noise length counter loads"
    );

    // Test 3: Disable channel.
    apu.cpuWrite(0x4015, 0x00);

    check(
        (apu.cpuRead(0x4015) & 0x08) == 0 &&
        peakOutput(apu) == 0,
        "Disabling clears length and silences output"
    );

    // Test 4: Write while disabled.
    configureNoise(apu, 0x3F, 0);

    check(
        (apu.cpuRead(0x4015) & 0x08) == 0,
        "Disabled channel cannot load length"
    );

    // Test 5: Long mode sequence.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x3F, 0, false);

    check(
        verifySequence(apu, false, 4, 32767),
        "Correct long mode noise sequence"
    );

    // Test 6: Short mode sequence.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x3F, 0, true);

    check(
        verifySequence(apu, true, 4, 1000),
        "Correct short mode noise sequence"
    );

    // Test 7: All timer periods.
    const int periods[16] =
    {
        4, 8, 16, 32,
        64, 96, 128, 160,
        202, 254, 380, 508,
        762, 1016, 2034, 4068
    };

    bool correctPeriods = true;

    for (int i = 0; i < 16; i++)
    {
        apu.reset();
        apu.cpuWrite(0x4015, 0x08);

        configureNoise(
            apu,
            0x3F,
            static_cast<uint8_t>(i)
        );

        // First shift occurs on the first clock.
        apu.clock();

        // Verify the output at every CPU cycle.
        uint16_t reference = 0x4000;

        for (int step = 0; step < 32; step++)
        {
            uint8_t expected =
                (reference & 1) ? 0 : 15;

            for (int cycle = 0;
                cycle < periods[i];
                cycle++)
            {
                if (apu.getNoiseOutput() != expected)
                    correctPeriods = false;

                apu.clock();
            }

            uint16_t feedback =
                (reference ^ (reference >> 1)) & 1;

            reference = static_cast<uint16_t>(
                (reference >> 1) | (feedback << 14)
                );
        }
    }

    check(
        correctPeriods,
        "All 16 noise timer periods correct"
    );

    // Test 8: Constant volume.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x37, 0);

    check(
        peakOutput(apu) == 7,
        "Constant volume produces correct amplitude"
    );

    // Test 9: Length expiration.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x1F, 0, false, 3);

    advance(apu, 29830);

    check(
        (apu.cpuRead(0x4015) & 0x08) == 0 &&
        peakOutput(apu) == 0,
        "Length expiration silences noise"
    );

    // Test 10: Length halt.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x3F, 0, false, 3);

    advance(apu, 100000);

    check(
        (apu.cpuRead(0x4015) & 0x08) != 0 &&
        peakOutput(apu) == 15,
        "Length halt prevents expiration"
    );

    // Test 11: Envelope starts at maximum.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x00, 0, false, 1);

    advance(apu, 7457);

    check(
        peakOutput(apu) == 15,
        "Envelope starts at maximum volume"
    );

    // Test 12: Envelope decay.
    advance(apu, 7457);

    check(
        peakOutput(apu) == 14,
        "Envelope volume decreases"
    );

    // Test 13: Envelope reaches zero.
    advance(apu, 120000);

    check(
        peakOutput(apu) == 0 &&
        (apu.cpuRead(0x4015) & 0x08) != 0,
        "Envelope reaches zero"
    );

    // Test 14: Envelope restart.
    apu.cpuWrite(0x400F, 0x08);

    advance(apu, 7458);

    check(
        peakOutput(apu) == 15,
        "Register write restarts envelope"
    );

    // Test 15: Envelope looping.
    apu.reset();
    apu.cpuWrite(0x4015, 0x08);

    configureNoise(apu, 0x20, 0);

    // Quarter-frame event number 17.
    advance(apu, 4 * 29830 + 7457);

    check(
        peakOutput(apu) == 15,
        "Envelope loops to maximum volume"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "APU NOISE TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}