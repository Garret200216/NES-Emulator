#pragma once

#include <cstdint>
#include <array>
#include <vector>

class Bus;

class APU
{
public:
    void connectBus(Bus& b);

    void reset();

    void cpuWrite(uint16_t address, uint8_t data);

    uint8_t cpuRead(uint16_t address);

    void clock();

    uint64_t totalCycles = 0;

    uint8_t getPulse1Output() const;
    uint8_t getPulse2Output() const;
    uint8_t getTriangleOutput() const;
    uint8_t getNoiseOutput() const;
    uint8_t getDMCOutput() const;

    uint32_t consumeDMCStallCycles();

    bool isDMCIRQPending() const;
    bool isFrameIRQPending() const;
    bool isIRQPending() const;

    float getMixedOutput() const;
    uint64_t getGeneratedSampleCount() const;

    const std::vector<float>& getAudioBuffer() const;

    void clearAudioBuffer();

private:
    std::array<uint8_t, 0x18> registers{};

    uint8_t channelEnable = 0;

    struct PulseChannel
    {
        bool enabled = false;

        // Waveform sequencer
        uint8_t duty = 0;
        uint8_t sequencePosition = 0;

        // Frequency timer
        uint16_t timerPeriod = 0;
        uint16_t timerCounter = 0;

        // Volume envelope
        bool constantVolume = false;
        bool lengthHalt = false;
        uint8_t volume = 0;

        bool envelopeStart = false;
        uint8_t envelopeDivider = 0;
        uint8_t envelopeDecay = 0;

        // Length counter
        uint8_t lengthCounter = 0;

        // Frequency sweep
        bool sweepEnabled = false;
        bool sweepNegate = false;
        bool sweepReload = false;

        uint8_t sweepPeriod = 0;
        uint8_t sweepShift = 0;
        uint8_t sweepDivider = 0;
    };

    PulseChannel pulse1;
    PulseChannel pulse2;

    void writePulseRegister(
        PulseChannel& pulse,
        uint8_t reg,
        uint8_t data
    );

    void clockPulseTimer(PulseChannel& pulse);

    uint8_t pulseOutput(
        const PulseChannel& pulse,
        bool firstChannel
    ) const;

    inline static constexpr uint8_t DUTY_TABLE[4][8] =
    {
        { 0, 1, 0, 0, 0, 0, 0, 0 },
        { 0, 1, 1, 0, 0, 0, 0, 0 },
        { 0, 1, 1, 1, 1, 0, 0, 0 },
        { 1, 0, 0, 1, 1, 1, 1, 1 }
    };

    inline static constexpr uint8_t LENGTH_TABLE[32] =
    {
        10, 254, 20, 2, 40, 4, 80, 6,
        160, 8, 60, 10, 14, 12, 26, 14,
        12, 16, 24, 18, 48, 20, 96, 22,
        192, 24, 72, 26, 16, 28, 32, 30
    };

    uint32_t frameCounter = 0;

    uint8_t frameResetDelay = 0;

    bool pendingFiveStepMode = false;

    bool fiveStepMode = false;

    bool frameIRQInhibit = false;

    bool frameIRQPending = false;

    void clockFrameCounter();

    void clockQuarterFrame();

    void clockHalfFrame();

    void clockPulseLength(PulseChannel& pulse);

    void clockPulseEnvelope(PulseChannel& pulse);

    int sweepTarget(
        const PulseChannel& pulse,
        bool firstChannel
    ) const;

    bool sweepMuted(
        const PulseChannel& pulse,
        bool firstChannel
    ) const;

    void clockPulseSweep(
        PulseChannel& pulse,
        bool firstChannel
    );

    struct TriangleChannel
    {
        bool enabled = false;

        // Waveform sequencer
        uint8_t sequencePosition = 0;

        // Frequency timer
        uint16_t timerPeriod = 0;
        uint16_t timerCounter = 0;

        // Length counter
        uint8_t lengthCounter = 0;

        // Linear counter
        bool controlFlag = false;
        bool linearReloadFlag = false;

