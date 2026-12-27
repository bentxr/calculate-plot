#pragma once
// Which artists contain a point of the drawn figure, and which of their points, markers or cells it is on.

#include "engine/artist.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace calculate_plot::engine {

class Axes;

// Artist.contains of a line, a collection, a patch or an image, with the pick radius each has by default, for a point in
// device pixels from the figure's lower left corner: the indices it gives, or nothing when it is not contained.
std::optional<std::vector<int>> contains(Artist& artist, const Axes& axes, double x, double y);

// The same for a user who points at something: also inside a marker or a cell larger than the pick radius, and of the
// artist's points, markers or cells (those of an image or a mesh row by row) the nearest one, and how many it has.
struct Nearest {
    std::optional<std::size_t> index;
    std::size_t count = 0;
};
std::optional<Nearest> nearest(Artist& artist, const Axes& axes, double x, double y);

// Where each of those points, markers, bars or cells is, in the same pixels: a marker's or a cell's middle, the end of a bar (its
// right one when it is `across`), the middle of the box of anything else.
std::vector<std::array<double, 2>> itemPoints(Artist& artist, bool across);

}  // namespace calculate_plot::engine
