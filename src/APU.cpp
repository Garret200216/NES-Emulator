#include "APU.hpp"
#include "APU.hpp"
#include "Bus.hpp"
#include <numbers>

void APU::reset()
{
    registers.fill(0);

    channelEnable = 0;
    totalCycles = 0;

    pulse1 = PulseChannel{};
    pulse2 = PulseChannel{};
    frameCounter = 0;
    fiveStepMode = false;
    triangle = TriangleChannel{};
    noise = NoiseChannel{};
    dmc = DMCChannel{};
    dmcStallCycles = 0;
    frameIRQInhibit = false;

    frameIRQPending = false;

    frameResetDelay = 0;

    pendingFiveStepMode = false;

    sampleAccumulator = 0;

    generatedSamples = 0;

    sampleSum = 0.0;

    sampleCycleCount = 0;

    audioBuffer.clear();

    audioBuffer.reserve(1024);

    highPass90.configure(AUDIO_SAMPLE_RATE, 90.0);
    highPass440.configure(AUDIO_SAMPLE_RATE, 440.0);
    lowPass14000.configure(AUDIO_SAMPLE_RATE, 14000.0);

    highPass90.reset();
    highPass440.reset();
    lowPass14000.reset();
}

void APU::cpuWrite(uint16_t address, uint8_t data)
{
    if (address >= 0x4000 && address <= 0x4013)
    {
        registers[address - 0x4000] = data;

        if (address <= 0x4003)
        {
            writePulseRegister(
                pulse1,
                static_cast<uint8_t>(address - 0x4000),
                data
            );
        }
        else if (address <= 0x4007)
        {
            writePulseRegister(
                pulse2,
                static_cast<uint8_t>(address - 0x4004),
                data
            );
        }
        else if (address <= 0x400B)
        {
            writeTriangleRegister(
                static_cast<uint8_t>(address - 0x4008),
                data
            );
        }
        else if (address <= 0x400F)
        {
            writeNoiseRegister(
                static_cast<uint8_t>(address - 0x400C),
                data
            );
        }
        else if (address <= 0x4013)
        {
            writeDMCRegister(
                static_cast<uint8_t>(address - 0x4010),
                data
            );
        }
    }
    else if (address == 0x4015)
    {
        dmc.enabled = (data & 0x10) != 0;

        if (!dmc.enabled)
        {
            dmc.bytesRemaining = 0;
        }
        else if (dmc.bytesRemaining == 0)
        {
            restartDMCSample();
        }

        dmc.irqPending = false;
        noise.enabled = (data & 0x08) != 0;

        if (!noise.enabled)
        {
            noise.lengthCounter = 0;
        }
        channelEnable = data & 0x1F;

        registers[0x15] = data;

        pulse1.enabled = (data & 0x01) != 0;
        pulse2.enabled = (data & 0x02) != 0;
        triangle.enabled = (data & 0x04) != 0;

        if (!triangle.enabled)
        {
            triangle.lengthCounter = 0;
        }

        if (!pulse1.enabled)
            pulse1.lengthCounter = 0;

        if (!pulse2.enabled)
            pulse2.lengthCounter = 0;
    }
    else if (address == 0x4017)
    {
        registers[0x17] = data;

        // Store the requested sequencer mode.
        pendingFiveStepMode = (data & 0x80) != 0;

        // Interrupt inhibition takes effect immediately.
        frameIRQInhibit = (data & 0x40) != 0;

        if (frameIRQInhibit)
        {
            frameIRQPending = false;
        }

        // Schedule the frame counter reset.
        frameResetDelay =
            (totalCycles & 1) == 0 ? 3 : 4;
    }
}

uint8_t APU::cpuRead(uint16_t address)
{
    if (address == 0x4015)
    {
        uint8_t status = 0;

        if (pulse1.lengthCounter > 0)
            status |= 0x01;

        if (pulse2.lengthCounter > 0)
            status |= 0x02;

        if (triangle.lengthCounter > 0)
            status |= 0x04;

        if (noise.lengthCounter > 0)
            status |= 0x08;

        if (dmc.bytesRemaining > 0)
            status |= 0x10;

        if (frameIRQPending)
            status |= 0x40;

        if (dmc.irqPending)
            status |= 0x80;

        // Reading the status register clears frame IRQ.
        frameIRQPending = false;

        return status;
    }

    return 0;
}

