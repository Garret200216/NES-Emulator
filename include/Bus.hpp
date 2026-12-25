#pragma once

#include <array>
#include <cstdint>
#include "Cartridge.hpp"
#include "PPU.hpp"
#include "Controller.hpp"

class Bus
{
public:
    std::array<uint8_t, 2048> ram{};

    void insertCartridge(Cartridge& cart);

    uint8_t cpuRead(uint16_t address);
    void cpuWrite(uint16_t address, uint8_t data);

    void connectPPU(PPU& p);

    bool dmaPending = false;

    Controller controller1;
    Controller controller2;

private:
    Cartridge* cartridge = nullptr;
    PPU* ppu = nullptr;
};