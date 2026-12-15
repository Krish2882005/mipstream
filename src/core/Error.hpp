#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

namespace Mipstream
{
enum class [[nodiscard]] Error : std::uint8_t
{
    IoError,
    FileNotFound,
    InvalidArgument,
};

template <typename T>
using Result = std::expected<T, Error>;

[[nodiscard]] constexpr std::string_view ToString(Error error) noexcept
{
    switch (error)
    {
        case Error::IoError:
            return "I/O error";
        case Error::FileNotFound:
            return "File not found";
        case Error::InvalidArgument:
            return "Invalid argument";
    }
    return "Unknown error";
}
} // namespace Mipstream
