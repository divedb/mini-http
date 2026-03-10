/**
 * @file test_buffer.cpp
 * @brief Unit tests for buffer utilities
 */

#include <mini_http/core/buffer.hpp>

#include <gtest/gtest.h>

#include <cstring>
#include <string>

namespace mini_http {
namespace {

// ============================================================================
// mutable_buffer tests
// ============================================================================

TEST(MutableBufferTest, DefaultConstruction) {
    mutable_buffer buf;
    EXPECT_EQ(buf.data(), nullptr);
    EXPECT_EQ(buf.size(), 0u);
    EXPECT_TRUE(buf.empty());
}

TEST(MutableBufferTest, PointerSizeConstruction) {
    char data[] = "hello";
    mutable_buffer buf(data, 5);
    EXPECT_EQ(buf.data(), reinterpret_cast<std::byte*>(data));
    EXPECT_EQ(buf.size(), 5u);
    EXPECT_FALSE(buf.empty());
}

TEST(MutableBufferTest, SpanConstruction) {
    std::vector<char> data = {'h', 'e', 'l', 'l', 'o'};
    std::span<char> sp(data);
    mutable_buffer buf(sp);
    EXPECT_EQ(buf.size(), 5u);
}

TEST(MutableBufferTest, Subbuf) {
    char data[] = "hello world";
    mutable_buffer buf(data, 11);

    auto sub = buf.subbuf(0, 5);
    EXPECT_EQ(sub.size(), 5u);

    sub = buf.subbuf(6, 5);
    EXPECT_EQ(sub.size(), 5u);

    sub = buf.subbuf(6);
    EXPECT_EQ(sub.size(), 5u);

    // Out of bounds
    sub = buf.subbuf(100, 5);
    EXPECT_TRUE(sub.empty());
}

TEST(MutableBufferTest, CharSpan) {
    char data[] = "hello";
    mutable_buffer buf(data, 5);
    auto span = buf.char_span();
    EXPECT_EQ(span.size(), 5u);
    EXPECT_EQ(span[0], 'h');
}

// ============================================================================
// const_buffer tests
// ============================================================================

TEST(ConstBufferTest, DefaultConstruction) {
    const_buffer buf;
    EXPECT_EQ(buf.data(), nullptr);
    EXPECT_EQ(buf.size(), 0u);
    EXPECT_TRUE(buf.empty());
}

TEST(ConstBufferTest, StringViewConstruction) {
    std::string_view sv = "hello";
    const_buffer buf(sv);
    EXPECT_EQ(buf.size(), 5u);
    EXPECT_EQ(buf.string_view(), sv);
}

TEST(ConstBufferTest, FromMutableBuffer) {
    char data[] = "hello";
    mutable_buffer mut_buf(data, 5);
    const_buffer buf(mut_buf);
    EXPECT_EQ(buf.size(), 5u);
}

TEST(ConstBufferTest, Subbuf) {
    const_buffer buf("hello world", 11);

    auto sub = buf.subbuf(0, 5);
    EXPECT_EQ(sub.size(), 5u);
    EXPECT_EQ(sub.string_view(), "hello");

    sub = buf.subbuf(6, 5);
    EXPECT_EQ(sub.string_view(), "world");

    sub = buf.subbuf(6);
    EXPECT_EQ(sub.string_view(), "world");
}

TEST(ConstBufferTest, StringView) {
    const_buffer buf("hello", 5);
    auto sv = buf.string_view();
    EXPECT_EQ(sv, "hello");
}

// ============================================================================
// flat_buffer tests
// ============================================================================

TEST(FlatBufferTest, DefaultConstruction) {
    flat_buffer buf;
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), 0u);
}

TEST(FlatBufferTest, CapacityConstruction) {
    flat_buffer buf(1024);
    EXPECT_TRUE(buf.empty());
    EXPECT_GE(buf.capacity(), 1024u);
}

TEST(FlatBufferTest, WriteAndRead) {
    flat_buffer buf;
    const char* data = "hello";

    buf.write(data, 5);
    EXPECT_EQ(buf.size(), 5u);
    EXPECT_FALSE(buf.empty());

    // Read back
    char read_buf[6] = {};
    auto bytes_read = buf.read(read_buf, 5);
    EXPECT_EQ(bytes_read, 5u);
    EXPECT_STREQ(read_buf, "hello");

    // Size unchanged (read doesn't consume)
    EXPECT_EQ(buf.size(), 5u);
}

TEST(FlatBufferTest, WriteString) {
    flat_buffer buf;
    buf.write("hello world");

    EXPECT_EQ(buf.size(), 11u);
    EXPECT_EQ(buf.data().string_view(), "hello world");
}

