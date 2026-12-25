#include "Cartridge.hpp"
#include <fstream>
#include <iostream>
#include "Mapper000.hpp"
#include "Mapper002.hpp"
#include "Mapper003.hpp"
#include "Mapper007.hpp"
#include "Mapper001.hpp"

bool Cartridge::load(const std::string& filename)
{
    std::ifstream file(filename, std::ios::binary);

    if (!file)
    {
        std::cerr << "Could not open ROM.\n";
        return false;
    }

    uint8_t header[16] = {};

    if (!file.read(reinterpret_cast<char*>(header), 16))
    {
        std::cerr << "Incomplete ROM header.\n";
        return false;
    }

    // Verify the iNES signature.
    if (header[0] != 'N' ||
        header[1] != 'E' ||
        header[2] != 'S' ||
        header[3] != 0x1A)
    {
        std::cerr << "Invalid NES ROM.\n";
        return false;
    }

    // NES 2.0 requires additional parsing.
    nes2 = (header[7] & 0x0C) == 0x08;

    prgBanks = header[4];
    chrBanks = header[5];

    mapperID = (header[7] & 0xF0) |
        (header[6] >> 4);

    submapperID = 0;

    if (nes2)
    {
        mapperID |= (header[8] & 0x0F) << 8;
        submapperID = header[8] >> 4;

        if ((header[9] & 0x0F) == 0x0F ||
            (header[9] >> 4) == 0x0F)
        {
            std::cerr << "Extended ROM size encoding not supported.\n";
            return false;
        }

        prgBanks |= (header[9] & 0x0F) << 8;
        chrBanks |= (header[9] >> 4) << 8;
    }

    verticalMirroring = (header[6] & 0x01) != 0;
    fourScreenMirroring = (header[6] & 0x08) != 0;

    // Skip the optional trainer.
    if (header[6] & 0x04)
    {
        file.seekg(512, std::ios::cur);
    }

    // Load program ROM.
    prgROM.resize(prgBanks * 16384);

    if (!file.read(
        reinterpret_cast<char*>(prgROM.data()),
        prgROM.size()))
    {
        std::cerr << "Incomplete PRG ROM.\n";
        return false;
    }

    // Load graphics ROM or allocate graphics RAM.
    chrRAM = (chrBanks == 0);

    if (chrRAM)
    {
        chrROM.assign(8192, 0);
    }
    else
    {
        chrROM.resize(chrBanks * 8192);

        if (!file.read(
            reinterpret_cast<char*>(chrROM.data()),
            chrROM.size()))
        {
            std::cerr << "Incomplete CHR ROM.\n";
            return false;
        }
    }

    if (!initializeMapper())
    {
        std::cerr << "Unsupported mapper: "
            << mapperID << "\n";

        return false;
    }

    return true;
}

bool Cartridge::initializeMapper()
{
    mapper.reset();
    prgRAM.clear();

    Mirroring mirroring = Mirroring::Horizontal;

    if (fourScreenMirroring)
    {
        mirroring = Mirroring::FourScreen;
    }
    else if (verticalMirroring)
    {
        mirroring = Mirroring::Vertical;
    }

    switch (mapperID)
    {
    case 0:
        mapper = std::make_unique<Mapper000>(
            prgBanks,
            chrBanks,
            chrRAM,
            mirroring
        );
        break;

    case 1:
        mapper = std::make_unique<Mapper001>(
            prgBanks,
            chrBanks,
            chrRAM,
            mirroring
        );

        prgRAM.resize(8192, 0);

        break;

    case 2:
        mapper = std::make_unique<Mapper002>(
            prgBanks,
            chrBanks,
            chrRAM,
            mirroring
        );
        break;

    case 3:
        mapper = std::make_unique<Mapper003>(
            prgBanks,
            chrBanks,
            chrRAM,
            mirroring
        );
        break;

    case 7:
        mapper = std::make_unique<Mapper007>(
            prgBanks,
            chrBanks,
            chrRAM,
            mirroring
        );
        break;

    default:
        return false;
    }

    mapper->reset();

    return true;
}

bool Cartridge::cpuRead(
    uint16_t address,
    uint8_t& data
)
{
    // Cartridge PRG RAM.

    if (address >= 0x6000 &&
        address <= 0x7FFF)
    {
        if (mapper &&
            mapper->isPRGRAMEnabled())
        {
            uint32_t offset = address - 0x6000;

            if (offset < prgRAM.size())
            {
                data = prgRAM[offset];

                return true;
            }
        }

        return false;
    }

    // Cartridge PRG ROM.

    uint32_t mappedAddress = 0;

    if (mapper &&
        mapper->cpuMapRead(address, mappedAddress))
    {
        if (mappedAddress < prgROM.size())
        {
            data = prgROM[mappedAddress];

            return true;
        }
    }

    return false;
}

bool Cartridge::cpuWrite(
    uint16_t address,
    uint8_t data
)
{
    if (address >= 0x6000 &&
        address <= 0x7FFF)
    {
        if (mapper &&
            mapper->isPRGRAMEnabled())
        {
            uint32_t offset = address - 0x6000;

            if (offset < prgRAM.size())
            {
                prgRAM[offset] = data;

                return true;
            }
        }

        return false;
    }

    uint32_t mappedAddress = 0;

    if (mapper &&
        mapper->cpuMapWrite(
            address,
            mappedAddress,
            data
        ))
    {
        return true;
    }

    return false;
}

bool Cartridge::ppuRead(
    uint16_t address,
    uint8_t& data
)
{
    uint32_t mappedAddress = 0;

    if (mapper &&
        mapper->ppuMapRead(address, mappedAddress))
    {
        if (mappedAddress < chrROM.size())
        {
            data = chrROM[mappedAddress];

            return true;
        }
    }

    return false;
}

bool Cartridge::ppuWrite(
    uint16_t address,
    uint8_t data
)
{
    uint32_t mappedAddress = 0;

    if (mapper &&
        mapper->ppuMapWrite(address, mappedAddress))
    {
        if (mappedAddress < chrROM.size())
        {
            chrROM[mappedAddress] = data;

            return true;
        }
    }

    return false;
}

Mirroring Cartridge::getMirroring() const
{
    if (mapper)
    {
        return mapper->getMirroring();
    }

    if (fourScreenMirroring)
    {
        return Mirroring::FourScreen;
    }

    return verticalMirroring
        ? Mirroring::Vertical
        : Mirroring::Horizontal;
}