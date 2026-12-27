// Tables made of others: one after another, joined by equal values, and matched by distance: against a comparison of every row
// with every other, and on the sky against astropy (tools/oracle/make_match_oracle.py).
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <chrono>
#include <limits>
#include <random>
#include <set>
#include <sstream>

using namespace calculate_plot;
using support::Json;
using By = Matching::By;
using Pairs = Matching::Pairs;
using Rows = Matching::Rows;

namespace {

Table table(const std::string& name, const std::string& csv) {
    Table t = readText(csv, TextFormat(), nullptr);
    t.name = name;
    return t;
}
std::string csvOf(const std::optional<Table>& t) { return t ? writeCsv(*t) : "nothing"; }

Column reals(const std::vector<double>& values) {
    Column c(ColumnType::Real);
    for (const double v : values) c.appendReal(v);
    return c;
}
Table points(const std::vector<std::pair<std::string, std::vector<double>>>& columns) {
    Table t;
    std::string error;
    for (const auto& [name, values] : columns) EXPECT_TRUE(t.addColumn(name, reals(values), &error)) << error;
    return t;
}
Matching by(By what, std::vector<std::string> first, std::vector<std::string> second, std::vector<double> tolerance = {}, Pairs pairs = Pairs::All, Rows rows = Rows::Matched) {
    Matching m;
    m.by = what, m.first = std::move(first), m.second = std::move(second), m.tolerance = std::move(tolerance), m.pairs = pairs, m.rows = rows;
    return m;
}
std::string refusal(const Table& a, const Table& b, const Matching& m) {
    std::string error = "nothing was said";
    EXPECT_FALSE(matchRows(a, b, m, &error));
    return error;
}
using Row = std::pair<std::size_t, std::size_t>;
std::vector<Row> rowsOf(const Match& m) {
    std::vector<Row> out;
    for (const auto& p : m.pairs) out.emplace_back(p.first, p.second);
    return out;
}

const Table& stars() {
    static const Table t = table("stars", "id,ra,name\n1,10.5,a\n2,20.5,b\n3,30.5,c\n3,31.5,d\n,40.5,e\n");
    return t;
}
const Table& fluxes() {
    static const Table t = table("fluxes", "id,flux\n3.0,30\n1,10\n1,11\n2.5,25\n,99\nnan,98\n7,70\n");
    return t;
}

}  // namespace

TEST(Concatenate, ByNameAndByPlace) {
    const std::vector<Table> tables{table("one", "a,b,when\n1,x,2026-01-01\n2,y,\n"), table("two", "b,a,ok\n7,2.5,true\n")};
    std::vector<std::string> units;
    std::string error;
    auto t = concatenate(tables, false, "", &units, &error);
    EXPECT_EQ(csvOf(t), "a,b,when,ok\n1.0,x,2026-01-01,\n2.0,y,,\n2.5,7,,True\n");
    EXPECT_TRUE(units.empty());
    EXPECT_EQ(csvOf(concatenate(tables, true, "from", &units, &error)), "from,a,b,when\none,1,x,2026-01-01\none,2,y,\ntwo,7,2.5,True\n");
    EXPECT_FALSE(concatenate(tables, false, "a", &units, &error));
    EXPECT_EQ(error, "there is already a column 'a'");
    EXPECT_FALSE(concatenate({}, false, "", &units, &error));
    EXPECT_EQ(error, "there is no table");
}

TEST(Concatenate, UnitsThatDiffer) {
    std::vector<Table> tables{table("one", "a,b\n1,true\n"), table("two", "a,b\n2,5\n")};
    tables[0].describeColumn("a", "Jy", "flux"), tables[1].describeColumn("a", "mJy", "");
    std::vector<std::string> units;
    std::string error;
    const auto t = concatenate(tables, false, "", &units, &error);
    ASSERT_TRUE(t);
    EXPECT_EQ(units, std::vector<std::string>{"a"});
    EXPECT_EQ(t->column("a")->unit, "Jy");
    EXPECT_EQ(t->column("a")->description, "flux");
    EXPECT_EQ(t->column("b")->type(), ColumnType::Integer);  // (a condition is 0 or 1 beside numbers)
}

