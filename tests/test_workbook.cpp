// Excel workbooks: the values that openpyxl reads (tools/oracle/make_workbook_oracle.py), and what it does not write or read.
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "tables/zip.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

using namespace calculate_plot;
using support::Json;

namespace {

const std::string kOracle = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/workbooks/";

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

// A cell as openpyxl gave it, written as valueText does, by the type of the column it is in
std::string said(const Json& v, ColumnType type) {
    if (v.isNull()) return "";
    if (v.isBool()) return v.asBool() ? "True" : "False";
    if (v.isString()) return v.asString();
    if (const Json* time = v.find("time")) {
        std::string s = time->asString();
        if (s.size() > 19) s.resize(23);  // to the millisecond
        while (s.size() > 19 && (s.back() == '0' || s.back() == '.')) s.pop_back();
        Column c(ColumnType::Text), none(ColumnType::Time);
        c.appendText(s);
        Unconverted left;
        return valueText(*convertColumn(c, ColumnType::Time, &left), 0);
    }
    Column c(type);
    const double number = std::strtod(v.find("number")->asString().c_str(), nullptr);
    if (type == ColumnType::Integer) c.appendInteger(std::int64_t(number));
    else c.appendReal(number);
    return valueText(c, 0);
}

std::vector<TableInFile> tablesOf(const std::string& bytes, const ReadOptions& options = {}) {
    std::string error;
    const auto out = tablesIn(bytes, options, &error);
    EXPECT_TRUE(out.has_value()) << error;
    return out.value_or(std::vector<TableInFile>());
}
Table read(const std::string& bytes, std::size_t which = 0, const ReadOptions& options = {}, std::vector<ImportNote>* notes = nullptr) {
    std::string error;
    std::vector<ImportNote> none;
    const auto out = readTableIn(bytes, which, options, notes ? notes : &none, &error);
    EXPECT_TRUE(out.has_value()) << error;
    return out.value_or(Table());
}
std::string refusal(const std::string& bytes) {
    std::string error;
    EXPECT_FALSE(tablesIn(bytes, {}, &error));
    std::vector<ImportNote> none;
    std::string again;
    EXPECT_FALSE(readTableIn(bytes, 0, {}, &none, &again));
    return error;
}

// The table's column as texts, one after another
std::string column(const Table& t, const std::string& name) {
    const Column* c = t.column(name);
    if (!c) return "no such column";
    std::string out;
    for (std::size_t i = 0; i < c->size(); ++i) out += (i ? "|" : "") + (c->missing(i) ? "-" : valueText(*c, i));
    return out;
}

// A workbook with these rows, and what else Excel writes: shared texts and styles (1 a date, 2 a duration, 3 its own date)
std::string workbook(const std::string& rows, const std::string& properties = "", const std::string& changed = "", const std::string& contents = "") {
    const std::string main = "xmlns='http://purl.oclc.org/ooxml/spreadsheetml/main'";  // (the strict variant's)
    const std::vector<std::pair<std::string, std::string>> parts = {
        {"[Content_Types].xml", "<Types/>"},
        {"_rels/.rels", "<Relationships xmlns='x'><Relationship Id='a' Type='http://x/officeDocument' Target='xl/workbook.xml'/></Relationships>"},
        {"xl/workbook.xml", "<workbook " + main + " xmlns:r='http://x/r'><workbookPr " + properties + "/><sheets><sheet name='One' sheetId='1' r:id='r1'/></sheets></workbook>"},
        {"xl/_rels/workbook.xml.rels", "<Relationships xmlns='x'><Relationship Id='r1' Type='http://x/worksheet' Target='sheets/../sheets/./1.xml'/><Relationship Id='r2' Type='http://x/styles' "
                                       "Target='styles.xml'/><Relationship Id='r3' Type='http://x/sharedStrings' Target='/xl/shared.xml'/></Relationships>"},
        {"xl/styles.xml", "<styleSheet " + main + "><numFmts><numFmt numFmtId='164' formatCode='[$-409]d\\-mmm;@'/></numFmts><cellStyleXfs><xf numFmtId='14'/></cellStyleXfs>"
                          "<cellXfs><xf numFmtId='0'/><xf numFmtId='14'/><xf numFmtId='46'/><xf numFmtId='164'/></cellXfs><dxfs/></styleSheet>"},
        {"xl/shared.xml", "<sst " + main + "><si><t>a</t></si><si><r><t>b</t></r><r><t xml:space='preserve'> c</t></r><rPh><t>aloud</t></rPh></si><si><t/></si><si><t>x_x000D__x0041_ _x_ _x00aA__x0080__x9Ff9__x1gF0_</t></si></sst>"},
        {"xl/sheets/1.xml", "<worksheet " + main + "><dimension ref='A1:B3'/><sheetData>" + rows + "</sheetData><other><row r='9'><c><v>1</v></c></row></other></worksheet>"}};
    tables::ZipWriter w;
    for (const auto& [name, text] : parts)
        if (name != changed) w.add(name, text);
        else if (!contents.empty()) w.add(name, contents);
    return w.finish();
}

}  // namespace

