#pragma once

#include "Mapper.hpp"

class Mapper000 : public Mapper
{
public:
    Mapper000(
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
};