TEST(Matching, EqualValues) {
    std::string error;
    Matching m = by(By::Values, {"id"}, {"id"});
    EXPECT_EQ(csvOf(matched(stars(), fluxes(), m, &error)), "id_1,ra,name,id_2,flux,group\n1,10.5,a,1.0,10,1\n1,10.5,a,1.0,11,1\n3,30.5,c,3.0,30,2\n3,31.5,d,3.0,30,2\n");
    m.rows = Rows::AllOfBoth;
    EXPECT_EQ(csvOf(matched(stars(), fluxes(), m, &error)), "id_1,ra,name,id_2,flux,group\n1,10.5,a,1.0,10,1\n1,10.5,a,1.0,11,1\n2,20.5,b,,,\n3,30.5,c,3.0,30,2\n3,31.5,d,3.0,30,2\n,40.5,e,,,\n"
                                                            ",,,2.5,25,\n,,,,99,\n,,,nan,98,\n,,,7.0,70,\n");
    m.rows = Rows::OthersOfFirst;
    EXPECT_EQ(csvOf(matched(stars(), fluxes(), m, &error)), "id,ra,name\n2,20.5,b\n,40.5,e\n");
    m.rows = Rows::OthersOfSecond;
    EXPECT_EQ(csvOf(matched(stars(), fluxes(), m, &error)), "id,flux\n2.5,25\n,99\nnan,98\n7.0,70\n");
    m.rows = Rows::AllOfFirst, m.pairs = Pairs::NearestOfFirst;  // the first that is equal
    EXPECT_EQ(csvOf(matched(stars(), fluxes(), m, &error)), "id_1,ra,name,id_2,flux,group\n1,10.5,a,1.0,10,\n2,20.5,b,,,\n3,30.5,c,3.0,30,1\n3,31.5,d,3.0,30,1\n,40.5,e,,,\n");
    m.rows = Rows::Matched, m.pairs = Pairs::Mutual;
    EXPECT_EQ(csvOf(matched(stars(), fluxes(), m, &error)), "id_1,ra,name,id_2,flux\n1,10.5,a,1.0,10\n3,30.5,c,3.0,30\n");
}

// Texts, times, conditions, several columns; whole numbers that reals cannot tell apart
TEST(Matching, EqualValuesOfEveryType) {
    const Table a = table("a", "t,w,o,n\nx,2026-01-01,true,9007199254740993\nx,2026-01-02,true,2\ny,2026-01-01,false,3\n");
    const Table b = table("b", "t,w,o,n\nx,2026-01-01,true,9007199254740992.0\ny,2026-01-01,false,3.0\nx,2026-01-02,false,2.0\n");
    std::string error;
    const auto pairs = [&](std::vector<std::string> names) { return rowsOf(*matchRows(a, b, by(By::Values, names, names), &error)); };
    EXPECT_EQ(pairs({"t"}), (std::vector<Row>{{0, 0}, {0, 2}, {1, 0}, {1, 2}, {2, 1}}));
    EXPECT_EQ(pairs({"t", "w"}), (std::vector<Row>{{0, 0}, {1, 2}, {2, 1}}));
    EXPECT_EQ(pairs({"t", "w", "o"}), (std::vector<Row>{{0, 0}, {2, 1}}));
    EXPECT_EQ(pairs({"n"}), (std::vector<Row>{{1, 2}, {2, 1}}));
    EXPECT_EQ(refusal(a, b, by(By::Values, {"t"}, {"n"})), "'t' and 'n' hold values of different kinds, which are never equal");
}

