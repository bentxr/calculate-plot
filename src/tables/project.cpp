// Project files: a zip archive with
//   document.json      {"format": "calculate-plot project", "version": 1, "tables": [{"name", "rows", "columns": [{"name",
//                      "type": "integer" | "real" | "boolean" | "text" | "time", "unit", "description", "missing": whether any
//                      row is, "expression": of a derived column only}], "subsets": [{"name", "expression"}, or without "expression" when it has a file],
//                      "parameters": [{"name", "value", "unit", "description"}], of a table that has any}],
//                      "figures": [{"name"}]}
//   tables/T/column-C  if any row is missing, a bit for each row, the first the lowest of its byte, 0 where missing; then the
//                      values, little-endian: 8 bytes each (a time's are nanoseconds since 1970), a byte for a boolean, and for
//                      texts where each one ends, 8 bytes, and then their bytes, UTF-8
//   tables/T/subset-S  of rows given one by one: a bit for each, 1 where it is in the subset
//   figures/F.json     the figure file
//   application        the application's own, when it has any
// T, C, S and F count from 0.
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "support/json_writer.hpp"
#include "tables/table_maker.hpp"
#include "tables/text_file.hpp"
#include "tables/zip.hpp"

#include <algorithm>
#include <cstring>

namespace calculate_plot {

namespace {

using support::Json;

const char* const kFormat = "calculate-plot project";
constexpr std::pair<const char*, ColumnType> kTypes[] = {
    {"integer", ColumnType::Integer}, {"real", ColumnType::Real}, {"boolean", ColumnType::Boolean}, {"text", ColumnType::Text}, {"time", ColumnType::Time}};

std::string tablePath(std::size_t table, const char* what, std::size_t number) { return "tables/" + std::to_string(table) + "/" + what + std::to_string(number); }
std::string figurePath(std::size_t figure) { return "figures/" + std::to_string(figure) + ".json"; }

void putNumber(std::string* out, std::uint64_t v) {
    char bytes[8];
    for (int i = 0; i < 8; ++i) bytes[i] = char(v >> (8 * i));
    out->append(bytes, 8);
}

std::uint64_t numberAt(std::string_view s, std::size_t at) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < 8; ++i) v |= std::uint64_t(static_cast<unsigned char>(s[at + i])) << (8 * i);
    return v;
}

std::size_t bytesOfBits(std::size_t count) { return (count + 7) / 8; }
bool bitAt(std::string_view s, std::size_t i) { return static_cast<unsigned char>(s[i / 8]) >> (i % 8) & 1; }
template <typename Bit> std::string bits(std::size_t count, const Bit& bit) {
    std::string out(bytesOfBits(count), '\0');
    for (std::size_t i = 0; i < count; ++i)
        if (bit(i)) out[i / 8] = char(static_cast<unsigned char>(out[i / 8]) | 1u << (i % 8));
    return out;
}

std::string bytesOf(const Column& c) {
    std::string out;
    if (c.missingCount() > 0) out = bits(c.size(), [&](std::size_t row) { return !c.missing(row); });
    out.reserve(out.size() + (c.type() == ColumnType::Boolean ? 1 : 8) * c.size());
    std::uint64_t end = 0;
    for (std::size_t row = 0; row < c.size(); ++row) {
        switch (c.type()) {
        case ColumnType::Integer:
        case ColumnType::Time: putNumber(&out, std::uint64_t(c.integer(row))); break;
        case ColumnType::Real: {
            const double v = c.real(row);
            std::uint64_t b = 0;
            std::memcpy(&b, &v, 8);
            putNumber(&out, b);
            break;
        }
        case ColumnType::Boolean: out.push_back(char(c.boolean(row))); break;
        case ColumnType::Text: putNumber(&out, end += c.text(row).size()); break;
        }
    }
    for (std::size_t row = 0; c.type() == ColumnType::Text && row < c.size(); ++row) out += c.text(row);
    return out;
}

// The column of `rows` rows that the bytes hold, or false
bool readColumn(std::string_view s, bool anyMissing, std::size_t rows, Column* c) {
    std::string_view there;
    if (anyMissing) {
        if (s.size() < bytesOfBits(rows)) return false;
        there = s.substr(0, bytesOfBits(rows));
        s.remove_prefix(there.size());
    }
    const std::size_t width = c->type() == ColumnType::Boolean ? 1 : 8;
    if (s.size() / width < rows) return false;
    const std::string_view texts = s.substr(rows * width);
    if (c->type() != ColumnType::Text && !texts.empty()) return false;
    std::uint64_t begin = 0;
    for (std::size_t row = 0; row < rows; ++row) {
        const std::uint64_t v = width == 1 ? static_cast<unsigned char>(s[row]) : numberAt(s, row * 8);
        std::string_view text;
        if (c->type() == ColumnType::Text) {
            if (v < begin || v > texts.size()) return false;
            text = texts.substr(std::size_t(begin), std::size_t(v - begin));
            begin = v;
        }
        if (anyMissing && !bitAt(there, row)) {
            c->appendMissing();
            continue;
        }
        switch (c->type()) {
        case ColumnType::Integer: c->appendInteger(std::int64_t(v)); break;
        case ColumnType::Time: c->appendTime(std::int64_t(v)); break;
        case ColumnType::Real: {
            double real = 0;
            std::memcpy(&real, &v, 8);
            c->appendReal(real);
            break;
        }
        case ColumnType::Boolean:
            if (v > 1) return false;
            c->appendBoolean(v == 1);
            break;
        case ColumnType::Text:
            if (!tables::isUtf8(text)) return false;
            c->appendText(text);
            break;
        }
    }
    return c->type() != ColumnType::Text || begin == texts.size();
}