void APU::clock()
{
    totalCycles++;

    if ((totalCycles & 1) == 0)
    {
        clockPulseTimer(pulse1);
        clockPulseTimer(pulse2);
    }

    clockTriangleTimer();
    clockNoiseTimer();

    clockDMCReader();
    clockDMCTimer();

    clockFrameCounter();
    clockAudioSample();
}

void APU::writePulseRegister(
    PulseChannel& pulse,
    uint8_t reg,
    uint8_t data)
{
    switch (reg)
    {
    case 0:
        // Duty cycle and volume envelope.
        pulse.duty = (data >> 6) & 0x03;
        pulse.lengthHalt = (data & 0x20) != 0;
        pulse.constantVolume = (data & 0x10) != 0;
        pulse.volume = data & 0x0F;
        break;

    case 1:
        // Frequency sweep.
        pulse.sweepEnabled = (data & 0x80) != 0;
        pulse.sweepPeriod = (data >> 4) & 0x07;
        pulse.sweepNegate = (data & 0x08) != 0;
        pulse.sweepShift = data & 0x07;
        pulse.sweepReload = true;
        break;

    case 2:
        // Lower 8 bits of the timer period.
        pulse.timerPeriod =
            (pulse.timerPeriod & 0x0700) | data;
        break;

    case 3:
        // Upper 3 bits of the timer period.
        pulse.timerPeriod =
            (pulse.timerPeriod & 0x00FF) |
            ((data & 0x07) << 8);

        // Load the length counter if enabled.
        if (pulse.enabled)
        {
            pulse.lengthCounter =
                LENGTH_TABLE[data >> 3];
        }

        pulse.sequencePosition = 0;
        pulse.envelopeStart = true;
        break;
    }
}

void APU::clockPulseTimer(PulseChannel& pulse)
{
    if (pulse.timerCounter == 0)
    {
        pulse.timerCounter = pulse.timerPeriod;

        pulse.sequencePosition =
            (pulse.sequencePosition + 1) & 0x07;
    }
    else
    {
        pulse.timerCounter--;
    }
}

uint8_t APU::pulseOutput(
    const PulseChannel& pulse,
    bool firstChannel) const
{
    if (!pulse.enabled)
        return 0;

    if (pulse.lengthCounter == 0)
        return 0;

    if (sweepMuted(pulse, firstChannel))
        return 0;

    if (DUTY_TABLE[pulse.duty]
        [pulse.sequencePosition] == 0)
        return 0;

    return pulse.constantVolume
        ? pulse.volume
        : pulse.envelopeDecay;
}

uint8_t APU::getPulse1Output() const
{
    return pulseOutput(pulse1, true);
}

uint8_t APU::getPulse2Output() const
{
    return pulseOutput(pulse2, false);
}

void APU::clockPulseLength(PulseChannel& pulse)
{
    if (!pulse.lengthHalt &&
        pulse.lengthCounter > 0)
    {
        pulse.lengthCounter--;
    }
}

void APU::clockQuarterFrame()
{
    clockPulseEnvelope(pulse1);
    clockPulseEnvelope(pulse2);

    clockTriangleLinear();

    clockNoiseEnvelope();
}

void APU::clockHalfFrame()
{
    clockPulseLength(pulse1);
    clockPulseLength(pulse2);

    clockTriangleLength();
    clockNoiseLength();

    clockPulseSweep(pulse1, true);
    clockPulseSweep(pulse2, false);
}

void APU::clockFrameCounter()
{
    // Process a pending frame counter reset.
    if (frameResetDelay > 0)
    {
        frameResetDelay--;

        if (frameResetDelay == 0)
        {
            frameCounter = 0;

            fiveStepMode = pendingFiveStepMode;

            // Five-step mode clocks both counters
            // when the reset takes effect.
            if (fiveStepMode)
            {
                clockQuarterFrame();
                clockHalfFrame();
            }

            return;
        }
    }

    frameCounter++;

    if (!fiveStepMode)
    {
        switch (frameCounter)
        {
        case 7457:
        case 22371:
            clockQuarterFrame();
            break;

        case 14913:
        case 29829:
            clockQuarterFrame();
            clockHalfFrame();
            break;
        }

        // Generate frame interrupts.
        if (frameCounter >= 29828 &&
            frameCounter <= 29830)
        {
            if (!frameIRQInhibit)
            {
                frameIRQPending = true;
            }
        }

        // Restart the four-step sequence.
        if (frameCounter >= 29830)
        {
            frameCounter = 0;
        }
    }
    else
    {
        switch (frameCounter)
        {
        case 7457:
        case 22371:
            clockQuarterFrame();
            break;

        case 14913:
        case 37281:
            clockQuarterFrame();
            clockHalfFrame();
            break;
        }

        // Restart the five-step sequence.
        if (frameCounter >= 37282)
        {
            frameCounter = 0;
        }
    }
}

