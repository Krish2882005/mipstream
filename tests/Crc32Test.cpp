#include "core/Crc32.hpp"

#include <gtest/gtest.h>

#include <span>
#include <string_view>

namespace Mipstream
{
TEST(Crc32Test, ReturnsZeroForEmpty)
{
    EXPECT_EQ(Crc32({}), 0U);
}

TEST(Crc32Test, MatchesCheckValue)
{
    constexpr std::string_view input = "123456789";
    EXPECT_EQ(Crc32(std::as_bytes(std::span{input})), 0xCBF43926U);
}
} // namespace Mipstream