TEST(Workbooks, WhatOpenpyxlReads) {
    support::JsonError error;
    const auto all = support::parseJson(readFile(kOracle + "workbooks.json"), &error);
    ASSERT_TRUE(all);
    for (const char* name : {"plain", "rich"}) {
        const std::string bytes = readFile(kOracle + name + ".xlsx");
        EXPECT_TRUE(holdsTables(bytes));
        ReadOptions noNames;
        noNames.header = false;
        const auto tables = tablesOf(bytes);
        const std::vector<Json>& sheets = all->find(name)->items();
        ASSERT_EQ(tables.size(), sheets.size()) << name;
        for (std::size_t s = 0; s < sheets.size(); ++s) {
            EXPECT_EQ(tables[s].name, sheets[s].find("name")->asString());
            EXPECT_EQ(tables[s].hidden, sheets[s].find("state")->asString() != "visible");
            // the rows and the columns that have something
            std::vector<const Json*> rows;
            std::vector<std::size_t> places;
            for (const Json& row : sheets[s].find("rows")->items())
                if (std::any_of(row.items().begin(), row.items().end(), [](const Json& v) { return !v.isNull(); })) rows.push_back(&row);
            for (std::size_t c = 0; !rows.empty() && c < rows[0]->items().size(); ++c)
                if (std::any_of(rows.begin(), rows.end(), [&](const Json* row) { return !row->items()[c].isNull(); })) places.push_back(c);
            const Table t = read(bytes, s);
            const std::size_t first = tables[s].header ? 1 : 0;
            ASSERT_EQ(t.columnNames().size(), places.size()) << name << s;
            ASSERT_EQ(t.rows(), rows.size() - (rows.empty() ? 0 : first)) << name << s;
            for (std::size_t c = 0; c < places.size(); ++c) {
                const std::string columnName = t.columnNames()[c];
                if (first == 1) {
                    EXPECT_EQ(columnName, said(rows[0]->items()[places[c]], ColumnType::Text));
                }
                const Column& got = *t.column(columnName);
                for (std::size_t r = 0; r < t.rows(); ++r) {
                    const Json& want = rows[r + first]->items()[places[c]];
                    ASSERT_EQ(got.missing(r), want.isNull()) << columnName << " " << r;
                    const ColumnType type = got.type() == ColumnType::Text ? ColumnType::Integer : got.type();
                    ASSERT_EQ(valueText(got, r), said(want, type)) << columnName << " " << r;
                }
            }
            EXPECT_EQ(tables[s].sample.columnNames(), t.columnNames());
            EXPECT_EQ(tables[s].sample.rows(), t.rows());
            EXPECT_FALSE(tables[s].more);
        }
    }
    const Table stars = read(readFile(kOracle + "plain.xlsx"));
    EXPECT_EQ(stars.name, "stars & more");
    using T = ColumnType;
    const std::vector<std::pair<std::string, T>> types = {{"id", T::Integer}, {"flux", T::Real}, {"ok", T::Boolean}, {"seen", T::Time}, {"name", T::Text}, {"code", T::Text}, {"n", T::Real}};
    for (const auto& [name, type] : types) EXPECT_EQ(stars.column(name)->type(), type) << name;
}

TEST(Workbooks, DatesOfBothSystems) {
    support::JsonError error;
    const auto all = support::parseJson(readFile(kOracle + "workbooks.json"), &error);
    ASSERT_TRUE(all);
    for (const char* name : {"dates1900", "dates1904"}) {
        const Table t = read(readFile(kOracle + name + ".xlsx"));
        const std::vector<Json>& rows = (*all).find(name)->items()[0].find("rows")->items();
        ASSERT_EQ(t.rows() + 1, rows.size());
        ASSERT_EQ(t.column("formatted")->type(), ColumnType::Time);
        EXPECT_EQ(t.column("duration")->type(), ColumnType::Real);  // elapsed times are numbers
        EXPECT_EQ(t.column("time")->type(), ColumnType::Real);      // and so are times without a day
        for (std::size_t r = 0; r < t.rows(); ++r) {
            const std::vector<Json>& want = rows[r + 1].items();
            EXPECT_EQ(valueText(*t.column("formatted"), r), said(want[1], ColumnType::Time)) << name << " " << r << " " << t.column("days")->real(r);
            EXPECT_EQ(t.column("duration")->real(r), t.column("days")->real(r));
        }
    }
}

