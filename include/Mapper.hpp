#pragma once

#include <cstdint>

enum class Mirroring
{
    Horizontal,
    Vertical,
    OneScreenLower,
    OneScreenUpper,
    FourScreen
};

class Mapper
{
public:
    Mapper(
        uint16_t prgBanks,
        uint16_t chrBanks,
        bool chrRAM,
        Mirroring mirroring
    )
        : prgBanks(prgBanks),
        chrBanks(chrBanks),
        chrRAM(chrRAM),
        mirrorMode(mirroring)
    {
    }

    virtual ~Mapper() = default;

    virtual bool cpuMapRead(
        uint16_t address,
        uint32_t& mappedAddress
    ) = 0;

    virtual bool cpuMapWrite(
        uint16_t address,
        uint32_t& mappedAddress,
        uint8_t data
    ) = 0;

    virtual bool ppuMapRead(
        uint16_t address,
        uint32_t& mappedAddress
    ) = 0;

    virtual bool ppuMapWrite(
        uint16_t address,
        uint32_t& mappedAddress
    ) = 0;

    virtual void reset() = 0;

    virtual Mirroring getMirroring() const
    {
        return mirrorMode;
    }

    virtual bool isIRQPending() const
    {
        return false;
    }

    virtual void clearIRQ()
    {
    }

    virtual void notifyPPUAddress(
        uint16_t address,
        uint64_t ppuCycle
    )
    {
        (void)address;
        (void)ppuCycle;
    }

    virtual bool isPRGRAMEnabled() const
    {
        return false;
    }

protected:
    uint16_t prgBanks;
    uint16_t chrBanks;

    bool chrRAM;

    Mirroring mirrorMode;
};