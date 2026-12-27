// Tables made of others: concatenated, joined by equal values, or matched by the distance between points or directions.
#include "calculate-plot/tables.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <numeric>
#include <set>

namespace calculate_plot {

namespace {

// (the browser has 32-bit addresses, and a list that grows is in memory twice)
constexpr std::size_t kMostPairs = sizeof(void*) == 4 ? 10000000 : 50000000, kNone = std::numeric_limits<std::size_t>::max();
constexpr double kDegree = 3.14159265358979323846 / 180, kArcsecond = kDegree / 3600;
constexpr std::size_t kStep = 1 << 14;  // rows between two calls of `progress`

bool isNumber(ColumnType t) { return t == ColumnType::Integer || t == ColumnType::Real; }

// A row of `from`, as a value of the type of `to`
void appendAs(const Column& from, std::size_t row, Column* to) {
    if (from.missing(row)) return to->appendMissing();
    switch (to->type()) {
    case ColumnType::Integer: to->appendInteger(from.type() == ColumnType::Boolean ? from.boolean(row) : from.integer(row)); return;
    case ColumnType::Real: to->appendReal(from.type() == ColumnType::Real ? from.real(row) : from.type() == ColumnType::Boolean ? double(from.boolean(row)) : double(from.integer(row))); return;
    case ColumnType::Boolean: to->appendBoolean(from.boolean(row)); return;
    case ColumnType::Time: to->appendTime(from.time(row)); return;
    case ColumnType::Text: break;
    }
    if (from.type() == ColumnType::Text) to->appendText(from.text(row));
    else to->appendText(valueText(from, row));
}

ColumnType common(ColumnType a, ColumnType b) {
    if (a == b) return a;
    const auto counts = [](ColumnType t) { return isNumber(t) || t == ColumnType::Boolean; };
    if (!counts(a) || !counts(b)) return ColumnType::Text;
    return a == ColumnType::Real || b == ColumnType::Real ? ColumnType::Real : ColumnType::Integer;
}

std::uint64_t mixed(std::uint64_t h, std::uint64_t v) {
    h ^= v + 0x9E3779B97F4A7C15u + (h << 6) + (h >> 2);
    h ^= h >> 30, h *= 0xBF58476D1CE4E5B9u, h ^= h >> 27, h *= 0x94D049BB133111EBu;
    return h ^ (h >> 31);
}

// The rows of each number, one after another, found by it. Rows of other numbers are never given for it.
class Buckets {
public:
    explicit Buckets(std::vector<std::pair<std::uint64_t, std::size_t>> rows) : rows_(std::move(rows)) {
        std::sort(rows_.begin(), rows_.end());
        std::size_t size = 16;
        while (size < rows_.size() * 2) size *= 2;
        slots_.assign(size, kNone);
        for (std::size_t i = 0; i < rows_.size(); ++i) {
            if (i > 0 && rows_[i].first == rows_[i - 1].first) continue;
            std::size_t s = rows_[i].first & (size - 1);
            while (slots_[s] != kNone) s = (s + 1) & (size - 1);
            slots_[s] = i;
        }
    }
    template <class F> void each(std::uint64_t number, const F& give) const {
        for (std::size_t s = number & (slots_.size() - 1); slots_[s] != kNone; s = (s + 1) & (slots_.size() - 1)) {
            if (rows_[slots_[s]].first != number) continue;
            for (std::size_t i = slots_[s]; i < rows_.size() && rows_[i].first == number; ++i) give(rows_[i].second);
            return;
        }
    }

private:
    std::vector<std::pair<std::uint64_t, std::size_t>> rows_;
    std::vector<std::size_t> slots_;
};

using ColumnsOf = std::vector<const Column*>;

std::optional<ColumnsOf> columnsNamed(const Table& t, const std::vector<std::string>& names, std::string* error) {
    ColumnsOf out;
    for (const std::string& name : names) {
        out.push_back(t.column(name));
        if (!out.back()) return *error = "table '" + t.name + "' has no column '" + name + "'", std::nullopt;
    }
    return out;
}

// The rows of two tables that hold equal values
class ByValues {
public:
    ByValues(ColumnsOf first, ColumnsOf second) : first_(std::move(first)), second_(std::move(second)), buckets_(numbers(second_)) {}
    // (whole numbers are equal to real ones exactly, not as rounded to them)
    template <class F> void near(std::size_t row, const F& give) const {
        const auto number = numberOf(first_, row);
        if (!number) return;
        buckets_.each(*number, [&](std::size_t other) {
            for (std::size_t c = 0; c < first_.size(); ++c)
                if (!equal(*first_[c], row, *second_[c], other)) return;
            give(other, 0.0);
        });
    }

private:
    static std::optional<std::int64_t> wholeOf(const Column& c, std::size_t row) {
        if (c.type() == ColumnType::Integer) return c.integer(row);
        const double v = c.real(row);
        return v >= -9223372036854775808.0 && v < 9223372036854775808.0 && v == std::floor(v) ? std::optional(std::int64_t(v)) : std::nullopt;
    }
    static bool equal(const Column& a, std::size_t i, const Column& b, std::size_t j) {
        if (isNumber(a.type())) {
            const auto x = wholeOf(a, i), y = wholeOf(b, j);
            return x || y ? x == y : a.real(i) == b.real(j);
        }
        switch (a.type()) {
        case ColumnType::Boolean: return a.boolean(i) == b.boolean(j);
        case ColumnType::Time: return a.time(i) == b.time(j);
        default: return a.text(i) == b.text(j);
        }
    }
    static std::optional<std::uint64_t> numberOf(const ColumnsOf& columns, std::size_t row) {
        std::uint64_t h = 0;
        for (const Column* c : columns) {
            if (c->missing(row) || (c->type() == ColumnType::Real && std::isnan(c->real(row)))) return std::nullopt;
            std::uint64_t v = 0;
            if (isNumber(c->type())) {
                const auto whole = wholeOf(*c, row);
                const double real = whole ? 0 : c->real(row);
                if (whole) v = std::uint64_t(*whole);
                else std::memcpy(&v, &real, sizeof v);
            } else if (c->type() == ColumnType::Text) {
                v = 14695981039346656037u;
                for (const char byte : c->text(row)) v = (v ^ static_cast<unsigned char>(byte)) * 1099511628211u;
            } else {
                v = c->type() == ColumnType::Boolean ? std::uint64_t(c->boolean(row)) : std::uint64_t(c->time(row));
            }
            h = mixed(h, v);
        }
        return h;
    }
    static std::vector<std::pair<std::uint64_t, std::size_t>> numbers(const ColumnsOf& columns) {
        std::vector<std::pair<std::uint64_t, std::size_t>> out;
        for (std::size_t row = 0; row < columns[0]->size(); ++row)
            if (const auto n = numberOf(columns, row)) out.emplace_back(*n, row);
        return out;
    }

