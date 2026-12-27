// Files compressed with gzip. The bytes are Python's: gzip.compress(b"a,b\\n1,2\\n", mtime=0).
#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>
#include <zlib.h>

#include <string>

namespace cp = calculate_plot;

namespace {

std::string packed(const std::string& text) {
    z_stream z{};
    EXPECT_EQ(deflateInit2(&z, 6, Z_DEFLATED, 16 + MAX_WBITS, 8, Z_DEFAULT_STRATEGY), Z_OK);
    std::string out(deflateBound(&z, uLong(text.size())), '\0');
    z.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(text.data())), z.avail_in = uInt(text.size());
    z.next_out = reinterpret_cast<Bytef*>(&out[0]), z.avail_out = uInt(out.size());
    EXPECT_EQ(deflate(&z, Z_FINISH), Z_STREAM_END);
    out.resize(z.total_out);
    deflateEnd(&z);
    return out;
}

std::string why(const std::string& bytes, std::size_t most = 1 << 20) {
    std::string error;
    EXPECT_FALSE(cp::decompress(bytes, &error, most));
    return error;
}

}  // namespace

TEST(Gzip, GivesWhatWasCompressed) {
    const char python[] = "\037\213\010\000\000\000\000\000\002\377\113\324\111\342\062\324\061\342\002\000\173\007\227\012\010\000\000\000";
    std::string error;
    const std::string file(python, sizeof python - 1);
    EXPECT_TRUE(cp::isCompressed(file));
    EXPECT_EQ(cp::decompress(file, &error), "a,b\n1,2\n");
    std::string longer;
    for (int i = 0; i < 100000; ++i) longer += std::to_string(i * 7919 % 100003) + "\n";
    EXPECT_EQ(cp::decompress(packed(longer), &error), longer);
    EXPECT_EQ(cp::decompress(packed(""), &error), "");
    EXPECT_EQ(error, "");
}

TEST(Gzip, GivesEveryPart) {
    std::string error;
    EXPECT_EQ(cp::decompress(packed("one ") + packed("") + packed("two"), &error), "one two");
    EXPECT_EQ(cp::decompress(packed("one") + std::string(512, '\0'), &error), "one");  // (a tape's filling)
}

TEST(Gzip, SaysWhatIsWrong) {
    const std::string file = packed("some text that is long enough to be cut in the middle of it");
    for (std::size_t n = 3; n < file.size(); ++n) EXPECT_EQ(why(file.substr(0, n)), "the compressed file is cut short") << n;
    std::string other = file;
    other[file.size() - 6] = char(other[file.size() - 6] ^ 1);  // of the checksum
    EXPECT_EQ(why(other), "the compressed file is damaged");
    EXPECT_EQ(why("a,b\n"), "this is not a file compressed with gzip");
    EXPECT_FALSE(cp::isCompressed("\x1F\x8B"));
    const std::string many = packed(std::string(100000, 'a'));
    std::string error;
    EXPECT_TRUE(cp::decompress(many, &error, 100000));
    EXPECT_EQ(why(many, 99999), "it is too large once decompressed");
    EXPECT_EQ(why(packed("abc") + packed("defg"), 6), "it is too large once decompressed");
}

// The bytes are Python's: zlib.compress(b"a,b\\n1,2\\n")
TEST(Zlib, OneStreamAndNothingAfterIt) {
    const char python[] = "\170\234\113\324\111\342\062\324\061\342\002\000\010\170\001\223";
    const std::string stream(python, sizeof python - 1);
    std::string error;
    EXPECT_EQ(cp::inflateZlib(stream, &error), "a,b\n1,2\n");
    for (std::size_t n = 0; n < stream.size(); ++n) {
        EXPECT_FALSE(cp::inflateZlib(stream.substr(0, n), &error));
        EXPECT_EQ(error, "the compressed data are cut short") << n;
    }
    EXPECT_FALSE(cp::inflateZlib(stream + "x", &error));
    EXPECT_EQ(error, "there is something after the compressed data");
    EXPECT_FALSE(cp::inflateZlib("not zlib", &error));
    EXPECT_EQ(error, "the compressed data are damaged");
    std::string longer;
    for (int i = 0; i < 100000; ++i) longer += std::to_string(i * 7919 % 100003);
    for (const std::string& text : {std::string(), std::string("a"), longer}) EXPECT_EQ(cp::inflateZlib(cp::deflateZlib(text), &error), text);
    EXPECT_LT(cp::deflateZlib(longer).size(), longer.size() / 2);
    // a small stream that would fill the memory
    EXPECT_FALSE(cp::inflateZlib(cp::deflateZlib(std::string(50000000, '0')), &error, 8000000));
    EXPECT_EQ(error, "it is too large once decompressed");
}
