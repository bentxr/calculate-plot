// Zip archives. Python's zipfile and this library read each other's: see test_project.cpp.
#include "tables/zip.hpp"

#include <gtest/gtest.h>

#include <random>
#include <string>
#include <vector>

using namespace calculate_plot::tables;

namespace {

std::string archiveOf(const std::vector<std::pair<std::string, std::string>>& entries) {
    ZipWriter w;
    for (const auto& [name, contents] : entries) EXPECT_TRUE(w.add(name, contents));
    return w.finish();
}

std::string whyNot(std::string_view archive) {
    ZipReader r;
    std::string error, contents;
    if (!r.open(archive, &error)) return error;
    return r.read("a", &contents, &error) ? "" : error;
}

std::string with(std::string s, std::size_t at, const std::string& bytes) { return s.replace(at, bytes.size(), bytes); }

}  // namespace

TEST(Zip, RoundTrip) {
    std::mt19937 random(3);
    std::string noise(100000, '\0');
    for (char& c : noise) c = char(random());
    const std::vector<std::pair<std::string, std::string>> entries = {{"a", ""}, {"dir/zeros", std::string(5000000, '\0')}, {"noise", noise}, {"\xc3\xa9", "abc"}};
    const std::string archive = archiveOf(entries);
    EXPECT_LT(archive.size(), 130000u);  // the zeros are compressed, the noise is not made larger
    ZipReader r;
    std::string error;
    ASSERT_TRUE(r.open(archive, &error)) << error;
    for (const auto& [name, contents] : entries) {
        std::string got;
        std::uint64_t size = 0;
        ASSERT_TRUE(r.size(name, &size));
        EXPECT_EQ(size, contents.size());
        ASSERT_TRUE(r.read(name, &got, &error)) << error;
        EXPECT_TRUE(got == contents) << name;
    }
    std::uint64_t size = 0;
    std::string got;
    EXPECT_FALSE(r.size("b", &size));
    EXPECT_FALSE(r.read("b", &got, &error));
    EXPECT_EQ(error, "the archive has no 'b'");
    ASSERT_TRUE(r.open(archiveOf({}), &error));
    EXPECT_EQ(archiveOf(entries), archive);
}

TEST(Zip, WhatIsWrongIsRefused) {
    const std::string archive = archiveOf({{"a", "some text, some text, some text"}});
    EXPECT_EQ(whyNot(archive), "");
    EXPECT_EQ(whyNot("a comment before" + archive), "the archive is damaged");
    EXPECT_EQ(whyNot(""), "this is not a zip archive");
    EXPECT_EQ(whyNot("PK"), "this is not a zip archive");
    EXPECT_EQ(whyNot(std::string(1000, 'x')), "this is not a zip archive");
    EXPECT_EQ(whyNot(std::string(200000, 'x')), "this is not a zip archive");  // (longer than the longest comment)
    const std::size_t directory = archive.find("PK\x01\x02"), end = archive.find("PK\x05\x06");
    EXPECT_EQ(whyNot(with(archive, 31, "\x7f")), "'a' in the archive is damaged");
    EXPECT_EQ(whyNot(with(archive, directory + 16, "xx")), "'a' in the archive is damaged");  // the checksum
    EXPECT_EQ(whyNot(with(archive, directory + 20, "\x30")), "the archive is damaged");  // the compressed size
    EXPECT_EQ(whyNot(with(archive, directory + 24, "\x05")), "'a' in the archive is damaged");  // the size
    EXPECT_EQ(whyNot(with(archive, directory + 24, "\x50")), "'a' in the archive is damaged");
    EXPECT_EQ(whyNot(with(archive, directory + 24, "\xff\xff\xff\x7f")), "the archive holds too much");
    EXPECT_EQ(whyNot(with(archive, directory + 8, "\x01")), "the archive is encrypted");
    EXPECT_EQ(whyNot(with(archive, directory + 10, "\x0c")), "'a' in the archive is compressed in a way that is not supported");
    EXPECT_EQ(whyNot(with(archive, end + 4, "\x01")), "the archive is one of several parts");
    const std::string two = archiveOf({{"a", "1"}, {"b", "2"}});
    EXPECT_EQ(whyNot(with(two, two.rfind("b"), "a")), "the archive has two entries 'a'");
}

// No part of a damaged archive makes the reader read outside of it (under a sanitizer), or stop
TEST(Zip, DamagedArchives) {
    const std::string archive = archiveOf({{"a", "some text, some text, some text"}, {"b", "x"}});
    for (std::size_t length = 0; length < archive.size(); ++length) EXPECT_NE(whyNot(std::string(archive, 0, length)), "") << length;
    std::mt19937 random(5);
    for (int i = 0; i < 20000; ++i) {
        std::string s = archive;
        for (int k = 0; k < 1 + i % 3; ++k) s[random() % s.size()] = i % 2 ? char(random()) : "\xff\x7f\x80\x01"[random() % 5];
        whyNot(s);
    }
}
