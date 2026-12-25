#include "calculate-plot/tables.hpp"
#include "support/c_locale.hpp"
#include "support/pyformat.hpp"
#include "tables/values.hpp"

namespace calculate_plot {

namespace {

void appendField(std::string_view field, std::string* out) {
    if (field.find_first_of(",\"\r\n") == field.npos) {
        out->append(field);
        return;
    }
    *out += '"';
    for (const char c : field) {
        if (c == '"') *out += '"';
        *out += c;
    }
    *out += '"';
}

}  // namespace

std::string writeCsv(const Table& table) {
    const support::CLocale numbersWithPoints;
    const std::vector<std::string> names = table.columnNames();
    std::vector<const Column*> columns;
    std::string out;
    for (const std::string& name : names) {
        if (!columns.empty()) out += ',';
        appendField(name, &out);
        columns.push_back(table.column(name));
    }
    if (!columns.empty()) out += '\n';
    for (std::size_t row = 0; row < table.rows(); ++row) {
        const std::size_t begin = out.size();
        for (std::size_t i = 0; i < columns.size(); ++i) {
            const Column& c = *columns[i];
            if (i > 0) out += ',';
            if (c.missing(row)) continue;
            switch (c.type()) {
            case ColumnType::Integer: out += std::to_string(c.integer(row)); break;
            case ColumnType::Real: out += support::pythonRepr(c.real(row)); break;
            case ColumnType::Boolean: out += c.boolean(row) ? "True" : "False"; break;
            case ColumnType::Text: appendField(c.text(row), &out); break;
            case ColumnType::Time: out += tables::writtenTime(c.time(row)); break;
            }
        }
        if (out.size() == begin) out += "\"\"";  // (an empty line would be no row)
        out += '\n';
    }
    return out;
}

}  // namespace calculate_plot