// Every choice, in 1 to 4 dimensions, against the comparison of all with all
TEST(Matching, DistancesAsWhenAllAreCompared) {
    std::mt19937 random(22);
    const std::vector<std::string> all{"x", "y", "z", "w"};
    for (int round = 0; round < 60; ++round) {
        const std::size_t dimensions = std::size_t(round % 4) + 1, n = 150, m = 120;
        const bool each = round % 3 == 0 && dimensions > 1, errors = round % 5 == 0, coarse = round % 7 == 0;
        const double scale = round % 2 ? 1e6 : 1;
        const auto made = [&](std::size_t rows) {
            std::vector<std::pair<std::string, std::vector<double>>> columns;
            for (std::size_t c = 0; c <= dimensions; ++c) {
                std::uniform_real_distribution<double> value(c == dimensions ? 0 : -2 * scale, 2 * scale);
                columns.push_back({c == dimensions ? "e" : all[c], {}});
                // (coarse ones have many as near as each other)
                for (std::size_t r = 0; r < rows; ++r) columns.back().second.push_back(r % 29 == 28 && c == 0 ? std::nan("") : coarse ? std::round(value(random) / scale) * scale : value(random));
            }
            return points(columns);
        };
        const Table a = made(n), b = made(m);
        Matching how = by(By::Distance, {all.begin(), all.begin() + std::ptrdiff_t(dimensions)}, {all.begin(), all.begin() + std::ptrdiff_t(dimensions)});
        for (std::size_t c = 0; c < (each ? dimensions : 1); ++c) how.tolerance.push_back(scale * (0.2 * double(dimensions) + 0.1 * double(c)));
        if (errors) how.firstError = how.secondError = "e";
        std::vector<std::vector<double>> apart(n, std::vector<double>(m, std::nan("")));
        std::vector<Row> near;
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < m; ++j) {
                double squares = 0;
                for (std::size_t c = 0; c < dimensions; ++c) {
                    const double t = each ? how.tolerance[c] : 1, d = a.column(all[c])->real(i) / t - b.column(all[c])->real(j) / t;
                    squares += d * d;
                }
                const double d = std::sqrt(squares);
                if (d <= (each ? 1 : how.tolerance[0]) && (!errors || d <= a.column("e")->real(i) + b.column("e")->real(j))) apart[i][j] = d, near.emplace_back(i, j);
            }
        ASSERT_GT(near.size(), 5u);
        // the nearest of each row, and the first of two as near
        const auto best = [&](bool first, std::size_t of) {
            std::size_t found = m + n;
            for (std::size_t k = 0; k < (first ? m : n); ++k) {
                const double d = first ? apart[of][k] : apart[k][of];
                if (!std::isnan(d) && (found == m + n || d < (first ? apart[of][found] : apart[found][of]))) found = k;
            }
            return found;
        };
        for (const Pairs pairs : {Pairs::All, Pairs::NearestOfFirst, Pairs::NearestOfSecond, Pairs::Mutual}) {
            std::vector<Row> want;
            for (const auto& [i, j] : near)
                if ((pairs != Pairs::NearestOfFirst && pairs != Pairs::Mutual) || best(true, i) == j)
                    if ((pairs != Pairs::NearestOfSecond && pairs != Pairs::Mutual) || best(false, j) == i) want.emplace_back(i, j);
            how.pairs = pairs;
            std::string error;
            const auto got = matchRows(a, b, how, &error);
            ASSERT_TRUE(got) << error;
            EXPECT_EQ(rowsOf(*got), want) << "round " << round << " pairs " << int(pairs);
            for (const auto& p : got->pairs) EXPECT_NEAR(p.distance, apart[p.first][p.second], 1e-9 * (each ? 1 : scale));
        }
    }
}

TEST(Matching, TheSkyAsAstropyDoes) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/match.json");
    std::stringstream text;
    text << in.rdbuf();
    support::JsonError wrong;
    const auto cases = support::parseJson(text.str(), &wrong);
    ASSERT_TRUE(cases);
    ASSERT_EQ(cases->items().size(), 6u);
    for (const Json& one : cases->items()) {
        SCOPED_TRACE(one.find("name")->asString());
        const auto numbers = [&](const char* name) {
            std::vector<double> out;
            for (const Json& v : one.find(name)->items()) out.push_back(v.asNumber());
            return out;
        };
        const Table a = points({{"ra", numbers("ra")}, {"dec", numbers("dec")}}), b = points({{"ra", numbers("ra2")}, {"dec", numbers("dec2")}});
        std::string error;
        const auto got = matchRows(a, b, by(By::Sky, {"ra", "dec"}, {"ra", "dec"}, {one.find("tolerance")->asNumber()}), &error);
        ASSERT_TRUE(got) << error;
        std::vector<Row> want;
        for (const Json& p : one.find("pairs")->items()) want.emplace_back(std::size_t(p[0].asNumber()), std::size_t(p[1].asNumber()));
        ASSERT_EQ(rowsOf(*got), want);
        const std::vector<double> distances = numbers("distances");
        // (a direction in degrees is known to about 1e-10 seconds of arc)
        for (std::size_t i = 0; i < want.size(); ++i) EXPECT_NEAR(got->pairs[i].distance, distances[i], 1e-9 + 1e-10 * distances[i]);
    }
}