void APU::clockPulseEnvelope(PulseChannel& pulse)
{
    if (pulse.envelopeStart)
    {
        pulse.envelopeStart = false;

        pulse.envelopeDecay = 15;
        pulse.envelopeDivider = pulse.volume;
    }
    else
    {
        if (pulse.envelopeDivider > 0)
        {
            pulse.envelopeDivider--;
        }
        else
        {
            pulse.envelopeDivider = pulse.volume;

            if (pulse.envelopeDecay > 0)
            {
                pulse.envelopeDecay--;
            }
            else if (pulse.lengthHalt)
            {
                pulse.envelopeDecay = 15;
            }
        }
    }
}

int APU::sweepTarget(
    const PulseChannel& pulse,
    bool firstChannel) const
{
    int change =
        pulse.timerPeriod >> pulse.sweepShift;

    if (pulse.sweepNegate)
    {
        return static_cast<int>(pulse.timerPeriod)
            - change
            - (firstChannel ? 1 : 0);
    }

    return pulse.timerPeriod + change;
}

bool APU::sweepMuted(
    const PulseChannel& pulse,
    bool firstChannel) const
{
    return pulse.timerPeriod < 8 ||
        sweepTarget(pulse, firstChannel) > 0x07FF;
}

void APU::clockPulseSweep(
    PulseChannel& pulse,
    bool firstChannel)
{
    if (pulse.sweepDivider == 0 &&
        pulse.sweepEnabled &&
        pulse.sweepShift > 0 &&
        !sweepMuted(pulse, firstChannel))
    {
        pulse.timerPeriod =
            static_cast<uint16_t>(
                sweepTarget(pulse, firstChannel)
                );
    }

    if (pulse.sweepDivider == 0 ||
        pulse.sweepReload)
    {
        pulse.sweepDivider = pulse.sweepPeriod;
        pulse.sweepReload = false;
    }
    else
    {
        pulse.sweepDivider--;
    }
}

void APU::writeTriangleRegister(
    uint8_t reg,
    uint8_t data)
{
    switch (reg)
    {
    case 0:
        triangle.controlFlag = (data & 0x80) != 0;
        triangle.linearReloadValue = data & 0x7F;
        break;

    case 1:
        // Unused register ($4009).
        break;

    case 2:
        triangle.timerPeriod =
            (triangle.timerPeriod & 0x0700) | data;
        break;

    case 3:
        triangle.timerPeriod =
            (triangle.timerPeriod & 0x00FF) |
            ((data & 0x07) << 8);

        if (triangle.enabled)
        {
            triangle.lengthCounter =
                LENGTH_TABLE[data >> 3];
        }

        triangle.linearReloadFlag = true;
        break;
    }
}

void APU::clockTriangleTimer()
{
    if (triangle.timerCounter == 0)
    {
        triangle.timerCounter =
            triangle.timerPeriod;

        if (triangle.lengthCounter > 0 &&
            triangle.linearCounter > 0)
        {
            triangle.sequencePosition =
                (triangle.sequencePosition + 1)
                & 0x1F;
        }
    }
    else
    {
        triangle.timerCounter--;
    }
}

uint8_t APU::getTriangleOutput() const
{
    return TRIANGLE_TABLE[
        triangle.sequencePosition
    ];
}

void APU::clockTriangleLength()
{
    if (!triangle.controlFlag &&
        triangle.lengthCounter > 0)
    {
        triangle.lengthCounter--;
    }
}

void APU::clockTriangleLinear()
{
    if (triangle.linearReloadFlag)
    {
        triangle.linearCounter =
            triangle.linearReloadValue;
    }
    else if (triangle.linearCounter > 0)
    {
        triangle.linearCounter--;
    }

    if (!triangle.controlFlag)
    {
        triangle.linearReloadFlag = false;
    }
}