const std::string* stringIn(const Json& object, const char* key) {
    const Json* v = object.find(key);
    return v && v->isString() ? &v->asString() : nullptr;
}

const std::vector<Json>* listIn(const Json& object, const char* key) {
    const Json* v = object.find(key);
    return v && v->isArray() ? &v->items() : nullptr;
}

class Reader {
public:
    std::optional<Project> read(std::string_view bytes, std::string* error) {
        std::string why, document;
        if (!archive_.open(bytes, &why) || !archive_.read("document.json", &document, &why)) return *error = "this is not a project file (" + why + ")", std::nullopt;
        const auto json = support::parseJson(document, nullptr);
        Project project;
        if (!json) why = damaged("document.json");
        else if (const std::string* format = stringIn(*json, "format"); !format || *format != kFormat) why = "this is not a project file (document.json does not say so)";
        else if (const Json* version = json->find("version"); !version || !version->isInteger() || version->asInteger() != 1) why = "this project file was written by a newer version";
        else if (contents(*json, &project)) return project;
        else why = damaged(why_);
        return *error = why, std::nullopt;
    }

private:
    tables::ZipReader archive_;
    std::string why_;

    static std::string damaged(const std::string& what) { return "this project file is damaged: " + what; }
    bool fail(const std::string& what) { return why_ = what, false; }

    bool contents(const Json& document, Project* project) {
        const std::vector<Json>*tables = listIn(document, "tables"), *figures = listIn(document, "figures");
        if (!tables || !figures) return fail("document.json");
        for (std::size_t i = 0; i < tables->size(); ++i) {
            project->tables.emplace_back();
            if (!table((*tables)[i], i, &project->tables.back())) return false;
        }
        for (std::size_t i = 0; i < figures->size(); ++i) {
            const std::string* name = stringIn((*figures)[i], "name");
            if (!name) return fail("document.json");
            project->figures.push_back({*name, ""});
            if (!archive_.read(figurePath(i), &project->figures.back().file, &why_)) return false;
        }
        std::uint64_t size = 0;
        return !archive_.size("application", &size) || archive_.read("application", &project->application, &why_);
    }

    bool table(const Json& described, std::size_t number, Table* t) {
        const std::string* name = stringIn(described, "name");
        const Json* rowCount = described.find("rows");
        const std::vector<Json>*columns = listIn(described, "columns"), *subsets = listIn(described, "subsets");
        // (each row takes at least a byte, and there is no more than kMostInArchive in the whole)
        if (!name || !columns || !subsets || !rowCount || !rowCount->isInteger() || rowCount->numberText().size() > 10 || rowCount->asInteger() < 0 ||
            std::uint64_t(rowCount->asInteger()) > tables::kMostInArchive || (columns->empty() && rowCount->asInteger() != 0))
            return fail("document.json");
        t->name = *name;
        if (const Json* parameters = described.find("parameters")) {
            if (!parameters->isArray()) return fail("document.json");
            for (const Json& p : parameters->items()) {
                const std::string *parameter = stringIn(p, "name"), *value = stringIn(p, "value"), *unit = stringIn(p, "unit"), *description = stringIn(p, "description");
                if (!parameter || !value || !unit || !description) return fail("document.json");
                t->parameters.push_back({*parameter, *value, *unit, *description});
            }
        }
        const std::size_t rows = std::size_t(rowCount->asInteger());
        std::string bytes, why;
        for (std::size_t i = 0; i < columns->size(); ++i) {
            const Json& c = (*columns)[i];
            const std::string *columnName = stringIn(c, "name"), *typeName = stringIn(c, "type"), *unit = stringIn(c, "unit"), *description = stringIn(c, "description");
            const Json* missing = c.find("missing");
            const auto type = std::find_if(std::begin(kTypes), std::end(kTypes), [&](const auto& k) { return typeName && *typeName == k.first; });
            if (!columnName || type == std::end(kTypes) || !unit || !description || !missing || !missing->isBool()) return fail("document.json");
            if (!archive_.read(tablePath(number, "column-", i), &bytes, &why_)) return false;
            Column column(type->second);
            column.unit = *unit;
            column.description = *description;
            const std::string which = "column '" + *columnName + "' of table '" + *name + "'";
            if (!readColumn(bytes, missing->asBool(), rows, &column)) return fail(which);
            if (!t->addColumn(*columnName, std::move(column), &why)) return fail(which + ": " + why);
        }
        for (std::size_t i = 0; i < subsets->size(); ++i) {
            const std::string *subsetName = stringIn((*subsets)[i], "name"), *expression = stringIn((*subsets)[i], "expression");
            if (!subsetName) return fail("document.json");
            const std::string which = "subset '" + *subsetName + "' of table '" + *name + "'";
            ExpressionError refused;
            if (expression) {
                if (!t->addSubset(*subsetName, *expression, &refused)) return fail(which + ": " + refused.message);
                continue;
            }
            if (!archive_.read(tablePath(number, "subset-", i), &bytes, &why_)) return false;
            if (bytes.size() != bytesOfBits(rows)) return fail(which);
            std::vector<bool> mask(rows);
            for (std::size_t row = 0; row < rows; ++row) mask[row] = bitAt(bytes, row);
            if (!t->addSubset(*subsetName, mask, &refused)) return fail(which + ": " + refused.message);
        }
        // Now that all they may use is there. The values are those of the file: they were computed when it was written.
        TableMaker maker(t);
        for (std::size_t i = 0; i < columns->size(); ++i) {
            const Json* expression = (*columns)[i].find("expression");
            if (!expression) continue;
            if (!expression->isString() || expression->asString().empty()) return fail("document.json");
            const std::string& columnName = (*columns)[i].find("name")->asString();
            if (!maker.setMade(columnName, expression->asString(), &why)) return fail("column '" + columnName + "' of table '" + *name + "': " + why);
        }
        return maker.checkOrder(&why) || fail("table '" + *name + "': " + why);
    }
};

}  // namespace

