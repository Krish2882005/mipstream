#include "core/Downsample.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <initializer_list>
#include <vector>

namespace Mipstream
{
namespace
{
using Pixel = std::array<std::uint8_t, 4>;
using PixelRow = std::initializer_list<Pixel>;
using PixelGrid = std::initializer_list<PixelRow>;

std::vector<std::uint8_t> PackPixels(PixelGrid grid)
{
    std::vector<std::uint8_t> bytes;
    for (const auto& row : grid)
    {
        for (const auto& pixel : row)
        {
            bytes.insert(bytes.end(), pixel.begin(), pixel.end());
        }
    }
    return bytes;
}
} // namespace

TEST(DownsampleImageTest, Averages2x2Blocks)
{
    const std::vector<std::uint8_t> src = PackPixels({
        {{0, 10, 20, 30}, {20, 30, 40, 50}, {80, 90, 100, 110}, {100, 110, 120, 130}},
        {{40, 50, 60, 70}, {60, 70, 80, 90}, {120, 130, 140, 150}, {140, 150, 160, 170}},
        {{10, 20, 30, 40}, {30, 40, 50, 60}, {120, 130, 140, 150}, {140, 150, 160, 170}},
        {{50, 60, 70, 80}, {70, 80, 90, 100}, {160, 170, 180, 190}, {180, 190, 200, 210}},
    });
    const std::vector<std::uint8_t> expected = PackPixels({
        {{30, 40, 50, 60}, {110, 120, 130, 140}},
        {{40, 50, 60, 70}, {150, 160, 170, 180}},
    });

    std::vector<std::uint8_t> dst(expected.size());
    DownsampleImage(src, 4, 4, dst);

    EXPECT_EQ(dst, expected);
}

TEST(DownsampleImageTest, RoundsHalfUp)
{
    const std::vector<std::uint8_t> src = PackPixels({
        {{0, 0, 0, 0}, {0, 1, 1, 1}, {0, 0, 2, 2}},
        {{0, 0, 0, 1}, {0, 0, 1, 1}, {0, 1, 2, 3}},
    });
    const std::vector<std::uint8_t> expected = PackPixels({
        {{0, 0, 1, 1}, {0, 1, 2, 3}},
    });

    std::vector<std::uint8_t> dst(expected.size());
    DownsampleImage(src, 3, 2, dst);

    EXPECT_EQ(dst, expected);
}

TEST(DownsampleImageTest, AvoidsChannelOverflow)
{
    const std::vector<std::uint8_t> src = PackPixels({
        {{255, 255, 255, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}},
        {{255, 255, 255, 255}, {255, 255, 255, 255}, {255, 255, 255, 255}},
    });
    const std::vector<std::uint8_t> expected = PackPixels({
        {{255, 255, 255, 255}, {255, 255, 255, 255}},
    });

    std::vector<std::uint8_t> dst(expected.size());
    DownsampleImage(src, 3, 2, dst);

    EXPECT_EQ(dst, expected);
}

TEST(DownsampleImageTest, AveragesOddDimensionEdges)
{
    const std::vector<std::uint8_t> src = PackPixels({
        {{10, 0, 0, 0}, {20, 0, 0, 0}, {30, 10, 0, 0}},
        {{30, 0, 0, 0}, {40, 0, 0, 0}, {50, 30, 0, 0}},
        {{60, 0, 20, 0}, {80, 0, 40, 0}, {100, 150, 200, 250}},
    });
    const std::vector<std::uint8_t> expected = PackPixels({
        {{25, 0, 0, 0}, {40, 20, 0, 0}},
        {{70, 0, 30, 0}, {100, 150, 200, 250}},
    });

    std::vector<std::uint8_t> dst(expected.size());
    DownsampleImage(src, 3, 3, dst);

    EXPECT_EQ(dst, expected);
}

TEST(DownsampleImageTest, PreservesSinglePixel)
{
    constexpr Pixel src{10, 20, 30, 255};

    Pixel dst{};
    DownsampleImage(src, 1, 1, dst);

    EXPECT_EQ(dst, src);
}
} // namespace Mipstream
