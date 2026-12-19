#include "core/Downsample.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>

#include "core/MspFormat.hpp"

namespace Mipstream
{
namespace
{
// Simple 2x2 box filter for now, might add linear-space downsampling later
void DownsampleRow(std::span<const std::uint8_t> srcTopRow,
                   std::span<const std::uint8_t> srcBottomRow,
                   std::span<std::uint8_t> dstRow) noexcept
{
    const std::size_t srcWidth = srcTopRow.size() / kTileChannels;
    const std::size_t pairCount = srcWidth / 2;

    for (std::size_t dstX = 0; dstX < pairCount; ++dstX)
    {
        const std::size_t srcLeftOffset = dstX * 2 * kTileChannels;
        const std::size_t srcRightOffset = srcLeftOffset + kTileChannels;
        const std::size_t dstOffset = dstX * kTileChannels;

        for (std::size_t c = 0; c < kTileChannels; ++c)
        {
            const std::uint32_t sum = std::uint32_t{srcTopRow[srcLeftOffset + c]} + srcTopRow[srcRightOffset + c] +
                                      srcBottomRow[srcLeftOffset + c] + srcBottomRow[srcRightOffset + c];
            dstRow[dstOffset + c] = static_cast<std::uint8_t>((sum + 2) / 4);
        }
    }

    // Average top and bottom only for the rightmost odd column
    if (srcWidth % 2 != 0)
    {
        const std::size_t srcOffset = pairCount * 2 * kTileChannels;
        const std::size_t dstOffset = pairCount * kTileChannels;

        for (std::size_t c = 0; c < kTileChannels; ++c)
        {
            const std::uint32_t sum = std::uint32_t{srcTopRow[srcOffset + c]} + srcBottomRow[srcOffset + c];
            dstRow[dstOffset + c] = static_cast<std::uint8_t>((sum + 1) / 2);
        }
    }
}
} // namespace

void DownsampleImage(std::span<const std::uint8_t> src,
                     std::uint32_t srcWidth,
                     std::uint32_t srcHeight,
                     std::span<std::uint8_t> dst) noexcept
{
    if (srcWidth == 0 || srcHeight == 0)
    {
        return;
    }

    const std::uint32_t dstWidth = LevelDimension(srcWidth, 1);
    const std::uint32_t dstHeight = LevelDimension(srcHeight, 1);
    const std::size_t srcRowBytes = std::size_t{srcWidth} * kTileChannels;
    const std::size_t dstRowBytes = std::size_t{dstWidth} * kTileChannels;

    assert(src.size() == srcRowBytes * srcHeight);
    assert(dst.size() == dstRowBytes * dstHeight);

    for (std::uint32_t dstY = 0; dstY < dstHeight; ++dstY)
    {
        const std::uint32_t srcTopY = dstY * 2;
        const std::uint32_t srcBottomY = std::min(srcTopY + 1, srcHeight - 1);
        DownsampleRow(src.subspan(srcTopY * srcRowBytes, srcRowBytes),
                      src.subspan(srcBottomY * srcRowBytes, srcRowBytes),
                      dst.subspan(dstY * dstRowBytes, dstRowBytes));
    }
}
} // namespace Mipstream
