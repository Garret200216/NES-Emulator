#include "PPU.hpp"
#include <iostream>

void PPU::insertCartridge(Cartridge& cart)
{
    cartridge = &cart;
}

uint16_t PPU::mirrorNametable(uint16_t address)
{
    address = (address - 0x2000) & 0x0FFF;

    uint16_t table = address / 0x0400;
    uint16_t offset = address & 0x03FF;

    Mirroring mirroring = cartridge
        ? cartridge->getMirroring()
        : Mirroring::Horizontal;

    switch (mirroring)
    {
    case Mirroring::Vertical:
        return (table & 1) * 0x0400 + offset;

    case Mirroring::Horizontal:
        return (table >> 1) * 0x0400 + offset;

    case Mirroring::OneScreenLower:
        return offset;

    case Mirroring::OneScreenUpper:
        return 0x0400 + offset;

    case Mirroring::FourScreen:
        return address;
    }

    return offset;
}

uint16_t PPU::mirrorPalette(uint16_t address)
{
    address &= 0x001F;

    switch (address)
    {
    case 0x10: return 0x00;
    case 0x14: return 0x04;
    case 0x18: return 0x08;
    case 0x1C: return 0x0C;
    }

    return address;
}

uint8_t PPU::ppuRead(uint16_t address)
{
    address &= 0x3FFF;

    // Pattern tables
    if (address <= 0x1FFF)
    {
        uint8_t data = 0;

        if (cartridge &&
            cartridge->ppuRead(address, data))
        {
            return data;
        }

        return 0;
    }

    // Nametables
    if (address <= 0x3EFF)
    {
        return nametableRAM[mirrorNametable(address)];
    }

    // Palette memory
    return paletteRAM[mirrorPalette(address)];
}

void PPU::ppuWrite(uint16_t address, uint8_t data)
{
    address &= 0x3FFF;

    // Pattern tables
    if (address <= 0x1FFF)
    {
        if (cartridge)
        {
            cartridge->ppuWrite(address, data);
        }

        return;
    }

    // Nametables
    if (address <= 0x3EFF)
    {
        nametableRAM[mirrorNametable(address)] = data;
        return;
    }

    // Palette memory
    paletteRAM[mirrorPalette(address)] = data & 0x3F;
}

uint8_t PPU::cpuRead(uint16_t address)
{
    address &= 0x0007;

    uint8_t data = openBus;

    switch (address)
    {
    case 0x02: // PPUSTATUS
    {
        data = (status & 0xE0) |
            (openBus & 0x1F);

        // Reading status clears vertical blank.
        status &= 0x7F;
        updateNmiLine();

        // Reset the shared write latch.
        addressLatch = false;

        break;
    }

    case 0x04: // OAMDATA
    {
        data = oam[oamAddress];
        break;
    }

    case 0x07: // PPUDATA
    {
        uint16_t currentAddress =
            vramAddress & 0x3FFF;

        if (currentAddress >= 0x3F00)
        {
            // Palette reads are immediate.
            data = ppuRead(currentAddress);

            data |= openBus & 0xC0;

            dataBuffer = ppuRead(
                currentAddress - 0x1000
            );
        }
        else
        {
            // Normal VRAM reads are delayed.
            data = dataBuffer;

            dataBuffer = ppuRead(currentAddress);
        }

        vramAddress +=
            (control & 0x04) ? 32 : 1;

        vramAddress &= 0x7FFF;

        break;
    }
    }

    openBus = data;

    return data;
}

void PPU::cpuWrite(uint16_t address, uint8_t data)
{
    address &= 0x0007;

    openBus = data;

    switch (address)
    {
    case 0x00: // PPUCTRL
    {
        control = data;
        updateNmiLine();

        tempAddress =
            (tempAddress & 0x73FF) |
            ((data & 0x03) << 10);

        break;
    }

    case 0x01: // PPUMASK
    {
        mask = data;
        break;
    }

    case 0x02: // PPUSTATUS (read-only)
    {
        break;
    }

    case 0x03: // OAMADDR
    {
        oamAddress = data;
        break;
    }

    case 0x04: // OAMDATA
    {
        oam[oamAddress] = data;
        oamAddress++;

        break;
    }

    case 0x05: // PPUSCROLL
    {
        if (!addressLatch)
        {
            fineX = data & 0x07;

            tempAddress =
                (tempAddress & 0x7FE0) |
                (data >> 3);

            addressLatch = true;
        }
        else
        {
            tempAddress =
                (tempAddress & 0x0C1F) |
                ((data & 0x07) << 12) |
                ((data & 0xF8) << 2);

            addressLatch = false;
        }

        break;
    }

    case 0x06: // PPUADDR
    {
        if (!addressLatch)
        {
            tempAddress =
                (tempAddress & 0x00FF) |
                ((data & 0x3F) << 8);

            addressLatch = true;
        }
        else
        {
            tempAddress =
                (tempAddress & 0x7F00) |
                data;

            vramAddress = tempAddress;

            addressLatch = false;
        }

        break;
    }

    case 0x07: // PPUDATA
    {
        ppuWrite(vramAddress, data);

        vramAddress +=
            (control & 0x04) ? 32 : 1;

        vramAddress &= 0x7FFF;

        break;
    }
    }
}

