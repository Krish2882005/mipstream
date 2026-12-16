#include "core/MspFormat.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace Mipstream
{
TEST(MspFormatTest, LevelDimensionHalvesWithCeiling)
{
    EXPECT_EQ(LevelDimension(0, 0), 0U);
    EXPECT_EQ(LevelDimension(5, 0), 5U);
    EXPECT_EQ(LevelDimension(5, 1), 3U);
    EXPECT_EQ(LevelDimension(5, 2), 2U);
    EXPECT_EQ(LevelDimension(5, 3), 1U);
    EXPECT_EQ(LevelDimension(5, 32), 1U);

    constexpr std::uint32_t maxDim = std::numeric_limits<std::uint32_t>::max();
    EXPECT_EQ(LevelDimension(maxDim, 1), 1U << 31);
}

TEST(MspFormatTest, LevelTileExtentRoundsAtBoundaries)
{
    EXPECT_EQ(LevelTileExtent(0, 0), 0U);
    EXPECT_EQ(LevelTileExtent(1, 0), 1U);
    EXPECT_EQ(LevelTileExtent(256, 0), 1U);
    EXPECT_EQ(LevelTileExtent(257, 0), 2U);
    EXPECT_EQ(LevelTileExtent(512, 1), 1U);
}

TEST(MspFormatTest, LevelCountReachesRootTile)
{
    EXPECT_EQ(LevelCount(0, 256), 0U);
    EXPECT_EQ(LevelCount(256, 0), 0U);
    EXPECT_EQ(LevelCount(1, 1), 1U);
    EXPECT_EQ(LevelCount(256, 256), 1U);
    EXPECT_EQ(LevelCount(257, 1), 2U);
    EXPECT_EQ(LevelCount(1, 257), 2U);

    constexpr std::uint32_t width = 21600;
    constexpr std::uint32_t height = 10800;
    const std::uint32_t levels = LevelCount(width, height);
    EXPECT_EQ(levels, 8U);
    EXPECT_EQ(LevelTileExtent(width, levels - 1), 1U);
    EXPECT_EQ(LevelTileExtent(height, levels - 1), 1U);
}
} // namespace Mipstream