void APU::writeNoiseRegister(
    uint8_t reg,
    uint8_t data)
{
    switch (reg)
    {
    case 0:
        noise.lengthHalt = (data & 0x20) != 0;
        noise.constantVolume = (data & 0x10) != 0;
        noise.volume = data & 0x0F;
        break;

    case 1:
        // Unused register ($400D).
        break;

    case 2:
        noise.mode = (data & 0x80) != 0;

        noise.timerPeriod =
            NOISE_PERIOD_TABLE[data & 0x0F];
        break;

    case 3:
        if (noise.enabled)
        {
            noise.lengthCounter =
                LENGTH_TABLE[data >> 3];
        }

        noise.envelopeStart = true;
        break;
    }
}

void APU::clockNoiseTimer()
{
    if (noise.timerCounter == 0)
    {
        noise.timerCounter =
            noise.timerPeriod - 1;

        uint8_t bit0 =
            noise.shiftRegister & 0x01;

        uint8_t tapBit =
            (noise.shiftRegister >>
                (noise.mode ? 6 : 1)) & 0x01;

        uint8_t feedback = bit0 ^ tapBit;

        noise.shiftRegister >>= 1;

        noise.shiftRegister |=
            static_cast<uint16_t>(feedback << 14);
    }
    else
    {
        noise.timerCounter--;
    }
}

uint8_t APU::getNoiseOutput() const
{
    if (!noise.enabled)
        return 0;

    if (noise.lengthCounter == 0)
        return 0;

    if (noise.shiftRegister & 0x01)
        return 0;

    return noise.constantVolume
        ? noise.volume
        : noise.envelopeDecay;
}

void APU::clockNoiseLength()
{
    if (!noise.lengthHalt &&
        noise.lengthCounter > 0)
    {
        noise.lengthCounter--;
    }
}

void APU::clockNoiseEnvelope()
{
    if (noise.envelopeStart)
    {
        noise.envelopeStart = false;

        noise.envelopeDecay = 15;
        noise.envelopeDivider = noise.volume;
    }
    else
    {
        if (noise.envelopeDivider > 0)
        {
            noise.envelopeDivider--;
        }
        else
        {
            noise.envelopeDivider = noise.volume;

            if (noise.envelopeDecay > 0)
            {
                noise.envelopeDecay--;
            }
            else if (noise.lengthHalt)
            {
                noise.envelopeDecay = 15;
            }
        }
    }
}

void APU::writeDMCRegister(
    uint8_t reg,
    uint8_t data)
{
    switch (reg)
    {
    case 0:
        dmc.irqEnabled = (data & 0x80) != 0;
        dmc.loop = (data & 0x40) != 0;

        dmc.timerPeriod =
            DMC_PERIOD_TABLE[data & 0x0F];

        if (!dmc.irqEnabled)
        {
            dmc.irqPending = false;
        }
        break;

    case 1:
        dmc.outputLevel = data & 0x7F;
        break;

    case 2:
        dmc.sampleAddress =
            static_cast<uint16_t>(
                0xC000 + (data << 6)
                );
        break;

    case 3:
        dmc.sampleLength =
            static_cast<uint16_t>(
                (data << 4) + 1
                );
        break;
    }
}

void APU::restartDMCSample()
{
    dmc.currentAddress = dmc.sampleAddress;
    dmc.bytesRemaining = dmc.sampleLength;
}

uint8_t APU::getDMCOutput() const
{
    return dmc.outputLevel;
}

void APU::connectBus(Bus& b)
{
    bus = &b;
}

void APU::clockDMCReader()
{
    if (bus == nullptr)
        return;

    if (!dmc.sampleBufferEmpty)
        return;

    if (dmc.bytesRemaining == 0)
        return;

    // Fetch the next sample byte.
    dmc.sampleBuffer =
        bus->cpuRead(dmc.currentAddress);

    dmc.sampleBufferEmpty = false;

    dmcStallCycles += 4;

    // Advance the memory address.
    if (dmc.currentAddress == 0xFFFF)
    {
        dmc.currentAddress = 0x8000;
    }
    else
    {
        dmc.currentAddress++;
    }

    dmc.bytesRemaining--;

    // Handle the end of the sample.
    if (dmc.bytesRemaining == 0)
    {
        if (dmc.loop)
        {
            restartDMCSample();
        }
        else if (dmc.irqEnabled)
        {
            dmc.irqPending = true;
        }
    }
}

void APU::reloadDMCShiftRegister()
{
    dmc.bitsRemaining = 8;

    if (dmc.sampleBufferEmpty)
    {
        dmc.silence = true;
    }
    else
    {
        dmc.silence = false;

        dmc.shiftRegister = dmc.sampleBuffer;

        dmc.sampleBufferEmpty = true;
    }
}

