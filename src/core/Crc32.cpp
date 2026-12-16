#include "core/Crc32.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace Mipstream
{
namespace
{
consteval std::array<std::uint32_t, 256> MakeCrc32Table() noexcept
{
    constexpr std::uint32_t polynomial = 0xEDB88320U;
    std::array<std::uint32_t, 256> table{};

    for (std::uint32_t i = 0; i < 256; ++i)
    {
        std::uint32_t crc = i;
        for (int bit = 0; bit < 8; ++bit)
        {
            if ((crc & 1U) != 0)
            {
                crc = (crc >> 1) ^ polynomial;
            }
            else
            {
                crc >>= 1;
            }
        }
        table[i] = crc;
    }
    return table;
}

constexpr std::array<std::uint32_t, 256> kCrc32Table = MakeCrc32Table();
} // namespace

std::uint32_t Crc32(std::span<const std::byte> data) noexcept
{
    std::uint32_t crc = 0xFFFFFFFFU;
    for (const std::byte byte : data)
    {
        const std::uint32_t index = (crc ^ std::to_integer<std::uint32_t>(byte)) & 0xFFU;
        crc = (crc >> 8) ^ kCrc32Table[index];
    }
    return crc ^ 0xFFFFFFFFU;
}
} // namespace Mipstream
