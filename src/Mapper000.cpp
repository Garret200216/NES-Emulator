#include "Mapper000.hpp"

Mapper000::Mapper000(
    uint16_t prgBanks,
    uint16_t chrBanks,
    bool chrRAM,
    Mirroring mirroring
)
    : Mapper(prgBanks, chrBanks, chrRAM, mirroring)
{
}

bool Mapper000::cpuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address >= 0x8000)
    {
        mappedAddress = address &
            (prgBanks > 1 ? 0x7FFF : 0x3FFF);

        return true;
    }

    return false;
}

bool Mapper000::cpuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress,
    uint8_t data
)
{
    // NROM has no bank-switching registers.
    // PRG ROM cannot be written to.

    (void)address;
    (void)mappedAddress;
    (void)data;

    return false;
}

bool Mapper000::ppuMapRead(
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

bool Mapper000::ppuMapWrite(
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

void Mapper000::reset()
{
    // NROM has no internal banking state.
}