void APU::clockDMCOutput()
{
    if (!dmc.silence)
    {
        if (dmc.shiftRegister & 0x01)
        {
            if (dmc.outputLevel <= 125)
            {
                dmc.outputLevel += 2;
            }
        }
        else
        {
            if (dmc.outputLevel >= 2)
            {
                dmc.outputLevel -= 2;
            }
        }
    }

    dmc.shiftRegister >>= 1;

    dmc.bitsRemaining--;

    if (dmc.bitsRemaining == 0)
    {
        reloadDMCShiftRegister();
    }
}

void APU::clockDMCTimer()
{
    if (dmc.timerCounter == 0)
    {
        dmc.timerCounter = dmc.timerPeriod - 1;

        clockDMCOutput();
    }
    else
    {
        dmc.timerCounter--;
    }
}

uint32_t APU::consumeDMCStallCycles()
{
    uint32_t cycles = dmcStallCycles;

    dmcStallCycles = 0;

    return cycles;
}

bool APU::isDMCIRQPending() const
{
    return dmc.irqPending;
}

bool APU::isFrameIRQPending() const
{
    return frameIRQPending;
}

bool APU::isIRQPending() const
{
    return frameIRQPending || dmc.irqPending;
}

float APU::getMixedOutput() const
{
    const double p1 = getPulse1Output();
    const double p2 = getPulse2Output();

    const double t = getTriangleOutput();
    const double n = getNoiseOutput();
    const double d = getDMCOutput();

    double pulseOutput = 0.0;
    double tndOutput = 0.0;

    // Mix the two pulse channels.
    const double pulseSum = p1 + p2;

    if (pulseSum > 0.0)
    {
        pulseOutput =
            95.88 / (8128.0 / pulseSum + 100.0);
    }

    // Mix triangle, noise and DMC.
    const double tndSum =
        t / 8227.0 +
        n / 12241.0 +
        d / 22638.0;

    if (tndSum > 0.0)
    {
        tndOutput =
            159.79 / (1.0 / tndSum + 100.0);
    }

    return static_cast<float>(
        pulseOutput + tndOutput
        );
}

void APU::clockAudioSample()
{
    sampleSum += getMixedOutput();

    sampleCycleCount++;

    sampleAccumulator += AUDIO_SAMPLE_RATE;

    if (sampleAccumulator >= CPU_CLOCK_RATE)
    {
        sampleAccumulator -= CPU_CLOCK_RATE;

        // Average the waveform.
        float sample = static_cast<float>(
            sampleSum / sampleCycleCount
            );

        // Apply analog output filtering.
        sample = filterSample(sample);

        // Store the filtered sample.
        audioBuffer.push_back(sample);

        generatedSamples++;

        sampleSum = 0.0;

        sampleCycleCount = 0;
    }
}

uint64_t APU::getGeneratedSampleCount() const
{
    return generatedSamples;
}

const std::vector<float>& APU::getAudioBuffer() const
{
    return audioBuffer;
}

void APU::clearAudioBuffer()
{
    audioBuffer.clear();
}

void APU::HighPassFilter::configure(
    double sampleRate, double cutoff)
{
    const double dt = 1.0 / sampleRate;

    const double rc =
        1.0 / (2.0 * std::numbers::pi * cutoff);

    alpha = rc / (rc + dt);
}

void APU::HighPassFilter::reset()
{
    previousInput = 0.0;
    previousOutput = 0.0;
}

double APU::HighPassFilter::process(double input)
{
    const double output = alpha *
        (previousOutput + input - previousInput);

    previousInput = input;
    previousOutput = output;

    return output;
}

void APU::LowPassFilter::configure(
    double sampleRate, double cutoff)
{
    const double dt = 1.0 / sampleRate;

    const double rc =
        1.0 / (2.0 * std::numbers::pi * cutoff);

    alpha = dt / (rc + dt);
}

void APU::LowPassFilter::reset()
{
    previousOutput = 0.0;
}

double APU::LowPassFilter::process(double input)
{
    previousOutput += alpha *
        (input - previousOutput);

    return previousOutput;
}

float APU::filterSample(float sample)
{
    double output = sample;

    output = highPass90.process(output);

    output = highPass440.process(output);

    output = lowPass14000.process(output);

    return static_cast<float>(output);
}