#pragma once

#include <cstdint>
#include <array>
#include "Cartridge.hpp"
#include "Palette.hpp"

class PPU
{
public:
    void debugState();

    void insertCartridge(Cartridge& cart);

    uint8_t ppuRead(uint16_t address);
    void ppuWrite(uint16_t address, uint8_t data);

    uint8_t cpuRead(uint16_t address);
    void cpuWrite(uint16_t address, uint8_t data);

    void clock();

    bool frameComplete = false;
    bool nmiPending = false;

    int scanline = 0;
    int cycle = 0;

    uint64_t frameCount = 0;

    uint8_t decodeTilePixel(
        uint8_t table,
        uint8_t tile,
        uint8_t x,
        uint8_t y
    );

    RGB getPaletteColor(
        uint8_t palette,
        uint8_t pixel
    );

    static constexpr int SCREEN_WIDTH = 256;
    static constexpr int SCREEN_HEIGHT = 240;

    std::array<RGB, SCREEN_WIDTH* SCREEN_HEIGHT> framebuffer{};

    void renderBackground(uint8_t nametable);
    void renderSprites();

private:
    Cartridge* cartridge = nullptr;

    std::array<uint8_t, 4096> nametableRAM{};
    std::array<uint8_t, 32> paletteRAM{};

    uint16_t mirrorNametable(uint16_t address);
    uint16_t mirrorPalette(uint16_t address);

    // PPU registers
    uint8_t control = 0;
    uint8_t mask = 0;
    uint8_t status = 0;

    // Object Attribute Memory (sprites)
    std::array<uint8_t, 256> oam{};
    uint8_t oamAddress = 0;

    // Internal scrolling and addressing registers
    uint16_t vramAddress = 0;
    uint16_t tempAddress = 0;
    uint8_t fineX = 0;

    bool addressLatch = false;

    // Buffered memory reads
    uint8_t dataBuffer = 0;

    // PPU register bus latch
    uint8_t openBus = 0;

    bool nmiLine = false;

    void updateNmiLine();

    std::array<bool, SCREEN_WIDTH* SCREEN_HEIGHT>
        backgroundOpaque{};

    void checkSpriteZeroHit();

    void renderScanline(int y, uint8_t nametable);

    void incrementScrollX();
    void incrementScrollY();
    void transferScrollX();
    void transferScrollY();

    uint16_t backgroundStartAddress = 0;
};