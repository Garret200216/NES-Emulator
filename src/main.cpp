#include <iostream>
#include "Cartridge.hpp"
#include "Bus.hpp"
#include <iomanip>
#include "CPU.hpp"
#include "PPU.hpp"
#include <fstream>
#include <string>
#include "Display.hpp"
#include <SDL3/SDL_main.h>
#include <chrono>
#include <thread>
#include "APU.hpp"
#include "Audio.hpp"
#include "Mapper.hpp"

int main(int argc, char* argv[])
{
    std::cout << "NES Emulator v0.1\n\n";

    if (argc < 2)
    {
        std::cout << "Usage: NES.exe <ROM file>\n";
        return 1;
    }

    Cartridge cartridge;

    if (!cartridge.load(argv[1]))
    {
        return 1;
    }

    std::cout << "ROM loaded successfully!\n";

    std::cout << "Format: "
        << (cartridge.nes2 ? "NES 2.0" : "iNES")
        << "\n";

    std::cout << "Mapper: "
              << static_cast<int>(cartridge.mapperID)
              << "\n";

    std::cout << "PRG ROM: "
              << cartridge.prgROM.size() / 1024
              << " KB\n";

    std::cout << "CHR memory: "
              << cartridge.chrROM.size() / 1024
              << " KB\n";

    std::cout << "CHR type: "
              << (cartridge.chrRAM ? "RAM" : "ROM")
              << "\n";

    std::cout << "Mirroring: "
              << (cartridge.verticalMirroring
                  ? "Vertical" : "Horizontal")
              << "\n";

    Bus bus;
    bus.insertCartridge(cartridge);

    PPU ppu;

    ppu.insertCartridge(cartridge);
    bus.connectPPU(ppu);

    APU apu;
    apu.reset();

    bus.connectAPU(apu);
    apu.connectBus(bus);

    std::cout << "\n--- Bus Tests ---\n";

    // Test RAM.
    bus.cpuWrite(0x0000, 42);

    std::cout << "RAM: "
        << static_cast<int>(bus.cpuRead(0x0000))
        << "\n";

    // Test RAM mirroring.
    std::cout << "RAM mirror: "
        << static_cast<int>(bus.cpuRead(0x0800))
        << "\n";

    // Read the first byte of program ROM.
    std::cout << std::hex << std::uppercase;

    std::cout << "First PRG byte: $"
        << static_cast<int>(bus.cpuRead(0x8000))
        << "\n";

    // Read the CPU reset vector.
    uint16_t low = bus.cpuRead(0xFFFC);
    uint16_t high = bus.cpuRead(0xFFFD);

    uint16_t resetVector = (high << 8) | low;

    std::cout << "Reset vector: $"
        << resetVector
        << "\n";


    CPU cpu;
    cpu.connectBus(bus);
    cpu.reset();

    std::cout << "\n--- CPU Reset ---\n";

    std::cout << "A: $"
        << static_cast<int>(cpu.a) << "\n";

    std::cout << "X: $"
        << static_cast<int>(cpu.x) << "\n";

    std::cout << "Y: $"
        << static_cast<int>(cpu.y) << "\n";

    std::cout << "SP: $"
        << static_cast<int>(cpu.sp) << "\n";

    std::cout << "PC: $"
        << cpu.pc << "\n";

    std::cout << "Status: $"
        << static_cast<int>(cpu.status) << "\n";

    std::cout << "\n--- Emulator Execution ---\n";

    Display display;

    if (!display.initialize())
    {
        return 1;
    }

    Audio audio;

    if (!audio.initialize())
    {
        display.shutdown();

        return 1;
    }

    using Clock = std::chrono::steady_clock;

    constexpr double NES_FPS = 60.0988;

    const auto frameDuration =
        std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double>(1.0 / NES_FPS)
        );

    auto nextFrameTime = Clock::now();

    bool running = true;

    while (running)
    {
        if (!display.processEvents(bus.controller1))
        {
            break;
        }

        uint64_t previousCycles = cpu.totalCycles;

        // Execute one CPU instruction.
        if (!cpu.step())
        {
            running = false;
            break;
        }

        uint64_t elapsedCycles =
            cpu.totalCycles - previousCycles;

        // Advance the APU and PPU.
        for (uint64_t i = 0; i < elapsedCycles; i++)
        {
            apu.clock();

            ppu.clock();
            ppu.clock();
            ppu.clock();
        }

        // Handle OAM DMA CPU stall.
        if (bus.dmaPending)
        {
            bus.dmaPending = false;

            uint64_t dmaCycles =
                513 + (cpu.totalCycles & 1);

            cpu.totalCycles += dmaCycles;

            for (uint64_t i = 0; i < dmaCycles; i++)
            {
                apu.clock();

                ppu.clock();
                ppu.clock();
                ppu.clock();
            }
        }

        // Handle DMC DMA CPU stalls.
        uint32_t dmcCycles = 0;

        while ((dmcCycles =
            apu.consumeDMCStallCycles()) > 0)
        {
            cpu.totalCycles += dmcCycles;

            for (uint32_t i = 0; i < dmcCycles; i++)
            {
                apu.clock();

                ppu.clock();
                ppu.clock();
                ppu.clock();
            }
        }

        // Handle a PPU-generated interrupt.
        if (ppu.nmiPending)
        {
            ppu.nmiPending = false;

            previousCycles = cpu.totalCycles;

            cpu.nmi();

            elapsedCycles =
                cpu.totalCycles - previousCycles;

            for (uint64_t i = 0; i < elapsedCycles; i++)
            {
                apu.clock();

                ppu.clock();
                ppu.clock();
                ppu.clock();
            }
        }

        // Handle an APU-generated interrupt.
        else if (apu.isIRQPending())
        {
            previousCycles = cpu.totalCycles;

            cpu.irq();

            elapsedCycles =
                cpu.totalCycles - previousCycles;

            for (uint64_t i = 0; i < elapsedCycles; i++)
            {
                apu.clock();

                ppu.clock();
                ppu.clock();
                ppu.clock();
            }
        }

        // Handle DMC stalls generated during interrupts.
        while ((dmcCycles =
            apu.consumeDMCStallCycles()) > 0)
        {
            cpu.totalCycles += dmcCycles;

            for (uint32_t i = 0; i < dmcCycles; i++)
            {
                apu.clock();

                ppu.clock();
                ppu.clock();
                ppu.clock();
            }
        }

        // Render completed frame.
        if (ppu.frameComplete)
        {
            ppu.frameComplete = false;

            ppu.renderSprites();
            display.render(ppu);

            audio.submitSamples(apu.getAudioBuffer());

            apu.clearAudioBuffer();

            // Advance the target frame time.
            nextFrameTime += frameDuration;

            // Wait until the next frame is due.
            std::this_thread::sleep_until(nextFrameTime);

            // Prevent excessive catch-up.
            if (Clock::now() - nextFrameTime > frameDuration * 3)
            {
                nextFrameTime = Clock::now();
            }
        }
    }


    std::cout << std::dec;

    std::cout << "\nCPU cycles: "
        << cpu.totalCycles << "\n";

    std::cout << "APU cycles: "
        << apu.totalCycles << "\n";

    if (cpu.totalCycles == apu.totalCycles)
    {
        std::cout << "APU SYNCHRONIZATION PASSED\n";
    }
    else
    {
        std::cout << "APU SYNCHRONIZATION FAILED\n";
    }


    std::cout << "\n--- Audio Timing ---\n";

    std::cout << "Generated samples: "
        << apu.getGeneratedSampleCount() << "\n";

    uint64_t expectedSamples =
        cpu.totalCycles * 48000ULL / 1789773ULL;

    std::cout << "Expected samples: "
        << expectedSamples << "\n";

    if (apu.getGeneratedSampleCount() == expectedSamples)
    {
        std::cout << "AUDIO TIMING PASSED\n";
    }
    else
    {
        std::cout << "AUDIO TIMING FAILED\n";
    }


    audio.shutdown();

    display.shutdown();

    return 0;
}