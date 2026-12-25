#include "Mapper001.hpp"

Mapper001::Mapper001(
    uint16_t prgBanks,
    uint16_t chrBanks,
    bool chrRAM,
    Mirroring mirroring
)
    : Mapper(prgBanks, chrBanks, chrRAM, mirroring)
{
    reset();
}

void Mapper001::reset()
{
    shiftRegister = 0x10;

    controlRegister = 0x0C;
    chrBank0 = 0;
    chrBank1 = 0;
    prgBank = 0;

    updateMirroring();
}

bool Mapper001::cpuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress,
    uint8_t data
)
{
    (void)mappedAddress;

    if (address < 0x8000)
    {
        return false;
    }

    // Bit 7 resets the serial register.
    if (data & 0x80)
    {
        shiftRegister = 0x10;

        controlRegister |= 0x0C;

        return false;
    }

    // Check whether this is the fifth write.
    bool complete = (shiftRegister & 0x01) != 0;

    // Shift existing bits to the right.
    shiftRegister >>= 1;

    // Insert the new bit at position 4.
    shiftRegister |= (data & 0x01) << 4;

    if (complete)
    {
        writeRegister(address, shiftRegister);

        shiftRegister = 0x10;
    }

    return false;
}

void Mapper001::writeRegister(
    uint16_t address,
    uint8_t data
)
{
    data &= 0x1F;

    if (address <= 0x9FFF)
    {
        controlRegister = data;
        updateMirroring();
    }
    else if (address <= 0xBFFF)
    {
        chrBank0 = data;
    }
    else if (address <= 0xDFFF)
    {
        chrBank1 = data;
    }
    else
    {
        prgBank = data;
    }
}

void Mapper001::updateMirroring()
{
    switch (controlRegister & 0x03)
    {
    case 0:
        mirrorMode = Mirroring::OneScreenLower;
        break;

    case 1:
        mirrorMode = Mirroring::OneScreenUpper;
        break;

    case 2:
        mirrorMode = Mirroring::Vertical;
        break;

    case 3:
        mirrorMode = Mirroring::Horizontal;
        break;
    }
}

// Temporary implementations.
// Banking will be implemented in the next stages.

bool Mapper001::cpuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address < 0x8000 || prgBanks == 0)
    {
        return false;
    }

    uint8_t mode = (controlRegister >> 2) & 0x03;

    uint16_t selectedBank = prgBank & 0x0F;

    uint16_t bank = 0;

    switch (mode)
    {
    case 0:
    case 1:
        // 32 KB switching.
        // Ignore the lowest bank-selection bit.

        bank = selectedBank & 0x0E;

        if (address >= 0xC000)
        {
            bank++;
        }

        break;

    case 2:
        // First bank fixed at $8000.
        // Switchable bank at $C000.

        if (address < 0xC000)
        {
            bank = 0;
        }
        else
        {
            bank = selectedBank;
        }

        break;

    case 3:
        // Switchable bank at $8000.
        // Last bank fixed at $C000.

        if (address < 0xC000)
        {
            bank = selectedBank;
        }
        else
        {
            bank = prgBanks - 1;
        }

        break;
    }

    bank %= prgBanks;

    mappedAddress =
        bank * 0x4000u +
        (address & 0x3FFF);

    return true;
}

bool Mapper001::ppuMapRead(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (address > 0x1FFF)
    {
        return false;
    }

    // Our cartridge loader counts CHR ROM
    // banks in 8 KB units.
    // MMC1 uses 4 KB units.

    uint32_t bankCount = chrRAM
        ? 2u
        : chrBanks * 2u;

    if (bankCount == 0)
    {
        return false;
    }

    uint32_t bank = 0;

    if (controlRegister & 0x10)
    {
        // Independent 4 KB banking.

        if (address < 0x1000)
        {
            bank = chrBank0 & 0x1F;
        }
        else
        {
            bank = chrBank1 & 0x1F;
        }
    }
    else
    {
        // Combined 8 KB banking.

        bank = chrBank0 & 0x1E;

        if (address >= 0x1000)
        {
            bank++;
        }
    }

    bank %= bankCount;

    mappedAddress =
        bank * 0x1000u +
        (address & 0x0FFF);

    return true;
}

bool Mapper001::ppuMapWrite(
    uint16_t address,
    uint32_t& mappedAddress
)
{
    if (!chrRAM)
    {
        return false;
    }

    return ppuMapRead(address, mappedAddress);
}

bool Mapper001::isPRGRAMEnabled() const
{
    return (prgBank & 0x10) == 0;
}