TEST(Matching, SaysHowFarApart) {
    Table a = points({{"ra", {10, 359.9999, 50}}, {"dec", {90, 0, 95}}}), b = points({{"ra", {200, 0.0001}}, {"dec", {89.9999, 0}}});
    std::string error;
    const auto t = matched(a, b, by(By::Sky, {"ra", "dec"}, {"ra", "dec"}, {1}, Pairs::Mutual), &error);
    ASSERT_TRUE(t) << error;
    ASSERT_EQ(t->rows(), 2u);
    EXPECT_NEAR(t->column("separation")->real(0), 0.36, 1e-9);
    EXPECT_NEAR(t->column("separation")->real(1), 0.72, 1e-9);
    EXPECT_EQ(t->column("separation")->unit, "arcsec");
    for (Table* of : {&a, &b}) of->describeColumn("ra", "pc", "");
    EXPECT_EQ(matched(a, b, by(By::Distance, {"ra"}, {"ra"}, {200}), &error)->column("separation")->unit, "pc");
    EXPECT_EQ(matched(a, b, by(By::Distance, {"ra", "dec"}, {"ra", "dec"}, {200}), &error)->column("separation")->unit, "");
}

TEST(Matching, WhatIsRefused) {
    const Table a = table("a", "x,y,t\n1,2,p\n"), b = table("b", "x,y,t\n1,2,p\n");
    EXPECT_EQ(refusal(a, b, by(By::Values, {"q"}, {"x"})), "table 'a' has no column 'q'");
    EXPECT_EQ(refusal(a, b, by(By::Values, {"x"}, {"q"})), "table 'b' has no column 'q'");
    EXPECT_EQ(refusal(a, b, by(By::Values, {}, {})), "a match needs columns, as many of each table");
    EXPECT_EQ(refusal(a, b, by(By::Values, {"x", "y"}, {"x"})), "a match needs columns, as many of each table");
    EXPECT_EQ(refusal(a, b, by(By::Distance, {"x"}, {"t"}, {1})), "'t' does not hold numbers");
    EXPECT_EQ(refusal(a, b, by(By::Distance, {"x"}, {"x"})), "a match needs a tolerance");
    EXPECT_EQ(refusal(a, b, by(By::Distance, {"x"}, {"x"}, {0})), "the tolerance must be greater than 0");
    EXPECT_EQ(refusal(a, b, by(By::Distance, {"x"}, {"x"}, {std::nan("")})), "the tolerance must be greater than 0");
    EXPECT_EQ(refusal(a, b, by(By::Distance, {"x", "y", "x", "y", "x"}, {"x", "y", "x", "y", "x"}, {1})), "a point has 1 to 4 coordinates, not 5");
    EXPECT_EQ(refusal(a, b, by(By::Sky, {"x"}, {"x"}, {1})), "a direction has two columns, right ascension and declination");
    Matching m = by(By::Distance, {"x"}, {"x"}, {1});
    m.firstError = "y";
    EXPECT_EQ(refusal(a, b, m), "the errors of both tables are needed, or none");
    m.secondError = "t";
    EXPECT_EQ(refusal(a, b, m), "'t' does not hold numbers");
    m = by(By::Values, {"x"}, {"x"});
    m.progress = [](double) { return false; };
    EXPECT_EQ(refusal(a, b, m), "");
    // more pairs than fit
    std::vector<double> same(8000, 1);
    EXPECT_EQ(refusal(points({{"x", same}}), points({{"x", same}}), by(By::Values, {"x"}, {"x"})), std::string("more than ") + (sizeof(void*) == 4 ? "10000000" : "50000000") + " pairs match: a smaller tolerance or more columns would leave fewer");
}