void PPU::updateNmiLine()
{
    bool newLine =
        (status & 0x80) &&
        (control & 0x80);

    if (newLine && !nmiLine)
    {
        nmiPending = true;
    }

    nmiLine = newLine;
}

void PPU::clock()
{
    if (scanline >= 0 &&
        scanline < SCREEN_HEIGHT &&
        cycle == 1)
    {
        renderScanline(scanline, control & 0x03);
    }
    checkSpriteZeroHit();

    bool renderingEnabled = (mask & 0x18) != 0;

    bool renderingScanline =
        (scanline >= 0 && scanline < 240) ||
        scanline == 261;

    if (renderingEnabled && renderingScanline)
    {
        if (cycle == 321)
        {
            backgroundStartAddress = vramAddress;
        }
        // Advance horizontally every eight dots.
        if ((cycle >= 1 && cycle <= 256) ||
            (cycle >= 321 && cycle <= 336))
        {
            if (cycle % 8 == 0)
            {
                incrementScrollX();
            }
        }

        // Advance vertically at the end of the visible row.
        if (cycle == 256)
        {
            incrementScrollY();
        }

        // Restore the horizontal scrolling position.
        if (cycle == 257)
        {
            transferScrollX();
        }

        // Restore the vertical position before a new frame.
        if (scanline == 261 &&
            cycle >= 280 &&
            cycle <= 304)
        {
            transferScrollY();
        }
    }

    if (scanline == 241 && cycle == 1)
    {
        status |= 0x80;
        updateNmiLine();
    }

    if (scanline == 261 && cycle == 1)
    {
        status &= 0x1F;
        updateNmiLine();
    }


    // Skip one PPU dot on odd frames when rendering is enabled.
    if (scanline == 261 &&
        cycle == 339 &&
        (frameCount & 1) &&
        (mask & 0x18))
    {
        cycle = 0;
        scanline = 0;

        frameComplete = true;
        frameCount++;

        return;
    }


    cycle++;

    if (cycle >= 341)
    {
        cycle = 0;
        scanline++;

        if (scanline >= 262)
        {
            scanline = 0;
            frameComplete = true;
            frameCount++;
        }
    }
}

uint8_t PPU::decodeTilePixel(
    uint8_t table,
    uint8_t tile,
    uint8_t x,
    uint8_t y)
{
    if (table > 1 || x > 7 || y > 7)
    {
        return 0;
    }

    uint16_t address =
        table * 0x1000 +
        tile * 16;

    uint8_t low = ppuRead(address + y);

    uint8_t high = ppuRead(address + y + 8);

    uint8_t bit = 7 - x;

    uint8_t lowBit = (low >> bit) & 1;

    uint8_t highBit = (high >> bit) & 1;

    return (highBit << 1) | lowBit;
}

RGB PPU::getPaletteColor(
    uint8_t palette,
    uint8_t pixel)
{
    palette &= 0x07;
    pixel &= 0x03;

    uint16_t address =
        0x3F00 + palette * 4 + pixel;

    uint8_t colorIndex =
        ppuRead(address) & 0x3F;

    // Apply grayscale mode.
    if (mask & 0x01)
    {
        colorIndex &= 0x30;
    }

    return NES_PALETTE[colorIndex];
}

