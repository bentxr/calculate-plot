// support::pythonSorted against Python's sorted() with NaN among the keys (tests/oracle/python_sort.json, written by
// tools/oracle/make_python_sort_oracle.py)
#include "support/json.hpp"
#include "support/python_sort.hpp"

#include <gtest/gtest.h>

#include <fstream>
#include <limits>
#include <sstream>

using calculate_plot::support::Json;
using calculate_plot::support::pythonSorted;

TEST(PythonSort, TheOrderOfSortedWithNaN) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/python_sort.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    const auto file = calculate_plot::support::parseJson(text.str(), nullptr);
    ASSERT_TRUE(file && file->find("cases"));
    ASSERT_GT(file->find("cases")->size(), 500u);
    for (const Json& c : file->find("cases")->items()) {
        std::vector<double> keys;
        std::vector<std::size_t> order;
        for (const Json& k : c.find("keys")->items()) keys.push_back(k.isNull() ? std::numeric_limits<double>::quiet_NaN() : k.asNumber());
        for (const Json& k : c.find("order")->items()) order.push_back(std::size_t(k.asNumber()));
        EXPECT_EQ(pythonSorted(keys, c.find("reverse")->asBool()), order);
    }
}

TEST(PythonSort, ALongListWithNaNKeepsEveryPlace) {
    std::vector<double> keys(200);
    for (std::size_t i = 0; i < keys.size(); ++i) keys[i] = i % 7 == 0 ? std::numeric_limits<double>::quiet_NaN() : double((i * 37) % 50);
    std::vector<std::size_t> order = pythonSorted(keys, true);
    std::sort(order.begin(), order.end());
    for (std::size_t i = 0; i < keys.size(); ++i) ASSERT_EQ(order[i], i);
}