TEST(FlatBufferTest, PrepareAndCommit) {
    flat_buffer buf;

    auto prepared = buf.prepare(10);
    EXPECT_GE(prepared.size(), 10u);

    // Write to prepared buffer
    std::memcpy(prepared.data(), "hello", 5);
    buf.commit(5);

    EXPECT_EQ(buf.size(), 5u);
    EXPECT_EQ(buf.data().string_view(), "hello");
}

TEST(FlatBufferTest, Consume) {
    flat_buffer buf;
    buf.write("hello world");

    buf.consume(6);  // Skip "hello "
    EXPECT_EQ(buf.size(), 5u);
    EXPECT_EQ(buf.data().string_view(), "world");
}

TEST(FlatBufferTest, Clear) {
    flat_buffer buf;
    buf.write("hello");
    buf.clear();

    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), 0u);
}

TEST(FlatBufferTest, MultipleWriteConsume) {
    flat_buffer buf;

    // Write "hello"
    buf.write("hello");
    EXPECT_EQ(buf.size(), 5u);

    // Consume "he"
    buf.consume(2);
    EXPECT_EQ(buf.size(), 3u);
    EXPECT_EQ(buf.data().string_view(), "llo");

    // Write " world"
    buf.write(" world");
    EXPECT_EQ(buf.size(), 9u);
    EXPECT_EQ(buf.data().string_view(), "llo world");

    // Consume all
    buf.consume(9);
    EXPECT_TRUE(buf.empty());
}

TEST(FlatBufferTest, ShrinkToFit) {
    flat_buffer buf;

    buf.write("hello");
    buf.consume(3);  // Leave "lo"
    buf.shrink_to_fit();

    EXPECT_EQ(buf.size(), 2u);
    EXPECT_EQ(buf.data().string_view(), "lo");
}

// ============================================================================
// multi_buffer tests
// ============================================================================

TEST(MultiBufferTest, DefaultConstruction) {
    multi_buffer buf;
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), 0u);
}

TEST(MultiBufferTest, PushBackString) {
    multi_buffer buf;
    buf.push_back("hello");
    buf.push_back(" ");
    buf.push_back("world");

    EXPECT_EQ(buf.size(), 11u);
    EXPECT_FALSE(buf.empty());
    EXPECT_EQ(buf.buffers().size(), 3u);
}

TEST(MultiBufferTest, PushBackData) {
    multi_buffer buf;
    const char* data = "test";
    buf.push_back(data, 4);

    EXPECT_EQ(buf.size(), 4u);
    EXPECT_EQ(buf.buffers().size(), 1u);
}

TEST(MultiBufferTest, Clear) {
    multi_buffer buf;
    buf.push_back("hello");
    buf.push_back("world");
    buf.clear();

    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.size(), 0u);
    EXPECT_EQ(buf.buffers().size(), 0u);
}

TEST(MultiBufferTest, Flatten) {
    multi_buffer buf;
    buf.push_back("hello");
    buf.push_back(" ");
    buf.push_back("world");

    auto flat = buf.flatten();
    EXPECT_EQ(flat.size(), 11u);

    std::string result(reinterpret_cast<const char*>(flat.data()), flat.size());
    EXPECT_EQ(result, "hello world");
}

// ============================================================================
// Utility function tests
// ============================================================================

TEST(BufferUtilTest, BufferCopy) {
    char dest[10] = {};
    const_buffer src("hello", 5);

    auto copied = buffer_copy(mutable_buffer(dest, 10), src);
    EXPECT_EQ(copied, 5u);
    EXPECT_STREQ(dest, "hello");
}

TEST(BufferUtilTest, BufferCopyPartial) {
    char dest[3] = {};
    const_buffer src("hello", 5);

    auto copied = buffer_copy(mutable_buffer(dest, 3), src);
    EXPECT_EQ(copied, 3u);
    EXPECT_EQ(std::string(dest, 3), "hel");
}

TEST(BufferUtilTest, BufferFromStringView) {
    std::string_view sv = "hello";
    auto buf = buffer(sv);
    EXPECT_EQ(buf.size(), 5u);
    EXPECT_EQ(buf.string_view(), "hello");
}

TEST(BufferUtilTest, BufferFromVector) {
    std::vector<char> v = {'h', 'e', 'l', 'l', 'o'};

    auto mut_buf = buffer(v);
    EXPECT_EQ(mut_buf.size(), 5u);

    auto const_buf = buffer(static_cast<const std::vector<char>&>(v));
    EXPECT_EQ(const_buf.size(), 5u);
}

TEST(BufferUtilTest, BufferFromString) {
    std::string s = "hello";

    auto mut_buf = buffer(s);
    EXPECT_EQ(mut_buf.size(), 5u);

    auto const_buf = buffer(static_cast<const std::string&>(s));
    EXPECT_EQ(const_buf.size(), 5u);
}

} // namespace
} // namespace mini_http