void PPU::renderScanline(int y, uint8_t nametable)
{
    // Nametable selection now comes from the VRAM address.
    (void)nametable;

    uint16_t address = backgroundStartAddress;

    uint8_t patternTable =
        (control & 0x10) ? 1 : 0;

    int pixelX = fineX;

    for (int x = 0; x < SCREEN_WIDTH; x++)
    {
        int coarseX = address & 0x001F;
        int coarseY = (address >> 5) & 0x1F;
        int fineY = (address >> 12) & 7;

        uint16_t tileAddress =
            0x2000 | (address & 0x0FFF);

        uint8_t tile = ppuRead(tileAddress);

        uint16_t attributeAddress =
            0x23C0 |
            (address & 0x0C00) |
            ((address >> 4) & 0x38) |
            ((address >> 2) & 0x07);

        uint8_t attribute = ppuRead(attributeAddress);

        int shift =
            ((coarseY & 2) << 1) |
            (coarseX & 2);

        uint8_t palette = (attribute >> shift) & 3;

        uint8_t pixel = decodeTilePixel(
            patternTable,
            tile,
            static_cast<uint8_t>(pixelX),
            static_cast<uint8_t>(fineY)
        );

        // Respect background rendering and left-edge clipping.
        if (!(mask & 0x08) ||
            (x < 8 && !(mask & 0x02)))
        {
            pixel = 0;
        }

        RGB color;

        if (pixel == 0)
            color = getPaletteColor(0, 0);
        else
            color = getPaletteColor(palette, pixel);

        int index = y * SCREEN_WIDTH + x;

        framebuffer[index] = color;
        backgroundOpaque[index] = (pixel != 0);

        pixelX++;

        if (pixelX == 8)
        {
            pixelX = 0;

            if ((address & 0x001F) == 31)
            {
                address &= 0x7FE0;
                address ^= 0x0400;
            }
            else
            {
                address++;
            }
        }
    }
}


void PPU::renderBackground(uint8_t nametable)
{
    for (int y = 0; y < SCREEN_HEIGHT; y++)
    {
        renderScanline(y, nametable);
    }
}


void PPU::renderSprites()
{
    // Check whether sprites are enabled.
    if (!(mask & 0x10))
    {
        return;
    }

    int spriteHeight =
        (control & 0x20) ? 16 : 8;

    std::array<bool, SCREEN_WIDTH* SCREEN_HEIGHT>
        spriteOccupied{};
    std::array<int, SCREEN_HEIGHT> spriteCount{};

    // Lower OAM indices have higher priority.
    for (int sprite = 0; sprite < 64; sprite++)
    {
        int offset = sprite * 4;

        int spriteY = oam[offset] + 1;
        uint8_t tile = oam[offset + 1];
        uint8_t attributes = oam[offset + 2];
        int spriteX = oam[offset + 3];

        uint8_t palette =
            4 + (attributes & 0x03);

        bool behindBackground =
            (attributes & 0x20) != 0;

        bool flipHorizontal =
            (attributes & 0x40) != 0;

        bool flipVertical =
            (attributes & 0x80) != 0;

        for (int y = 0; y < spriteHeight; y++)
        {
            int row = spriteY + y;

            if (row >= SCREEN_HEIGHT)
            {
                continue;
            }

            if (spriteCount[row] >= 8)
            {
                continue;
            }

            spriteCount[row]++;
            for (int x = 0; x < 8; x++)
            {
                int screenX = spriteX + x;
                int screenY = spriteY + y;

                // Ignore pixels outside the screen.
                if (screenX >= SCREEN_WIDTH ||
                    screenY >= SCREEN_HEIGHT)
                {
                    continue;
                }

                // Left-edge sprite clipping.
                if (screenX < 8 && !(mask & 0x04))
                {
                    continue;
                }

                int pixelX =
                    flipHorizontal ? 7 - x : x;

                int pixelY =
                    flipVertical
                    ? spriteHeight - 1 - y
                    : y;

                uint8_t patternTable;
                uint8_t tileIndex;

                if (spriteHeight == 16)
                {
                    patternTable = tile & 1;

                    tileIndex = static_cast<uint8_t>(
                        (tile & 0xFE) + pixelY / 8
                        );
                }
                else
                {
                    patternTable =
                        (control & 0x08) ? 1 : 0;

                    tileIndex = tile;
                }

                uint8_t pixel = decodeTilePixel(
                    patternTable,
                    tileIndex,
                    static_cast<uint8_t>(pixelX),
                    static_cast<uint8_t>(pixelY % 8)
                );

                // Sprite colour zero is transparent.
                if (pixel == 0)
                {
                    continue;
                }

                int index =
                    screenY * SCREEN_WIDTH + screenX;

                // Respect sprite-to-sprite priority.
                if (spriteOccupied[index])
                {
                    continue;
                }

                spriteOccupied[index] = true;

                // Respect background priority.
                if (behindBackground &&
                    (mask & 0x08) &&
                    (screenX >= 8 || (mask & 0x02)) &&
                    backgroundOpaque[index])
                {
                    continue;
                }

                framebuffer[index] =
                    getPaletteColor(palette, pixel);
            }
        }
    }
}

