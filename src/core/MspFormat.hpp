#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace Mipstream
{
inline constexpr std::array<std::uint8_t, 4> kMspMagic{0x00, 'M', 'S', 'P'};
inline constexpr std::uint8_t kMspVersion = 1;
inline constexpr std::uint16_t kTileSize = 256;
inline constexpr std::uint32_t kTileChannels = 4; // RGBA8
inline constexpr std::uint32_t kTileBytes = std::uint32_t{kTileSize} * kTileSize * kTileChannels;

enum class MspCompression : std::uint8_t
{
    Raw = 0,
    Lz4 = 1,
};

struct MspHeader
{
    std::array<std::uint8_t, 4> Magic = kMspMagic;
    std::uint8_t Version = kMspVersion;
    std::uint8_t Compression = std::to_underlying(MspCompression::Raw);
    std::uint16_t TileSize = kTileSize;
    std::uint64_t IndexOffset = 0;
    std::uint32_t Width = 0;
    std::uint32_t Height = 0;
    std::uint32_t IndexCrc32 = 0;
    std::uint32_t HeaderCrc32 = 0; // Bytes 0..27
};

static_assert(sizeof(MspHeader) == 32);
static_assert(std::has_unique_object_representations_v<MspHeader>);

// Indexed at levelOffset + ty * tilesX + tx.
struct TileIndexEntry
{
    std::uint64_t FileOffset = 0;
    std::uint32_t CompressedSize = 0;
    std::uint32_t PayloadCrc32 = 0;
};

static_assert(sizeof(TileIndexEntry) == 16);
static_assert(std::has_unique_object_representations_v<TileIndexEntry>);

// ceil(baseDim / 2^level), e.g. 5 -> 3 -> 2 -> 1
[[nodiscard]] constexpr std::uint32_t LevelDimension(std::uint32_t baseDim, std::uint32_t level) noexcept
{
    if (baseDim == 0)
    {
        return 0;
    }
    if (level >= 32)
    {
        return 1;
    }
    return ((baseDim - 1) >> level) + 1;
}

[[nodiscard]] constexpr std::uint32_t LevelTileExtent(std::uint32_t baseDim, std::uint32_t level) noexcept
{
    const std::uint32_t dim = LevelDimension(baseDim, level);
    if (dim == 0)
    {
        return 0;
    }
    return ((dim - 1) / kTileSize) + 1;
}

[[nodiscard]] constexpr std::uint32_t LevelCount(std::uint32_t width, std::uint32_t height) noexcept
{
    if (width == 0 || height == 0)
    {
        return 0;
    }

    std::uint32_t levels = 1;
    std::uint32_t dim = std::max(width, height);
    while (dim > kTileSize)
    {
        dim = LevelDimension(dim, 1);
        ++levels;
    }
    return levels;
}
} // namespace Mipstream
