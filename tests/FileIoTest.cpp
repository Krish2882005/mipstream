#include "core/FileIo.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "core/Error.hpp"

namespace Mipstream
{
namespace
{
std::span<const std::byte> AsBytes(std::string_view text) noexcept
{
    return std::as_bytes(std::span{text});
}

std::span<std::byte> AsBytes(std::string& text) noexcept
{
    return std::as_writable_bytes(std::span{text});
}

void WriteFile(const std::filesystem::path& path, std::string_view data)
{
    auto writer = BinaryFile::CreateWrite(path);
    ASSERT_TRUE(writer.has_value());
    ASSERT_TRUE(writer->Write(AsBytes(data)).has_value());
}

class BinaryFileTest : public ::testing::Test
{
protected:
    std::filesystem::path TempPath(std::string_view name)
    {
        auto path = std::filesystem::path{::testing::TempDir()} / name;
        std::error_code ec;
        std::filesystem::remove(path, ec);
        m_tempFiles.push_back(path);
        return path;
    }

    void TearDown() override
    {
        std::error_code ec;
        for (const auto& path : m_tempFiles)
        {
            std::filesystem::remove(path, ec);
        }
    }

private:
    std::vector<std::filesystem::path> m_tempFiles;
};
} // namespace

TEST_F(BinaryFileTest, OpenReadReturnsNotFound)
{
    const auto res = BinaryFile::OpenRead(TempPath("mipstream_missing.bin"));
    ASSERT_FALSE(res.has_value());
    EXPECT_EQ(res.error(), Error::FileNotFound);
}

TEST_F(BinaryFileTest, OpenReadAllowsMultipleReaders)
{
    const auto path = TempPath("mipstream_shared.bin");
    ASSERT_NO_FATAL_FAILURE(WriteFile(path, "0123456789ABCDEF"));

    auto readerA = BinaryFile::OpenRead(path);
    auto readerB = BinaryFile::OpenRead(path);
    ASSERT_TRUE(readerA.has_value());
    ASSERT_TRUE(readerB.has_value());

    std::string first(8, '\0');
    std::string second(8, '\0');
    ASSERT_TRUE(readerA->ReadAt(0, AsBytes(first)).has_value());
    ASSERT_TRUE(readerB->ReadAt(8, AsBytes(second)).has_value());

    EXPECT_EQ(first, "01234567");
    EXPECT_EQ(second, "89ABCDEF");
}

TEST_F(BinaryFileTest, WritePreservesAllBytes)
{
    const auto path = TempPath("mipstream_binary.bin");

    std::array<std::byte, 256> payload{};
    for (std::size_t i = 0; auto& byte : payload)
    {
        byte = static_cast<std::byte>(i++);
    }

    {
        auto writer = BinaryFile::CreateWrite(path);
        ASSERT_TRUE(writer.has_value());
        ASSERT_TRUE(writer->Write(payload).has_value());
        ASSERT_TRUE(writer->Flush().has_value());

        const auto size = writer->Size();
        ASSERT_TRUE(size.has_value());
        EXPECT_EQ(*size, payload.size());
    }

    auto reader = BinaryFile::OpenRead(path);
    ASSERT_TRUE(reader.has_value());

    std::array<std::byte, payload.size()> actual{};
    ASSERT_TRUE(reader->ReadAt(0, actual).has_value());
    EXPECT_EQ(actual, payload);
}

TEST_F(BinaryFileTest, WriteAtPreservesOffset)
{
    const auto path = TempPath("mipstream_patch.bin");

    {
        auto writer = BinaryFile::CreateWrite(path);
        ASSERT_TRUE(writer.has_value());
        ASSERT_TRUE(writer->Write(AsBytes("____")).has_value());
        ASSERT_TRUE(writer->Write(AsBytes("BODY")).has_value());
        ASSERT_TRUE(writer->WriteAt(0, AsBytes("HEAD")).has_value());
        ASSERT_TRUE(writer->Write(AsBytes("TAIL")).has_value());
    }

    auto reader = BinaryFile::OpenRead(path);
    ASSERT_TRUE(reader.has_value());

    constexpr std::string_view expected = "HEADBODYTAIL";

    const auto size = reader->Size();
    ASSERT_TRUE(size.has_value());
    EXPECT_EQ(*size, expected.size());

    std::string buf(expected.size(), '\0');
    ASSERT_TRUE(reader->ReadAt(0, AsBytes(buf)).has_value());
    EXPECT_EQ(buf, expected);
}

TEST_F(BinaryFileTest, ReadAtRecoversAfterEof)
{
    const auto path = TempPath("mipstream_eof.bin");
    constexpr std::string_view content = "12345678";
    ASSERT_NO_FATAL_FAILURE(WriteFile(path, content));

    auto reader = BinaryFile::OpenRead(path);
    ASSERT_TRUE(reader.has_value());

    std::string buf(content.size(), '\0');
    const auto pastEof = reader->ReadAt(4, AsBytes(buf));
    ASSERT_FALSE(pastEof.has_value());
    EXPECT_EQ(pastEof.error(), Error::IoError);

    ASSERT_TRUE(reader->ReadAt(0, AsBytes(buf)).has_value());
    EXPECT_EQ(buf, content);
}
} // namespace Mipstream