TEST(Workbooks, AsExcelWritesThem) {
    const std::string bytes = workbook("<row r='1'><c r='A1' t='s'><v>0</v></c><c r='B1' t='s'><v>1</v></c><c r='D1' t='s'><v>3</v></c></row>"
                                       "<row r='3'><c r='A3' s='1'><v>45000.5</v></c><c r='B3'><v>1</v></c><c r='D3' t='s'><v>2</v></c></row>"
                                       "<row><c s='3'><v>45001</v></c><c s='2'><f>1+1</f><v>2</v></c><c/><c t='str'><v>z</v></c></row>");
    const auto tables = tablesOf(bytes);
    ASSERT_EQ(tables.size(), 1u);
    EXPECT_EQ(tables[0].name, "One");
    EXPECT_TRUE(tables[0].header);
    const Table t = read(bytes);
    EXPECT_EQ(t.columnNames(), (std::vector<std::string>{"a", "b c", "x\rA _x_ \xC2\xAA\xC2\x80\xE9\xBF\xB9_x1gF0_"}));  // without how it is read aloud
    EXPECT_EQ(column(t, "a"), "2023-03-15T12:00:00|2023-03-16");
    EXPECT_EQ(column(t, "b c"), "1|2");
    EXPECT_EQ(column(t, "x\rA _x_ \xC2\xAA\xC2\x80\xE9\xBF\xB9_x1gF0_"), "-|z");  // an empty text is none
    EXPECT_EQ(column(read(workbook("<row><c s='1'><v>0.5</v></c></row><row><c s='1'><v>1</v></c></row>", "date1904='1'")), "column 1"), "1904-01-01T12:00:00|1904-01-02");
    EXPECT_EQ(column(read(workbook("<row><c t='inlineStr'><is><t>b</t><rPh><t>aloud</t></rPh></is></c></row>")), "column 1"), "b");
    EXPECT_EQ(column(read(workbook("<row><c t='d'><v>2026-01-02T03:04:05</v></c></row><row><c t='d'><v>1900-01-05</v></c></row>")), "column 1"), "2026-01-02T03:04:05|1900-01-05");
    // the same in the system of 1904, and around the 29th of February that 1900 did not have
    EXPECT_EQ(column(read(workbook("<row><c t='d'><v>2026-01-02</v></c></row><row><c s='1'><v>1</v></c></row>", "date1904='1'")), "column 1"), "2026-01-02|1904-01-02");
    EXPECT_EQ(column(read(workbook("<row><c t='d'><v>1900-02-28</v></c></row><row><c t='d'><v>1900-03-01</v></c></row>")), "column 1"), "1900-02-28|1900-03-01");
}

TEST(Workbooks, WhatTheCellsSayAndNotWhatTheyLookLike) {
    const auto text = [](const std::string& s) { return "<c t='inlineStr'><is><t>" + s + "</t></is></c>"; };
    const auto number = [](const std::string& s) { return "<c><v>" + s + "</v></c>"; };
    const auto rows = [](const std::vector<std::string>& cells) {
        std::string out;
        for (const std::string& c : cells) out += "<row>" + c + "</row>";
        return workbook(out);
    };
    std::vector<ImportNote> notes;
    EXPECT_EQ(column(read(rows({text("n"), text("007"), text("8")}), 0, {}, &notes), "n"), "007|8");
    EXPECT_TRUE(notes.empty());
    // the texts for a missing value among numbers
    EXPECT_EQ(column(read(rows({text("n"), number("1"), text("NA"), number("2.5")}), 0, {}, &notes), "n"), "1.0|-|2.5");
    EXPECT_TRUE(notes.empty());
    // an error
    Table t = read(rows({text("n"), number("1"), "<c t='e'><v>#DIV/0!</v></c>", number("3")}), 0, {}, &notes);
    EXPECT_EQ(column(t, "n"), "1|-|3");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::Unread);
    EXPECT_EQ(notes[0].example, "#DIV/0!");
    EXPECT_EQ(notes[0].lines, std::vector<std::size_t>{3});
    // one text among numbers
    notes.clear();
    t = read(rows({text("n"), number("1"), number("2"), text("many")}), 0, {}, &notes);
    EXPECT_EQ(column(t, "n"), "1|2|many");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::MixedColumn);
    EXPECT_EQ(notes[0].type, ColumnType::Integer);
    EXPECT_EQ(notes[0].example, "many");
    EXPECT_EQ(notes[0].lines, std::vector<std::size_t>{4});
    // as the caller wants it
    notes.clear();
    ReadOptions chosen;
    chosen.columns = {{ColumnType::Integer, false}};
    t = read(rows({text("n"), number("1"), number("2"), text("many")}), 0, chosen, &notes);
    EXPECT_EQ(column(t, "n"), "1|2|-");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::Unread);
    EXPECT_EQ(notes[0].lines, std::vector<std::size_t>{4});
    chosen = {};
    chosen.header = false;
    EXPECT_EQ(column(read(rows({text("n"), text("1")}), 0, chosen), "column 1"), "n|1");
    chosen.columns = {{std::nullopt, true}};
    EXPECT_EQ(read(workbook("<row><c><v>1</v></c><c><v>2</v></c></row>"), 0, chosen).columnNames(), std::vector<std::string>{"column 2"});
    // a date that nanoseconds do not hold
    notes.clear();
    EXPECT_EQ(column(read(workbook("<row><c s='1'><v>2958465</v></c></row><row><c s='1'><v>61</v></c></row>"), 0, {}, &notes), "column 1"), "-|1900-03-01");
    EXPECT_EQ(notes.size(), 1u);
}