    ColumnsOf first_, second_;
    Buckets buckets_;
};

constexpr int kMostDimensions = 4;
using Point = std::array<double, kMostDimensions>;

struct Points {
    int dimensions = 0;
    std::vector<Point> at;   // NaN where a coordinate has no value; on the sky, the direction as a point of a sphere of radius 1
    std::vector<Point> sky;  // the angles, in radians
    std::vector<double> errors;  // none: the tolerance alone counts
};

double valueOf(const Column& c, std::size_t row) {
    if (c.missing(row)) return std::nan("");
    return c.type() == ColumnType::Integer ? double(c.integer(row)) : c.real(row);
}

Points pointsOf(const ColumnsOf& columns, const Column* errors, bool sky, const std::vector<double>& scale) {
    Points p;
    p.dimensions = sky ? 3 : int(columns.size());
    for (std::size_t row = 0; row < columns[0]->size(); ++row) {
        Point at{};
        if (sky) {
            const double a = valueOf(*columns[0], row) * kDegree, d = valueOf(*columns[1], row) * kDegree;
            p.sky.push_back({a, d});
            at = {std::cos(d) * std::cos(a), std::cos(d) * std::sin(a), std::sin(d)};
            if (!(std::abs(d) <= 90.0000001 * kDegree)) at[0] = std::nan("");  // (there is no such declination)
        } else {
            for (std::size_t c = 0; c < columns.size(); ++c) at[c] = valueOf(*columns[c], row) / scale[c];
        }
        for (int c = 0; c < p.dimensions; ++c)
            if (!std::isfinite(at[std::size_t(c)])) at[0] = std::nan("");
        p.at.push_back(at);
        if (errors) p.errors.push_back(valueOf(*errors, row));
    }
    return p;
}

// The rows of two tables whose points are near. The second's are in cells twice as wide as what is near, so that those near a point are in its cell or
// in the next one on the side where it is, along each axis.
class ByDistance {
public:
    ByDistance(Points first, Points second, double tolerance, bool sky)
        : first_(std::move(first)), second_(std::move(second)), sky_(sky), tolerance_(tolerance), cell_(cellFor()), buckets_(cells()) {}

