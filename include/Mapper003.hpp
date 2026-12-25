#pragma once

#include "Mapper.hpp"

class Mapper003 : public Mapper
{
public:
    Mapper003(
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

private:
    uint8_t selectedCHRBank = 0;
};