// The smallest whole number there is, which a real one tells exactly
TEST(Matching, TheSmallestWholeNumber) {
    Column whole(ColumnType::Integer);
    whole.appendInteger(std::numeric_limits<std::int64_t>::min());
    Table a;
    std::string error;
    ASSERT_TRUE(a.addColumn("x", std::move(whole), &error)) << error;
    const Matching m = by(By::Values, {"x"}, {"x"});
    EXPECT_EQ(rowsOf(*matchRows(a, points({{"x", {-9223372036854775808.0}}}), m, &error)), (std::vector<Row>{{0, 0}}));
    EXPECT_EQ(rowsOf(*matchRows(points({{"x", {-9223372036854775808.0}}}), a, m, &error)), (std::vector<Row>{{0, 0}}));
}

// It says how far it is now and then, not at every row, and stops in the middle when it is told to
TEST(Matching, SaysHowFarItIsAndStops) {
    std::vector<double> x(40000);
    for (std::size_t i = 0; i < x.size(); ++i) x[i] = double(i);
    const Table t = points({{"x", x}});
    Matching m = by(By::Values, {"x"}, {"x"});
    std::vector<double> said;
    m.progress = [&](double done) { return said.push_back(done), true; };
    std::string error;
    EXPECT_EQ(matchRows(t, t, m, &error)->pairs.size(), x.size());
    EXPECT_EQ(said, (std::vector<double>{0.4096, 0.8192, 1}));
    said.clear();
    m.progress = [&](double done) { return said.push_back(done), false; };
    error = "untouched";
    EXPECT_FALSE(matchRows(t, t, m, &error).has_value());
    EXPECT_EQ(error, "");
    EXPECT_EQ(said, (std::vector<double>{0.4096}));
}

TEST(Matching, WithinATable) {
    const Table t = table("t", "x,n\n1,a\n5,b\n1.4,c\n1.8,d\n9,e\n5.1,f\n,g\n");
    std::string error;
    const Matching m = by(By::Distance, {"x"}, {}, {0.5});  // (d is near a through c)
    EXPECT_EQ(csvOf(matchedWithin(t, m, Repeated::Mark, &error)), "x,n,group,group_size\n1.0,a,1,3\n5.0,b,2,2\n1.4,c,1,3\n1.8,d,1,3\n9.0,e,,\n5.1,f,2,2\n,g,,\n");
    EXPECT_EQ(csvOf(matchedWithin(t, m, Repeated::KeepFirst, &error)), "x,n\n1.0,a\n5.0,b\n9.0,e\n,g\n");
    EXPECT_EQ(csvOf(matchedWithin(t, m, Repeated::OnlyAlone, &error)), "x,n\n9.0,e\n,g\n");
    EXPECT_EQ(csvOf(matchedWithin(t, m, Repeated::OnlyGroups, &error)), "x,n,group,group_size\n1.0,a,1,3\n5.0,b,2,2\n1.4,c,1,3\n1.8,d,1,3\n5.1,f,2,2\n");
    EXPECT_EQ(csvOf(matchedWithin(table("t", "k,n\na,1\nb,2\na,3\n"), by(By::Values, {"k"}, {}), Repeated::KeepFirst, &error)), "k,n\na,1\nb,2\n");
}

// A million directions against a million, all over the sky
TEST(Matching, AMillionRowsSoon) {
    std::mt19937_64 random(1);
    std::uniform_real_distribution<double> turn(0, 360), height(-1, 1), off(-1e-4, 1e-4);
    std::vector<double> ra, dec, ra2, dec2;
    const std::size_t n = 1000000;
    for (std::size_t i = 0; i < n; ++i) {
        ra.push_back(turn(random)), dec.push_back(std::asin(height(random)) * 57.29577951308232);
        ra2.push_back(ra.back()), dec2.push_back(std::clamp(dec.back() + off(random), -90.0, 90.0));
    }
    std::string error;
    const auto started = std::chrono::steady_clock::now();
    const auto t = matched(points({{"ra", ra}, {"dec", dec}}), points({{"ra", ra2}, {"dec", dec2}}), by(By::Sky, {"ra", "dec"}, {"ra", "dec"}, {1}, Pairs::NearestOfFirst), &error);
    ASSERT_TRUE(t) << error;
    EXPECT_GE(t->rows(), n);
    std::cout << "a million directions: " << std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count() << " s\n";
}