    template <class F> void near(std::size_t row, const F& give) const {
        const Point& p = first_.at[row];
        if (std::isnan(p[0])) return;
        Point own{}, next{};
        for (int c = 0; c < first_.dimensions; ++c) {
            const double q = p[std::size_t(c)] / cell_, whole = std::floor(q);
            own[std::size_t(c)] = whole, next[std::size_t(c)] = q - whole < 0.5 ? whole - 1 : whole + 1;
        }
        for (unsigned side = 0; side < 1u << first_.dimensions; ++side) {
            Point cell{};
            for (int c = 0; c < first_.dimensions; ++c) cell[std::size_t(c)] = side >> c & 1 ? next[std::size_t(c)] : own[std::size_t(c)];
            buckets_.each(numberOf(cell), [&](std::size_t other) {
                if (cellOf(second_.at[other]) != cell) return;  // (another with the same number)
                const double d = distance(row, other);
                if (!(d <= tolerance_)) return;
                if (!first_.errors.empty() && !(d <= first_.errors[row] + second_.errors[other])) return;
                give(other, d);
            });
        }
    }

private:
    double cellFor() const {
        // (the chord is shorter than its angle; and cells so small that numbers do not tell them apart would be wrong)
        double largest = 0;
        for (const Points* all : {&first_, &second_})
            for (const Point& p : all->at)
                if (!std::isnan(p[0]))
                    for (int c = 0; c < all->dimensions; ++c) largest = std::max(largest, std::abs(p[std::size_t(c)]));
        const double near = sky_ ? std::min(tolerance_ * kArcsecond, 2.0) : tolerance_;
        return std::max(2.0000001 * near, largest * 0x1p-44);
    }
    Point cellOf(const Point& p) const {
        Point cell{};
        for (int c = 0; c < second_.dimensions; ++c) cell[std::size_t(c)] = std::floor(p[std::size_t(c)] / cell_);
        return cell;
    }
    static std::uint64_t numberOf(const Point& cell) {
        std::uint64_t h = 0;
        for (const double c : cell) h = mixed(h, std::uint64_t(std::int64_t(c)));
        return h;
    }
    std::vector<std::pair<std::uint64_t, std::size_t>> cells() const {
        std::vector<std::pair<std::uint64_t, std::size_t>> out;
        for (std::size_t row = 0; row < second_.at.size(); ++row)
            if (!std::isnan(second_.at[row][0])) out.emplace_back(numberOf(cellOf(second_.at[row])), row);
        return out;
    }
    double distance(std::size_t row, std::size_t other) const {
        if (sky_) {  // the haversine formula, in seconds of arc
            const Point &a = first_.sky[row], &b = second_.sky[other];
            const double across = std::sin((b[0] - a[0]) / 2), up = std::sin((b[1] - a[1]) / 2);
            return 2 * std::asin(std::min(1.0, std::sqrt(up * up + std::cos(a[1]) * std::cos(b[1]) * across * across))) / kArcsecond;
        }
        double squares = 0;
        for (int c = 0; c < first_.dimensions; ++c) {
            const double d = first_.at[row][std::size_t(c)] - second_.at[other][std::size_t(c)];
            squares += d * d;
        }
        return first_.dimensions == 1 ? std::abs(first_.at[row][0] - second_.at[other][0]) : std::sqrt(squares);
    }

