#include "Mapper002.hpp"

Mapper002::Mapper002(
    uint16_t prgBanks,
    uint16_t chrBanks,
    bool chrRAM,
    Mirroring mirroring
)
    : Mapper(prgBanks, chrBanks, chrRAM, mirroring)
{
    reset();
}

bool Mapper002::cpuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (prgBanks == 0)
    {
        return false;
    }

    if (address >= 0x8000 && address <= 0xBFFF)
    {
        mappedAddress =
            selectedBank * 0x4000u +
            (address & 0x3FFF);

        return true;
    }

    if (address >= 0xC000)
    {
        mappedAddress =
            (prgBanks - 1) * 0x4000u +
            (address & 0x3FFF);

        return true;
    }

    return false;
}

bool Mapper002::cpuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress,
    uint8_t data
)
{
    (void)mappedAddress;

    if (address >= 0x8000 && prgBanks > 0)
    {
        selectedBank = data % prgBanks;
    }

    // No writable PRG ROM address is produced.
    return false;
}

bool Mapper002::ppuMapRead(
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

bool Mapper002::ppuMapWrite(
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

void Mapper002::reset()
{
    selectedBank = 0;
}