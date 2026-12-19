#pragma once

#include <cstdint>
#include <span>

namespace Mipstream
{
void DownsampleImage(std::span<const std::uint8_t> src,
                     std::uint32_t srcWidth,
                     std::uint32_t srcHeight,
                     std::span<std::uint8_t> dst) noexcept;
} // namespace Mipstream