    Points first_, second_;
    bool sky_;
    double tolerance_, cell_;
    Buckets buckets_;
};

using Pair = Match::Pair;

// The pairs that `rows` finds, of those that are asked for. `within`: of one table, each pair once and none of a row with itself.
template <class Finder> std::optional<Match> find(const Finder& finder, std::size_t firstRows, std::size_t secondRows, const Matching& how, bool within, std::string* error) {
    using Pairs = Matching::Pairs;
    Match out;
    const bool nearest = !within && how.pairs != Pairs::All;
    std::vector<Pair> ofFirst(nearest && how.pairs != Pairs::NearestOfSecond ? firstRows : 0, Pair{kNone, kNone, 0}), ofSecond(nearest && how.pairs != Pairs::NearestOfFirst ? secondRows : 0, Pair{kNone, kNone, 0});
    bool tooMany = false;
    for (std::size_t row = 0; row < firstRows; ++row) {
        const std::size_t before = out.pairs.size();
        finder.near(row, [&](std::size_t other, double d) {
            if (within && other <= row) return;
            if (!nearest) {
                if (out.pairs.size() < kMostPairs) out.pairs.push_back({row, other, d});
                else tooMany = true;
                return;
            }
            // (of two as near, the one of the first row)
            if (!ofFirst.empty())
                if (Pair& p = ofFirst[row]; p.second == kNone || d < p.distance || (d == p.distance && other < p.second)) p = {row, other, d};
            if (!ofSecond.empty())
                if (Pair& p = ofSecond[other]; p.first == kNone || d < p.distance) p = {row, other, d};
        });
        if (tooMany) return *error = "more than " + std::to_string(kMostPairs) + " pairs match: a smaller tolerance or more columns would leave fewer", std::nullopt;
        std::sort(out.pairs.begin() + std::ptrdiff_t(before), out.pairs.end(), [](const Pair& a, const Pair& b) { return a.second < b.second; });
        if (how.progress && (row + 1) % kStep == 0 && !how.progress(double(row + 1) / double(firstRows))) return *error = "", std::nullopt;
    }
    if (nearest) {
        const bool mutual = how.pairs == Pairs::Mutual;
        for (const Pair& p : ofFirst.empty() ? ofSecond : ofFirst)
            if (p.first != kNone && (!mutual || ofSecond[p.second].first == p.first)) out.pairs.push_back(p);
        if (ofFirst.empty()) std::sort(out.pairs.begin(), out.pairs.end(), [](const Pair& a, const Pair& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
    }
    if (how.progress && !how.progress(1)) return *error = "", std::nullopt;
    return out;
}

std::optional<Match> matchedRows(const Table& first, const Table& second, const Matching& how, bool within, std::string* error) {
    const std::vector<std::string>& names = within ? how.first : how.second;
    const auto a = columnsNamed(first, how.first, error), b = a ? columnsNamed(second, names, error) : std::nullopt;
    if (!b) return std::nullopt;
    const std::size_t n = a->size();
    if (n == 0 || n != b->size()) return *error = "a match needs columns, as many of each table", std::nullopt;
    if (how.by == Matching::By::Values) {
        for (std::size_t c = 0; c < n; ++c)
            if ((*a)[c]->type() != (*b)[c]->type() && !(isNumber((*a)[c]->type()) && isNumber((*b)[c]->type())))
                return *error = "'" + how.first[c] + "' and '" + names[c] + "' hold values of different kinds, which are never equal", std::nullopt;
        return find(ByValues(*a, *b), first.rows(), second.rows(), how, within, error);
    }
    const bool sky = how.by == Matching::By::Sky;
    if (sky && n != 2) return *error = "a direction has two columns, right ascension and declination", std::nullopt;
    if (n > std::size_t(kMostDimensions)) return *error = "a point has 1 to 4 coordinates, not " + std::to_string(n), std::nullopt;
    if (how.tolerance.size() != 1 && (sky || how.tolerance.size() != n)) return *error = "a match needs a tolerance", std::nullopt;
    for (const double t : how.tolerance)
        if (!(t > 0) || !std::isfinite(t)) return *error = "the tolerance must be greater than 0", std::nullopt;
    for (const ColumnsOf* all : {&*a, &*b})
        for (std::size_t c = 0; c < n; ++c)
            if (!isNumber((*all)[c]->type())) return *error = "'" + (all == &*a ? how.first : names)[c] + "' does not hold numbers", std::nullopt;
    const std::string& otherError = within ? how.firstError : how.secondError;
    if (how.firstError.empty() != otherError.empty()) return *error = "the errors of both tables are needed, or none", std::nullopt;
    const Column *errors = nullptr, *otherErrors = nullptr;
    if (!otherError.empty()) {
        const auto x = columnsNamed(first, {how.firstError}, error), y = x ? columnsNamed(second, {otherError}, error) : std::nullopt;
        if (!y) return std::nullopt;
        errors = (*x)[0], otherErrors = (*y)[0];
        for (const Column* c : {errors, otherErrors})
            if (!isNumber(c->type())) return *error = "'" + (c == errors ? how.firstError : otherError) + "' does not hold numbers", std::nullopt;
    }
    const bool each = how.tolerance.size() > 1;
    const std::vector<double> scale = each ? how.tolerance : std::vector<double>(n, 1.0);
    return find(ByDistance(pointsOf(*a, errors, sky, scale), pointsOf(*b, otherErrors, sky, scale), each ? 1 : how.tolerance[0], sky), first.rows(), second.rows(), how, within, error);
}

// Sets of rows, joined two by two
class Sets {
public:
    explicit Sets(std::size_t n) : parent_(n) { std::iota(parent_.begin(), parent_.end(), std::size_t(0)); }
    std::size_t of(std::size_t i) {
        while (parent_[i] != i) i = parent_[i] = parent_[parent_[i]];
        return i;
    }
    void join(std::size_t a, std::size_t b) {
        a = of(a), b = of(b);
        parent_[std::max(a, b)] = std::min(a, b);  // (a set goes by its first row)
    }

private:
    std::vector<std::size_t> parent_;
};

// These rows of a column; kNone: a missing one
Column taken(const Column& from, const std::vector<std::size_t>& rows) {
    Column out(from.type());
    out.unit = from.unit, out.description = from.description;
    for (const std::size_t row : rows) {
        if (row == kNone) out.appendMissing();
        else appendAs(from, row, &out);
    }
    return out;
}

std::string freeName(const Table& t, const std::string& name) {
    std::string out = name;
    for (int i = 2; t.column(out); ++i) out = name + "_" + std::to_string(i);
    return out;
}

}  // namespace

std::optional<Table> concatenate(const std::vector<Table>& tables, bool byPlace, const std::string& origin, std::vector<std::string>* otherUnits, std::string* error) {
    if (tables.empty()) return *error = "there is no table", std::nullopt;
    otherUnits->clear();
    std::vector<std::vector<std::string>> namesOf;
    std::vector<std::string> names;
    std::set<std::string> known;
    for (const Table& t : tables) {
        namesOf.push_back(t.columnNames());
        const auto& own = namesOf.back();
        for (std::size_t c = byPlace ? names.size() : 0; c < own.size(); ++c) {
            std::string name = own[c];
            for (int i = 2; byPlace && known.count(name); ++i) name = own[c] + "_" + std::to_string(i);
            if (known.insert(name).second) names.push_back(name);
        }
    }
    Table out;
    if (!origin.empty()) {
        if (known.count(origin)) return *error = "there is already a column '" + origin + "'", std::nullopt;
        Column from(ColumnType::Text);
        for (const Table& t : tables)
            for (std::size_t row = 0; row < t.rows(); ++row) from.appendText(t.name);
        if (!out.addColumn(origin, std::move(from), error)) return std::nullopt;
    }
    for (std::size_t c = 0; c < names.size(); ++c) {
        ColumnsOf parts;
        for (std::size_t t = 0; t < tables.size(); ++t) parts.push_back(!byPlace ? tables[t].column(names[c]) : c < namesOf[t].size() ? tables[t].column(namesOf[t][c]) : nullptr);
        const Column* first = *std::find_if(parts.begin(), parts.end(), [](const Column* p) { return p; });
        ColumnType type = first->type();
        bool units = false;
        for (const Column* p : parts)
            if (p) type = common(type, p->type()), units = units || p->unit != first->unit;
        if (units) otherUnits->push_back(names[c]);
        Column all(type);
        all.unit = first->unit, all.description = first->description;
        for (std::size_t t = 0; t < tables.size(); ++t)
            for (std::size_t row = 0; row < tables[t].rows(); ++row) {
                if (parts[t]) appendAs(*parts[t], row, &all);
                else all.appendMissing();
            }
        if (!out.addColumn(names[c], std::move(all), error)) return std::nullopt;
    }
    return out;
}

std::optional<Match> matchRows(const Table& first, const Table& second, const Matching& how, std::string* error) { return matchedRows(first, second, how, false, error); }

std::optional<Table> matched(const Table& first, const Table& second, const Matching& how, std::string* error) {
    using Rows = Matching::Rows;
    const auto match = matchRows(first, second, how, error);
    if (!match) return std::nullopt;
    const std::vector<Pair>& pairs = match->pairs;
    const bool withPairs = how.rows != Rows::OthersOfFirst && how.rows != Rows::OthersOfSecond;
    const bool restOfFirst = how.rows == Rows::AllOfFirst || how.rows == Rows::AllOfBoth || how.rows == Rows::OthersOfFirst;
    const bool restOfSecond = how.rows == Rows::AllOfSecond || how.rows == Rows::AllOfBoth || how.rows == Rows::OthersOfSecond;
    std::vector<std::size_t> one, two, pairOf;
    std::vector<bool> found(second.rows());
    for (const Pair& p : pairs) found[p.second] = true;
    const auto add = [&](std::size_t a, std::size_t b, std::size_t pair) { one.push_back(a), two.push_back(b), pairOf.push_back(pair); };
    std::size_t next = 0;
    for (std::size_t row = 0; row < first.rows(); ++row) {
        if (restOfFirst && (next == pairs.size() || pairs[next].first != row)) add(row, kNone, kNone);
        for (; next < pairs.size() && pairs[next].first == row; ++next)
            if (withPairs) add(row, pairs[next].second, next);
    }
    for (std::size_t row = 0; restOfSecond && row < second.rows(); ++row)
        if (!found[row]) add(kNone, row, kNone);

    Table out;
    const bool both = withPairs, ofFirst = how.rows != Rows::OthersOfSecond, ofSecond = how.rows != Rows::OthersOfFirst;
    for (const bool isFirst : {true, false}) {
        const Table &t = isFirst ? first : second, &other = isFirst ? second : first;
        if (!(isFirst ? ofFirst : ofSecond)) continue;
        for (const std::string& name : t.columnNames()) {
            std::string called = name;
            if (both && other.column(name)) called += isFirst ? "_1" : "_2";
            while (out.column(called) || (called != name && t.column(called)) || (called != name && other.column(called))) called += "_";
            if (!out.addColumn(called, taken(*t.column(name), isFirst ? one : two), error)) return std::nullopt;
        }
    }
    if (!both) return out;
    if (how.by != Matching::By::Values) {
        Column apart(ColumnType::Real);
        const std::string unit = first.column(how.first[0])->unit;
        const bool same = std::all_of(how.first.begin(), how.first.end(), [&](const auto& n) { return first.column(n)->unit == unit; }) && std::all_of(how.second.begin(), how.second.end(), [&](const auto& n) { return second.column(n)->unit == unit; });
        apart.unit = how.by == Matching::By::Sky ? "arcsec" : how.tolerance.size() == 1 && same ? unit : "";
        for (const std::size_t p : pairOf) {
            if (p == kNone) apart.appendMissing();
            else apart.appendReal(pairs[p].distance);
        }
        if (!out.addColumn(freeName(out, "separation"), std::move(apart), error)) return std::nullopt;
    }
    // the sets of rows that several pairs join
    Sets sets(first.rows() + second.rows());
    std::vector<std::size_t> count(first.rows() + second.rows());
    for (const Pair& p : pairs) sets.join(p.first, first.rows() + p.second);
    for (const Pair& p : pairs) ++count[sets.of(p.first)];
    if (std::any_of(count.begin(), count.end(), [](std::size_t n) { return n > 1; })) {
        std::vector<std::int64_t> number(count.size());
        std::int64_t groups = 0;
        Column group(ColumnType::Integer);
        for (const std::size_t p : pairOf) {
            const std::size_t set = p == kNone ? 0 : sets.of(pairs[p].first);
            if (p == kNone || count[set] < 2) {
                group.appendMissing();
                continue;
            }
            if (number[set] == 0) number[set] = ++groups;
            group.appendInteger(number[set]);
        }
        if (!out.addColumn(freeName(out, "group"), std::move(group), error)) return std::nullopt;
    }
    return out;
}

std::optional<Table> matchedWithin(const Table& table, const Matching& how, Repeated keep, std::string* error) {
    const auto match = matchedRows(table, table, how, true, error);
    if (!match) return std::nullopt;
    Sets sets(table.rows());
    for (const Pair& p : match->pairs) sets.join(p.first, p.second);
    std::vector<std::int64_t> size(table.rows()), number(table.rows());
    for (std::size_t row = 0; row < table.rows(); ++row) ++size[sets.of(row)];
    std::int64_t groups = 0;
    std::vector<std::size_t> rows;
    Column group(ColumnType::Integer), many(ColumnType::Integer);
    for (std::size_t row = 0; row < table.rows(); ++row) {
        const std::size_t set = sets.of(row);
        const bool alone = size[set] == 1;
        if (!alone && number[set] == 0) number[set] = ++groups;
        if ((keep == Repeated::KeepFirst && set != row) || (keep == Repeated::OnlyAlone && !alone) || (keep == Repeated::OnlyGroups && alone)) continue;
        rows.push_back(row);
        if (alone) group.appendMissing(), many.appendMissing();
        else group.appendInteger(number[set]), many.appendInteger(size[set]);
    }
    Table out;
    for (const std::string& name : table.columnNames())
        if (!out.addColumn(name, taken(*table.column(name), rows), error)) return std::nullopt;
    if (keep == Repeated::Mark || keep == Repeated::OnlyGroups) {
        if (!out.addColumn(freeName(out, "group"), std::move(group), error) || !out.addColumn(freeName(out, "group_size"), std::move(many), error)) return std::nullopt;
    }
    return out;
}

}  // namespace calculate_plot
