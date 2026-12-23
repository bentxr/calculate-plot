// The hash of a frozenset of glyph indices, against Python's (tests/oracle/set_hash.json, written by
// tools/oracle/make_set_hash_oracle.py): it names the font subsets of a PDF file.
#include "support/set_hash.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <fstream>
#include <sstream>

TEST(SetHash, EqualsPythonsFrozensetHash) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/set_hash.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    calculate_plot::support::JsonError error;
    const auto oracle = calculate_plot::support::parseJson(text.str(), &error);
    ASSERT_TRUE(oracle.has_value()) << error.message;
    const auto& cases = *oracle->find("cases");
    ASSERT_GT(cases.size(), 100u);
    for (const auto& c : cases.items()) {
        std::vector<std::uint64_t> values;
        for (const auto& v : c.find("values")->items()) values.push_back(static_cast<std::uint64_t>(v.asNumber()));
        EXPECT_EQ(std::to_string(calculate_plot::support::frozensetHash(values)), c.find("hash")->asString());
    }
}
