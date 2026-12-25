#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>

#include "PPU.hpp"
#include "Cartridge.hpp"

int main()
{
    Cartridge cart;

    if (!cart.load("roms/mario.nes"))
    {
        std::cout << "Failed to load ROM\n";
        return 1;
    }

    PPU ppu;
    ppu.insertCartridge(cart);

    constexpr int width = 256;
    constexpr int height = 128;

    std::vector<uint8_t> pixels(
        width * height * 3, 0
    );

    const uint8_t shades[4] =
    {
        0, 85, 170, 255
    };

    // Decode both pattern tables.
    for (int table = 0; table < 2; table++)
    {
        for (int tile = 0; tile < 256; tile++)
        {
            int tileX = (tile % 16) * 8;
            int tileY = (tile / 16) * 8;

            for (int y = 0; y < 8; y++)
            {
                for (int x = 0; x < 8; x++)
                {
                    uint8_t pixel =
                        ppu.decodeTilePixel(
                            static_cast<uint8_t>(table),
                            static_cast<uint8_t>(tile),
                            static_cast<uint8_t>(x),
                            static_cast<uint8_t>(y)
                        );

                    int screenX =
                        table * 128 + tileX + x;

                    int screenY = tileY + y;

                    int index =
                        ((height - 1 - screenY)
                            * width + screenX) * 3;

                    uint8_t shade = shades[pixel];

                    pixels[index] = shade;
                    pixels[index + 1] = shade;
                    pixels[index + 2] = shade;
                }
            }
        }
    }

    // Create a 24-bit BMP header.
    uint8_t header[54] = {};

    auto write16 = [&](int offset, uint16_t value)
        {
            header[offset] =
                static_cast<uint8_t>(value);

            header[offset + 1] =
                static_cast<uint8_t>(value >> 8);
        };

    auto write32 = [&](int offset, uint32_t value)
        {
            for (int i = 0; i < 4; i++)
            {
                header[offset + i] =
                    static_cast<uint8_t>(
                        value >> (i * 8)
                        );
            }
        };

    header[0] = 'B';
    header[1] = 'M';

    write32(2, static_cast<uint32_t>(
        54 + pixels.size()));

    write32(10, 54);
    write32(14, 40);
    write32(18, width);
    write32(22, height);
    write16(26, 1);
    write16(28, 24);

    write32(34,
        static_cast<uint32_t>(pixels.size()));

    std::ofstream file(
        "pattern_tables.bmp",
        std::ios::binary
    );

    if (!file)
    {
        std::cout << "Failed to create image\n";
        return 1;
    }

    file.write(
        reinterpret_cast<const char*>(header),
        sizeof(header)
    );

    file.write(
        reinterpret_cast<const char*>(pixels.data()),
        pixels.size()
    );

    file.close();

    if (!file)
    {
        std::cout << "Failed to write image\n";
        return 1;
    }

    std::cout << "Pattern tables decoded!\n";
    std::cout << "Image: pattern_tables.bmp\n";
    std::cout << "Dimensions: 256 x 128\n";
    std::cout << "Tiles decoded: 512\n";

    return 0;
}