std::string writeProject(const Project& project, std::string* error) {
    tables::ZipWriter archive;
    bool fits = true;
    std::vector<Json> tables, figures;
    for (std::size_t i = 0; i < project.tables.size(); ++i) {
        const Table& t = project.tables[i];
        std::vector<Json> columns, subsets;
        for (const std::string& name : t.columnNames()) {
            const Column& c = *t.column(name);
            const auto type = std::find_if(std::begin(kTypes), std::end(kTypes), [&](const auto& k) { return k.second == c.type(); });
            fits = fits && archive.add(tablePath(i, "column-", columns.size()), bytesOf(c));
            std::vector<std::pair<std::string, Json>> described = {{"name", Json::string(name)}, {"type", Json::string(type->first)}, {"unit", Json::string(c.unit)},
                                                                   {"description", Json::string(c.description)}, {"missing", Json::boolean(c.missingCount() > 0)}};
            if (const std::string expression = t.columnExpression(name); !expression.empty()) described.emplace_back("expression", Json::string(expression));
            columns.push_back(Json::object(std::move(described)));
        }
        for (const std::string& name : t.subsetNames()) {
            const Subset& s = *t.subset(name);
            std::vector<std::pair<std::string, Json>> described = {{"name", Json::string(name)}};
            if (!s.expression.empty()) described.emplace_back("expression", Json::string(s.expression));
            else fits = fits && archive.add(tablePath(i, "subset-", subsets.size()), bits(s.rows.size(), [&](std::size_t row) { return bool(s.rows[row]); }));
            subsets.push_back(Json::object(std::move(described)));
        }
        std::vector<std::pair<std::string, Json>> described = {{"name", Json::string(t.name)}, {"rows", Json::integer((long long)t.rows())}, {"columns", Json::array(std::move(columns))},
                                                               {"subsets", Json::array(std::move(subsets))}};
        std::vector<Json> parameters;
        for (const Parameter& p : t.parameters)
            parameters.push_back(Json::object({{"name", Json::string(p.name)}, {"value", Json::string(p.value)}, {"unit", Json::string(p.unit)}, {"description", Json::string(p.description)}}));
        if (!parameters.empty()) described.emplace_back("parameters", Json::array(std::move(parameters)));
        tables.push_back(Json::object(std::move(described)));
    }
    for (const Project::Figure& f : project.figures) {
        fits = fits && archive.add(figurePath(figures.size()), f.file);
        figures.push_back(Json::object({{"name", Json::string(f.name)}}));
    }
    if (!project.application.empty()) fits = fits && archive.add("application", project.application);
    const Json document = Json::object({{"format", Json::string(kFormat)}, {"version", Json::integer(1)}, {"tables", Json::array(std::move(tables))},
                                        {"figures", Json::array(std::move(figures))}});
    fits = fits && archive.add("document.json", support::toJsonText(document));
    if (!fits) return *error = "the project is too large for a project file", std::string();
    error->clear();
    return archive.finish();
}

std::optional<Project> readProject(std::string_view bytes, std::string* error) { return Reader().read(bytes, error); }

}  // namespace calculate_plot