void PPU::checkSpriteZeroHit()
{
    // Both rendering layers must be enabled.
    if ((mask & 0x18) != 0x18)
    {
        return;
    }

    // A hit has already occurred this frame.
    if (status & 0x40)
    {
        return;
    }

    // Only check visible pixels.
    if (scanline < 0 || scanline >= 240 ||
        cycle < 1 || cycle > 256)
    {
        return;
    }

    int screenX = cycle - 1;
    int screenY = scanline;

    // Sprite zero cannot hit at X = 255.
    if (screenX == 255)
    {
        return;
    }

    // Respect left-edge clipping.
    if (screenX < 8 && (mask & 0x06) != 0x06)
    {
        return;
    }

    // Sprite zero occupies the first four OAM bytes.
    int spriteY = oam[0] + 1;
    uint8_t tile = oam[1];
    uint8_t attributes = oam[2];
    int spriteX = oam[3];

    int spriteHeight =
        (control & 0x20) ? 16 : 8;

    int x = screenX - spriteX;
    int y = screenY - spriteY;

    // Is the current pixel inside sprite zero?
    if (x < 0 || x >= 8 ||
        y < 0 || y >= spriteHeight)
    {
        return;
    }

    // Apply horizontal flipping.
    if (attributes & 0x40)
    {
        x = 7 - x;
    }

    // Apply vertical flipping.
    if (attributes & 0x80)
    {
        y = spriteHeight - 1 - y;
    }

    uint8_t patternTable;
    uint8_t tileIndex;

    if (spriteHeight == 16)
    {
        patternTable = tile & 1;

        tileIndex = static_cast<uint8_t>(
            (tile & 0xFE) + y / 8
            );
    }
    else
    {
        patternTable =
            (control & 0x08) ? 1 : 0;

        tileIndex = tile;
    }

    uint8_t spritePixel = decodeTilePixel(
        patternTable,
        tileIndex,
        static_cast<uint8_t>(x),
        static_cast<uint8_t>(y % 8)
    );

    bool backgroundPixel =
        backgroundOpaque[screenY * SCREEN_WIDTH + screenX];

    // Both pixels must be opaque.
    if (spritePixel != 0 && backgroundPixel)
    {
        status |= 0x40;
    }
}

void PPU::debugState()
{
    std::cout << std::hex << std::uppercase;

    std::cout << "\n--- PPU State ---\n";

    std::cout << "Control: $"
        << static_cast<int>(control) << "\n";

    std::cout << "Mask: $"
        << static_cast<int>(mask) << "\n";

    std::cout << "Status: $"
        << static_cast<int>(status) << "\n";

    std::cout << "VRAM address: $"
        << vramAddress << "\n";

    std::cout << "Temporary address: $"
        << tempAddress << "\n";

    std::cout << "Fine X: $"
        << static_cast<int>(fineX) << "\n";

    std::cout << "\n--- Palette Memory ---\n";

    for (uint16_t i = 0; i < 32; i++)
    {
        std::cout << "$"
            << static_cast<int>(ppuRead(0x3F00 + i))
            << " ";

        if ((i + 1) % 4 == 0)
        {
            std::cout << "\n";
        }
    }

    std::cout << "\n--- Nametable Memory ---\n";

    for (int table = 0; table < 2; table++)
    {
        int nonZero = 0;

        for (int i = 0; i < 960; i++)
        {
            uint16_t address = static_cast<uint16_t>(
                0x2000 + table * 0x400 + i
                );

            if (ppuRead(address) != 0)
            {
                nonZero++;
            }
        }

        std::cout << std::dec
            << "Nametable " << table
            << ": " << nonZero
            << " nonzero tile indices\n";
    }
}

void PPU::incrementScrollX()
{
    if ((vramAddress & 0x001F) == 31)
    {
        vramAddress &= 0x7FE0;
        vramAddress ^= 0x0400;
    }
    else
    {
        vramAddress++;
    }
}

void PPU::incrementScrollY()
{
    if ((vramAddress & 0x7000) != 0x7000)
    {
        vramAddress += 0x1000;
    }
    else
    {
        vramAddress &= 0x0FFF;

        int y = (vramAddress & 0x03E0) >> 5;

        if (y == 29)
        {
            y = 0;
            vramAddress ^= 0x0800;
        }
        else if (y == 31)
        {
            y = 0;
        }
        else
        {
            y++;
        }

        vramAddress = static_cast<uint16_t>(
            (vramAddress & 0x7C1F) | (y << 5)
            );
    }
}

void PPU::transferScrollX()
{
    vramAddress =
        (vramAddress & 0x7BE0) |
        (tempAddress & 0x041F);
}

void PPU::transferScrollY()
{
    vramAddress =
        (vramAddress & 0x041F) |
        (tempAddress & 0x7BE0);
}