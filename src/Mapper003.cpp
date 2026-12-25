#include "Mapper003.hpp"

Mapper003::Mapper003(
    uint16_t prgBanks,
    uint16_t chrBanks,
    bool chrRAM,
    Mirroring mirroring
)
    : Mapper(prgBanks, chrBanks, chrRAM, mirroring)
{
    reset();
}

bool Mapper003::cpuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address >= 0x8000 && prgBanks > 0)
    {
        mappedAddress =
            address & (prgBanks > 1 ? 0x7FFF : 0x3FFF);

        return true;
    }

    return false;
}

bool Mapper003::cpuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress,
    uint8_t data
)
{
    (void)mappedAddress;

    if (address >= 0x8000 && chrBanks > 0)
    {
        selectedCHRBank = static_cast<uint8_t>(
            (data & 0x03) % chrBanks
            );
    }

    return false;
}

bool Mapper003::ppuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address <= 0x1FFF)
    {
        mappedAddress =
            selectedCHRBank * 0x2000u + address;

        return true;
    }

    return false;
}

bool Mapper003::ppuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    (void)address;
    (void)mappedAddress;

    // Standard CNROM uses read-only CHR memory.
    return false;
}

void Mapper003::reset()
{
    selectedCHRBank = 0;
}