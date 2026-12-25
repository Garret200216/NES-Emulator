#pragma once

#include "Mapper.hpp"

class Mapper001 : public Mapper
{
public:
    Mapper001(
        uint16_t prgBanks,
        uint16_t chrBanks,
        bool chrRAM,
        Mirroring mirroring
    );

    bool cpuMapRead(
        uint16_t address,
        uint32_t& mappedAddress
    ) override;

    bool cpuMapWrite(
        uint16_t address,
        uint32_t& mappedAddress,
        uint8_t data
    ) override;

    bool ppuMapRead(
        uint16_t address,
        uint32_t& mappedAddress
    ) override;

    bool ppuMapWrite(
        uint16_t address,
        uint32_t& mappedAddress
    ) override;

    void reset() override;

    bool isPRGRAMEnabled() const override;

private:
    uint8_t shiftRegister = 0x10;

    uint8_t controlRegister = 0x0C;
    uint8_t chrBank0 = 0;
    uint8_t chrBank1 = 0;
    uint8_t prgBank = 0;

    void writeRegister(
        uint16_t address,
        uint8_t data
    );

    void updateMirroring();
};