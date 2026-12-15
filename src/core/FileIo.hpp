#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <span>

#include "core/Error.hpp"

namespace Mipstream
{
class BinaryFile
{
public:
    ~BinaryFile() noexcept;

    BinaryFile(const BinaryFile&) = delete;
    BinaryFile& operator=(const BinaryFile&) = delete;

    BinaryFile(BinaryFile&& other) noexcept;
    BinaryFile& operator=(BinaryFile&& other) noexcept;

    [[nodiscard]] static Result<BinaryFile> OpenRead(const std::filesystem::path& path) noexcept;
    [[nodiscard]] static Result<BinaryFile> CreateWrite(const std::filesystem::path& path) noexcept;

    [[nodiscard]] bool IsOpen() const noexcept;
    [[nodiscard]] Result<std::uint64_t> Size() const noexcept;

    [[nodiscard]] Result<void> ReadAt(std::uint64_t offset, std::span<std::byte> dst) noexcept;
    [[nodiscard]] Result<void> Write(std::span<const std::byte> src) noexcept;
    [[nodiscard]] Result<void> WriteAt(std::uint64_t offset, std::span<const std::byte> src) noexcept;
    [[nodiscard]] Result<void> Flush() noexcept;

    void Close() noexcept;

private:
    explicit BinaryFile(std::FILE* file) noexcept;

    std::FILE* m_file = nullptr;
    std::uint64_t m_writeOffset = 0;
    bool m_atWriteOffset = true;
};
} // namespace Mipstream