TEST(Workbooks, ManyRows) {
    std::string rows;
    for (int i = 0; i < 20000; ++i) rows += "<row r='" + std::to_string(2 * i + 1) + "'><c r='C1'><v>" + std::to_string(i) + "</v></c></row>";
    const std::string bytes = workbook(rows);
    const auto tables = tablesOf(bytes);
    EXPECT_EQ(tables[0].sample.rows(), 200u);
    EXPECT_TRUE(tables[0].more);
    // under a row of names the sample is as long as it may be, and there is more all the same
    const auto named = tablesOf(workbook("<row r='1'><c r='C1' t='inlineStr'><is><t>n</t></is></c></row>" + rows.substr(rows.find("<row r='3'"))));
    EXPECT_EQ(named[0].sample.columnNames(), std::vector<std::string>{"n"});
    EXPECT_EQ(named[0].sample.rows(), 200u);
    EXPECT_TRUE(named[0].more);
    int calls = 0;
    ReadOptions options;
    options.progress = [&](double done) { return ++calls, done > 0 && done <= 1; };
    const Table t = read(bytes, 0, options);
    EXPECT_EQ(t.rows(), 20000u);
    EXPECT_EQ(t.column("column 1")->integer(19999), 19999);
    EXPECT_EQ(calls, 4);
    options.progress = [](double) { return false; };
    std::vector<ImportNote> none;
    std::string error = "x";
    EXPECT_FALSE(readTableIn(bytes, 0, options, &none, &error));
    EXPECT_EQ(error, "");
}

TEST(Workbooks, WhatIsWrongIsRefused) {
    EXPECT_FALSE(holdsTables("a,b\n1,2\n"));
    std::string error;
    EXPECT_FALSE(holdsTables(writeProject(Project(), &error)));
    EXPECT_TRUE(holdsTables("\xD0\xCF\x11\xE0 and more"));
    EXPECT_EQ(refusal("\xD0\xCF\x11\xE0 and more"), "this workbook has a password, or is of an old kind (.xls): save it as .xlsx without a password");
    const std::string row = "<row><c><v>1</v></c></row>";
    EXPECT_EQ(column(read(workbook(row)), "column 1"), "1");
    EXPECT_EQ(refusal(workbook(row, "", "_rels/.rels")), "this is not a workbook (the archive has no '_rels/.rels')");
    EXPECT_EQ(refusal(workbook(row, "", "xl/sheets/1.xml")), "this workbook is damaged: the archive has no 'xl/sheets/1.xml'");
    EXPECT_EQ(refusal(workbook(row, "", "xl/workbook.xml", "<a>")), "this workbook is damaged: xl/workbook.xml, line 1: no element found");
    EXPECT_EQ(refusal(workbook(row, "", "xl/workbook.xml", "<document/>")), "this is not a workbook");
    EXPECT_EQ(refusal(workbook(row, "", "xl/workbook.xml", "<workbook/>")), "this workbook has no sheets of cells");
    EXPECT_EQ(refusal(workbook("<row><c></row>")), "this workbook is damaged: xl/sheets/1.xml, line 1: mismatched tag");
    // cells that say nonsense are none, and nothing else goes with them
    EXPECT_EQ(column(read(workbook("<row r='-4'><c r='ZZZZ9' s='77'><v>1</v></c><c t='s'><v>99</v></c><c t='s'><v>-1</v></c><c><v>one</v></c></row>")), "column 1"), "1");
    // many columns in as many rows
    std::string wide = "<row>";
    for (int i = 0; i < 16384; ++i) wide += "<c><v>1</v></c>";
    wide += "</row>";
    for (int i = 0; i < 17000; ++i) wide += "<row><c><v>1</v></c></row>";
    std::vector<ImportNote> none;
    EXPECT_FALSE(readTableIn(workbook(wide), 0, {}, &none, &error));
    EXPECT_EQ(error, "the sheet 'One' is too large");
}
