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

void configureTriangle(
    APU& apu,
    uint8_t control,
    uint16_t period,
    uint8_t lengthIndex = 0)
{
    apu.cpuWrite(0x4008, control);

    apu.cpuWrite(
        0x400A,
        static_cast<uint8_t>(period & 0xFF)
    );

    apu.cpuWrite(
        0x400B,
        static_cast<uint8_t>(
            (lengthIndex << 3) |
            ((period >> 8) & 0x07)
            )
    );
}

bool waveformChanges(APU& apu, int cycles)
{
    uint8_t initial = apu.getTriangleOutput();
    bool changed = false;

    for (int i = 0; i < cycles; i++)
    {
        apu.clock();

        if (apu.getTriangleOutput() != initial)
            changed = true;
    }

    return changed;
}

int measurePeriod(APU& apu)
{
    int firstEdge = -1;
    uint8_t previous = apu.getTriangleOutput();

    for (int i = 1; i <= 100000; i++)
    {
        apu.clock();

        uint8_t current = apu.getTriangleOutput();

        if (previous == 14 && current == 15)
        {
            if (firstEdge >= 0)
                return i - firstEdge;

            firstEdge = i;
        }

        previous = current;
    }

    return -1;
}

int main()
{
    APU apu;

    // Test 1: Reset.
    apu.reset();

    check(
        !waveformChanges(apu, 1000) &&
        apu.cpuRead(0x4015) == 0,
        "Reset leaves waveform stationary"
    );

    // Test 2: Enable and load length.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0xFF, 15);

    check(
        (apu.cpuRead(0x4015) & 0x04) != 0,
        "Triangle length counter loads"
    );

    // Test 3: Disable channel.
    apu.cpuWrite(0x4015, 0x00);

    check(
        (apu.cpuRead(0x4015) & 0x04) == 0,
        "Disabling clears length counter"
    );

    // Test 4: Write while disabled.
    configureTriangle(apu, 0xFF, 15);

    check(
        (apu.cpuRead(0x4015) & 0x04) == 0,
        "Disabled channel cannot load length"
    );

    // Test 5: Waveform sequence.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0xFF, 15);

    advance(apu, 7457);

    const uint8_t expected[32] =
    {
        15, 14, 13, 12, 11, 10, 9, 8,
        7, 6, 5, 4, 3, 2, 1, 0,
        0, 1, 2, 3, 4, 5, 6, 7,
        8, 9, 10, 11, 12, 13, 14, 15
    };

    bool correctSequence = true;

    for (int i = 0; i < 32; i++)
    {
        if (apu.getTriangleOutput() != expected[i])
            correctSequence = false;

        advance(apu, 16);
    }

    check(
        correctSequence,
        "Correct 32-step triangle waveform"
    );

    // Test 6: Frequency.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0xFF, 100);

    advance(apu, 7457);

    check(
        measurePeriod(apu) == 32 * 101,
        "Correct triangle frequency period"
    );

    // Test 7: Length expiration.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0x7F, 15, 3);

    advance(apu, 29830);

    check(
        (apu.cpuRead(0x4015) & 0x04) == 0 &&
        !waveformChanges(apu, 1000),
        "Length expiration stops waveform"
    );

    // Test 8: Length halt.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0xFF, 15, 3);

    advance(apu, 100000);

    check(
        (apu.cpuRead(0x4015) & 0x04) != 0,
        "Length halt prevents expiration"
    );

    // Test 9: Linear counter expiration.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0x01, 15, 1);

    advance(apu, 7457);

    bool initiallyActive =
        waveformChanges(apu, 1000);

    advance(apu, 7457);

    check(
        initiallyActive &&
        !waveformChanges(apu, 1000) &&
        (apu.cpuRead(0x4015) & 0x04) != 0,
        "Linear expiration stops waveform"
    );

    // Test 10: Linear counter reload.
    apu.cpuWrite(0x400B, 0x08);

    advance(apu, 7457);

    check(
        waveformChanges(apu, 1000),
        "Linear reload resumes waveform"
    );

    // Test 11: Continuous reload.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0x81, 15);

    advance(apu, 100000);

    check(
        waveformChanges(apu, 1000),
        "Control flag enables continuous reload"
    );

    // Test 12: Amplitude retention.
    apu.reset();
    apu.cpuWrite(0x4015, 0x04);

    configureTriangle(apu, 0xFF, 15);

    advance(apu, 7557);

    uint8_t lastAmplitude =
        apu.getTriangleOutput();

    apu.cpuWrite(0x4015, 0x00);

    check(
        lastAmplitude > 0 &&
        !waveformChanges(apu, 10000) &&
        apu.getTriangleOutput() == lastAmplitude,
        "Stopped triangle retains amplitude"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "APU TRIANGLE TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}