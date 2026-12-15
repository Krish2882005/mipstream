#include "core/FileIo.hpp"

#ifdef _WIN32
#include <io.h>
#include <share.h>
#else
#include <stdio.h> // NOLINT(modernize-deprecated-headers)
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <filesystem>
#include <span>
#include <utility>

#include "core/Error.hpp"

namespace Mipstream
{
namespace
{
Result<std::FILE*> OpenNative(const std::filesystem::path& path, bool forWrite) noexcept
{
#ifdef _WIN32
    std::FILE* const raw = ::_wfsopen(path.c_str(), forWrite ? L"wb" : L"rb", forWrite ? _SH_DENYWR : _SH_DENYNO);
#else
    std::FILE* const raw = std::fopen(path.c_str(), forWrite ? "wb" : "rb");
#endif

    if (raw == nullptr)
    {
        return std::unexpected(errno == ENOENT ? Error::FileNotFound : Error::IoError);
    }

    std::setvbuf(raw, nullptr, _IONBF, 0);

    return raw;
}

bool SeekTo(std::FILE* file, std::uint64_t offset) noexcept
{
    const auto pos = static_cast<std::int64_t>(offset);
    if (pos < 0)
    {
        return false;
    }
#ifdef _WIN32
    return ::_fseeki64(file, pos, SEEK_SET) == 0;
#else
    return ::fseeko(file, pos, SEEK_SET) == 0;
#endif
}

Result<std::uint64_t> QuerySize(std::FILE* file) noexcept
{
#ifdef _WIN32
    const std::int64_t length = ::_filelengthi64(::_fileno(file));
    if (length < 0)
    {
        return std::unexpected(Error::IoError);
    }
    return static_cast<std::uint64_t>(length);
#else
    struct stat st{};
    if (::fstat(::fileno(file), &st) != 0 || st.st_size < 0)
    {
        return std::unexpected(Error::IoError);
    }
    return static_cast<std::uint64_t>(st.st_size);
#endif
}

bool SyncFile(std::FILE* file) noexcept
{
#ifdef _WIN32
    return ::_commit(::_fileno(file)) == 0;
#else
    return ::fsync(::fileno(file)) == 0;
#endif
}
} // namespace

BinaryFile::BinaryFile(std::FILE* file) noexcept : m_file(file) {}

BinaryFile::~BinaryFile() noexcept
{
    Close();
}

BinaryFile::BinaryFile(BinaryFile&& other) noexcept
    : m_file(std::exchange(other.m_file, nullptr)),
      m_writeOffset(std::exchange(other.m_writeOffset, 0U)),
      m_atWriteOffset(std::exchange(other.m_atWriteOffset, false))
{
}

BinaryFile& BinaryFile::operator=(BinaryFile&& other) noexcept
{
    if (this != &other)
    {
        Close();
        m_file = std::exchange(other.m_file, nullptr);
        m_writeOffset = std::exchange(other.m_writeOffset, 0U);
        m_atWriteOffset = std::exchange(other.m_atWriteOffset, false);
    }
    return *this;
}

Result<BinaryFile> BinaryFile::OpenRead(const std::filesystem::path& path) noexcept
{
    const auto file = OpenNative(path, false);
    if (!file)
    {
        return std::unexpected(file.error());
    }
    return BinaryFile{*file};
}

Result<BinaryFile> BinaryFile::CreateWrite(const std::filesystem::path& path) noexcept
{
    const auto file = OpenNative(path, true);
    if (!file)
    {
        return std::unexpected(file.error());
    }
    return BinaryFile{*file};
}

bool BinaryFile::IsOpen() const noexcept
{
    return m_file != nullptr;
}

Result<std::uint64_t> BinaryFile::Size() const noexcept
{
    if (!IsOpen())
    {
        return std::unexpected(Error::InvalidArgument);
    }
    return QuerySize(m_file);
}

Result<void> BinaryFile::ReadAt(std::uint64_t offset, std::span<std::byte> dst) noexcept
{
    if (!IsOpen())
    {
        return std::unexpected(Error::InvalidArgument);
    }
    if (dst.empty())
    {
        return {};
    }

    m_atWriteOffset = false;
    if (!SeekTo(m_file, offset) || std::fread(dst.data(), 1, dst.size(), m_file) != dst.size())
    {
        std::clearerr(m_file);
        return std::unexpected(Error::IoError);
    }
    return {};
}

Result<void> BinaryFile::WriteAt(std::uint64_t offset, std::span<const std::byte> src) noexcept
{
    if (!IsOpen())
    {
        return std::unexpected(Error::InvalidArgument);
    }
    if (src.empty())
    {
        return {};
    }

    m_atWriteOffset = false;
    if (!SeekTo(m_file, offset) || std::fwrite(src.data(), 1, src.size(), m_file) != src.size())
    {
        std::clearerr(m_file);
        return std::unexpected(Error::IoError);
    }
    return {};
}

Result<void> BinaryFile::Write(std::span<const std::byte> src) noexcept
{
    if (!IsOpen())
    {
        return std::unexpected(Error::InvalidArgument);
    }
    if (src.empty())
    {
        return {};
    }

    if (!m_atWriteOffset && !SeekTo(m_file, m_writeOffset))
    {
        std::clearerr(m_file);
        return std::unexpected(Error::IoError);
    }
    if (std::fwrite(src.data(), 1, src.size(), m_file) != src.size())
    {
        m_atWriteOffset = false;
        std::clearerr(m_file);
        return std::unexpected(Error::IoError);
    }

    m_writeOffset += src.size();
    m_atWriteOffset = true;
    return {};
}

Result<void> BinaryFile::Flush() noexcept
{
    if (!IsOpen())
    {
        return std::unexpected(Error::InvalidArgument);
    }
    if (!SyncFile(m_file))
    {
        return std::unexpected(Error::IoError);
    }
    return {};
}

void BinaryFile::Close() noexcept
{
    if (m_file != nullptr)
    {
        std::fclose(m_file);
        m_file = nullptr;
        m_writeOffset = 0;
        m_atWriteOffset = false;
    }
}
} // namespace Mipstream
