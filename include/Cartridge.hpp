#pragma once

#include <cstdint>
#include <string>
#include <vector>

class Cartridge
{
public:
    bool load(const std::string& filename);

    std::vector<uint8_t> prgROM;
    std::vector<uint8_t> chrROM;

    uint16_t mapperID = 0;
    uint16_t prgBanks = 0;
    uint16_t chrBanks = 0;

    uint8_t submapperID = 0;

    bool verticalMirroring = false;
    bool fourScreenMirroring = false;
    bool chrRAM = false;
    bool nes2 = false;
};