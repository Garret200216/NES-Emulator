#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>

#include "Mapper.hpp"

class Cartridge
{
public:
    bool load(const std::string& filename);

    std::vector<uint8_t> prgROM;
    std::vector<uint8_t> chrROM;
    std::vector<uint8_t> prgRAM;

    uint16_t mapperID = 0;
    uint16_t prgBanks = 0;
    uint16_t chrBanks = 0;

    uint8_t submapperID = 0;

    bool verticalMirroring = false;
    bool fourScreenMirroring = false;
    bool chrRAM = false;
    bool nes2 = false;

    bool initializeMapper();

    bool cpuRead(uint16_t address, uint8_t& data);
    bool cpuWrite(uint16_t address, uint8_t data);

    bool ppuRead(uint16_t address, uint8_t& data);
    bool ppuWrite(uint16_t address, uint8_t data);

    Mirroring getMirroring() const;

private:
    std::unique_ptr<Mapper> mapper;
};