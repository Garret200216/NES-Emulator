#include "Mapper007.hpp"

Mapper007::Mapper007(
    uint16_t prgBanks,
    uint16_t chrBanks,
    bool chrRAM,
    Mirroring mirroring
)
    : Mapper(prgBanks, chrBanks, chrRAM, mirroring)
{
    reset();
}

bool Mapper007::cpuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address >= 0x8000 && prgBanks >= 2)
    {
        mappedAddress =
            selectedBank * 0x8000u +
            (address & 0x7FFF);

        return true;
    }

    return false;
}

bool Mapper007::cpuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress,
    uint8_t data
)
{
    (void)mappedAddress;

    if (address >= 0x8000 && prgBanks >= 2)
    {
        uint16_t bankCount = prgBanks / 2;

        selectedBank = static_cast<uint8_t>(
            (data & 0x07) % bankCount
            );

        mirrorMode = (data & 0x10)
            ? Mirroring::OneScreenUpper
            : Mirroring::OneScreenLower;
    }

    return false;
}

bool Mapper007::ppuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address <= 0x1FFF)
    {
        mappedAddress = address;

        return true;
    }

    return false;
}

bool Mapper007::ppuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address <= 0x1FFF && chrRAM)
    {
        mappedAddress = address;

        return true;
    }

    return false;
}

void Mapper007::reset()
{
    selectedBank = 0;
    mirrorMode = Mirroring::OneScreenLower;
}