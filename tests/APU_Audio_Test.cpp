#include <iostream>
#include <cmath>
#include <algorithm>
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

void advance(APU& apu, uint64_t cycles)
{
    for (uint64_t i = 0; i < cycles; i++)
    {
        apu.clock();
    }
}

bool near(double a, double b, double tolerance = 0.000001)
{
    return std::abs(a - b) < tolerance;
}

double referenceMixer(
    double p1,
    double p2,
    double t,
    double n,
    double d)
{
    double pulse = p1 + p2;

    double tnd =
        t / 8227.0 +
        n / 12241.0 +
        d / 22638.0;

    double pulseOutput = pulse > 0.0
        ? 95.88 / (8128.0 / pulse + 100.0)
        : 0.0;

    double tndOutput = tnd > 0.0
        ? 159.79 / (1.0 / tnd + 100.0)
        : 0.0;

    return pulseOutput + tndOutput;
}

int main()
{
    APU apu;
    apu.reset();

    // Test 1: Reset sample count.
    check(
        apu.getGeneratedSampleCount() == 0,
        "Reset clears sample count"
    );

    // Test 2: Reset buffer.
    check(
        apu.getAudioBuffer().empty(),
        "Reset clears audio buffer"
    );

    // Test 3: Initial mixer output.
    // The triangle DAC may retain a nonzero value.
    check(
        near(
            apu.getMixedOutput(),
            referenceMixer(
                apu.getPulse1Output(),
                apu.getPulse2Output(),
                apu.getTriangleOutput(),
                apu.getNoiseOutput(),
                apu.getDMCOutput()
            )
        ),
        "Initial mixer output is correct"
    );

    // Test 4: DMC contribution.
    apu.cpuWrite(0x4011, 64);

    check(
        near(
            apu.getMixedOutput(),
            referenceMixer(
                0, 0,
                apu.getTriangleOutput(),
                0, 64
            )
        ),
        "DMC mixer contribution"
    );

    // Test 5: Mixer output increases with DMC.
    float previousOutput = apu.getMixedOutput();

    apu.cpuWrite(0x4011, 127);

    check(
        apu.getMixedOutput() > previousOutput,
        "Increasing DMC increases mixed output"
    );

    // Test 6: Nonlinear mixer response.
    apu.cpuWrite(0x4011, 0);
    float output0 = apu.getMixedOutput();

    apu.cpuWrite(0x4011, 32);
    float output32 = apu.getMixedOutput();

    apu.cpuWrite(0x4011, 64);
    float output64 = apu.getMixedOutput();

    check(
        (output32 - output0) >
        (output64 - output32),
        "Mixer response is nonlinear"
    );

    // Test 7: First sample timing.
    apu.reset();

    advance(apu, 37);

    check(
        apu.getGeneratedSampleCount() == 0,
        "No sample before cycle 38"
    );

    // Test 8: First sample generated.
    apu.clock();

    check(
        apu.getGeneratedSampleCount() == 1,
        "First sample generated at cycle 38"
    );

    // Test 9: Sample stored in buffer.
    check(
        apu.getAudioBuffer().size() == 1,
        "Generated sample stored in buffer"
    );

    // Test 10: Second sample timing.
    advance(apu, 36);

    check(
        apu.getGeneratedSampleCount() == 1,
        "No premature second sample"
    );

    // Test 11: Second sample generated.
    apu.clock();

    check(
        apu.getGeneratedSampleCount() == 2,
        "Second sample generated at cycle 75"
    );

    // Test 12: Buffer clearing.
    apu.clearAudioBuffer();

    check(
        apu.getAudioBuffer().empty(),
        "Audio buffer can be cleared"
    );

    // Test 13: Clearing preserves sample count.
    check(
        apu.getGeneratedSampleCount() == 2,
        "Buffer clearing preserves sample count"
    );

    // Test 14: Clearing preserves timing remainder.
    advance(apu, 37);

    check(
        apu.getGeneratedSampleCount() == 3 &&
        apu.getAudioBuffer().size() == 1,
        "Buffer clearing preserves sample timing"
    );

    // Test 15: Exactly one second of audio.
    apu.reset();

    advance(apu, 1789773);

    check(
        apu.getGeneratedSampleCount() == 48000,
        "One second generates exactly 48000 samples"
    );

    // Test 16: Buffer size matches sample count.
    check(
        apu.getAudioBuffer().size() == 48000,
        "Buffer contains all generated samples"
    );

    // Test 17: Long-term timing.
    apu.reset();

    constexpr uint64_t cycles = 12345678;

    advance(apu, cycles);

    uint64_t expectedSamples =
        cycles * 48000ULL / 1789773ULL;

    check(
        apu.getGeneratedSampleCount() ==
        expectedSamples,
        "Long-term sample timing has no drift"
    );

    // Test 18: DC offset removal.
    apu.reset();

    apu.cpuWrite(0x4011, 64);

    advance(apu, 1789773);

    check(
        std::abs(apu.getAudioBuffer().back())
        < 0.00001f,
        "High-pass filters remove constant DC offset"
    );

    // Test 19: Filters respond to amplitude changes.
    apu.clearAudioBuffer();

    apu.cpuWrite(0x4011, 127);

    advance(apu, 38);

    check(
        apu.getAudioBuffer().front() > 0.0f,
        "Increasing amplitude produces positive output"
    );

    // Test 20: Negative waveform output.
    advance(apu, 1789773);

    apu.clearAudioBuffer();

    apu.cpuWrite(0x4011, 0);

    advance(apu, 38);

    check(
        apu.getAudioBuffer().front() < 0.0f,
        "Decreasing amplitude produces negative output"
    );

    // Test 21: Sample averaging and filter response.
    apu.reset();

    double sum = 0.0;

    for (int i = 0; i < 38; i++)
    {
        apu.cpuWrite(0x4011, i < 19 ? 0 : 127);

        apu.clock();

        sum += apu.getMixedOutput();
    }

    constexpr double pi = 3.141592653589793;
    const double dt = 1.0 / 48000.0;

    const double rc90 = 1.0 / (2.0 * pi * 90.0);
    const double rc440 = 1.0 / (2.0 * pi * 440.0);
    const double rc14000 = 1.0 / (2.0 * pi * 14000.0);

    const double hp90 = rc90 / (rc90 + dt);
    const double hp440 = rc440 / (rc440 + dt);
    const double lp14000 = dt / (rc14000 + dt);

    double expectedFirstSample =
        (sum / 38.0) * hp90 * hp440 * lp14000;

    check(
        near(
            apu.getAudioBuffer().front(),
            expectedFirstSample
        ),
        "Sample averaging and filter chain are correct"
    );

    // Test 22: Configure all five audio channels.
    apu.reset();

    apu.cpuWrite(0x4015, 0x0F);

    // Pulse 1.
    apu.cpuWrite(0x4000, 0xBF);
    apu.cpuWrite(0x4002, 0x80);
    apu.cpuWrite(0x4003, 0x08);

    // Pulse 2.
    apu.cpuWrite(0x4004, 0x7F);
    apu.cpuWrite(0x4006, 0x60);
    apu.cpuWrite(0x4007, 0x08);

    // Triangle.
    apu.cpuWrite(0x4008, 0xFF);
    apu.cpuWrite(0x400A, 0x40);
    apu.cpuWrite(0x400B, 0x08);

    // Noise.
    apu.cpuWrite(0x400C, 0x3F);
    apu.cpuWrite(0x400E, 0x04);
    apu.cpuWrite(0x400F, 0x08);

    // DMC direct DAC output.
    apu.cpuWrite(0x4011, 64);

    advance(apu, 100000);

    check(
        near(
            apu.getMixedOutput(),
            referenceMixer(
                apu.getPulse1Output(),
                apu.getPulse2Output(),
                apu.getTriangleOutput(),
                apu.getNoiseOutput(),
                apu.getDMCOutput()
            )
        ),
        "All five channel outputs mix correctly"
    );

    // Test 23: No invalid floating-point samples.
    bool finite = true;

    for (float sample : apu.getAudioBuffer())
    {
        if (!std::isfinite(sample))
        {
            finite = false;
            break;
        }
    }

    check(
        finite,
        "All audio samples are finite"
    );

    // Test 24: Audio amplitude range.
    bool validRange = true;

    for (float sample : apu.getAudioBuffer())
    {
        if (sample < -1.0f || sample > 1.0f)
        {
            validRange = false;
            break;
        }
    }

    check(
        validRange,
        "Filtered samples remain within playback range"
    );

    // Test 25: Waveform contains actual variation.
    const auto& buffer = apu.getAudioBuffer();

    auto extremes = std::minmax_element(
        buffer.begin(),
        buffer.end()
    );

    check(
        (*extremes.second - *extremes.first) > 0.01f,
        "Active channels generate a varying waveform"
    );

    // Test 26: Reset clears filter history.
    apu.reset();

    advance(apu, 38);

    float firstSample = apu.getAudioBuffer().front();

    apu.cpuWrite(0x4011, 127);

    advance(apu, 10000);

    apu.reset();

    advance(apu, 38);

    check(
        near(
            apu.getAudioBuffer().front(),
            firstSample
        ),
        "Reset clears filter history"
    );

    // Test 27: Reset restores sampling phase.
    apu.reset();

    advance(apu, 20);

    apu.reset();

    advance(apu, 37);

    bool resetTiming =
        apu.getGeneratedSampleCount() == 0;

    apu.clock();

    check(
        resetTiming &&
        apu.getGeneratedSampleCount() == 1,
        "Reset restores sample timing phase"
    );

    std::cout << "\n--- Results ---\n";
    std::cout << "Passed: " << passed << "\n";
    std::cout << "Failed: " << failed << "\n";

    if (failed == 0)
    {
        std::cout << "APU AUDIO TEST PASSED\n";
    }

    return failed == 0 ? 0 : 1;
}