        uint8_t linearReloadValue = 0;
        uint8_t linearCounter = 0;
    };

    TriangleChannel triangle;

    inline static constexpr uint8_t TRIANGLE_TABLE[32] =
    {
        15, 14, 13, 12, 11, 10, 9, 8,
        7, 6, 5, 4, 3, 2, 1, 0,
        0, 1, 2, 3, 4, 5, 6, 7,
        8, 9, 10, 11, 12, 13, 14, 15
    };

    void writeTriangleRegister(
        uint8_t reg,
        uint8_t data
    );

    void clockTriangleTimer();

    void clockTriangleLength();

    void clockTriangleLinear();

    struct NoiseChannel
    {
        bool enabled = false;

        // Noise generator
        bool mode = false;
        uint16_t shiftRegister = 1;

        // Frequency timer
        uint16_t timerPeriod = 4;
        uint16_t timerCounter = 0;

        // Length counter
        bool lengthHalt = false;
        uint8_t lengthCounter = 0;

        // Volume envelope
        bool constantVolume = false;
        uint8_t volume = 0;

        bool envelopeStart = false;
        uint8_t envelopeDivider = 0;
        uint8_t envelopeDecay = 0;
    };

    NoiseChannel noise;

    inline static constexpr uint16_t NOISE_PERIOD_TABLE[16] =
    {
        4, 8, 16, 32,
        64, 96, 128, 160,
        202, 254, 380, 508,
        762, 1016, 2034, 4068
    };

    void writeNoiseRegister(
        uint8_t reg,
        uint8_t data
    );

    void clockNoiseTimer();

    void clockNoiseLength();

    void clockNoiseEnvelope();

    struct DMCChannel
    {
        bool enabled = false;

        // Configuration
        bool irqEnabled = false;
        bool loop = false;
        bool irqPending = false;

        // Frequency timer
        uint16_t timerPeriod = 428;
        uint16_t timerCounter = 0;

        // Output unit
        uint8_t outputLevel = 0;
        uint8_t shiftRegister = 0;
        uint8_t bitsRemaining = 8;
        bool silence = true;

        // Sample buffer
        uint8_t sampleBuffer = 0;
        bool sampleBufferEmpty = true;

        // Memory reader
        uint16_t sampleAddress = 0xC000;
        uint16_t sampleLength = 1;

        uint16_t currentAddress = 0xC000;
        uint16_t bytesRemaining = 0;
    };

    DMCChannel dmc;

    inline static constexpr uint16_t DMC_PERIOD_TABLE[16] =
    {
        428, 380, 340, 320,
        286, 254, 226, 214,
        190, 160, 142, 128,
        106, 84, 72, 54
    };

    void writeDMCRegister(uint8_t reg, uint8_t data);

    void restartDMCSample();

    Bus* bus = nullptr;

    void clockDMCReader();

    void reloadDMCShiftRegister();

    void clockDMCTimer();

    void clockDMCOutput();

    uint32_t dmcStallCycles = 0;

    inline static constexpr uint32_t CPU_CLOCK_RATE = 1789773;

    inline static constexpr uint32_t AUDIO_SAMPLE_RATE = 48000;

    uint32_t sampleAccumulator = 0;

    uint64_t generatedSamples = 0;

    void clockAudioSample();

    double sampleSum = 0.0;

    uint32_t sampleCycleCount = 0;

    std::vector<float> audioBuffer;

    struct HighPassFilter
    {
        double alpha = 0.0;

        double previousInput = 0.0;
        double previousOutput = 0.0;

        void configure(double sampleRate, double cutoff);
        void reset();
        double process(double input);
    };

    struct LowPassFilter
    {
        double alpha = 0.0;

        double previousOutput = 0.0;

        void configure(double sampleRate, double cutoff);
        void reset();
        double process(double input);
    };

    HighPassFilter highPass90;
    HighPassFilter highPass440;
    LowPassFilter lowPass14000;

    float filterSample(float sample);
};