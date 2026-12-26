// Derived from Matplotlib 3.11.2: lib/matplotlib/colors.py (LightSource, rgb_to_hsv, hsv_to_rgb).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include <array>
#include <string>
#include <vector>

#include "engine/image.hpp"

namespace calculate_plot::engine {

// A light far away, at an azimuth and an altitude, that shades surfaces given as elevations.
class LightSource {
public:
    struct Saturation {  // what the brightest and the darkest places tend to, in blend_hsv
        double minVal = 0, maxVal = 1, minSat = 1, maxSat = 0;
    };
    double azdeg = 315, altdeg = 45;
    Saturation hsv;

    // The illumination, from 0 to 1, of the elevations (float64 or integers, two or more each way)
    bool hillshade(const ImageArray& elevation, double vertExag, double dx, double dy, double fraction, ImageArray* out, std::string* error) const;
    // The same from the normal vectors of the surface, (rows, cols, 3)
    ImageArray shadeNormals(const ImageArray& normals, double fraction) const;

    // RGB (or RGBA) colours of float64 or float32 and an illumination blended; "hsv" is of the first three channels
    static bool blend(const std::string& mode, const ImageArray& rgb, const ImageArray& intensity, const Saturation& hsv, ImageArray* out, std::string* error);

private:
    std::array<double, 3> direction() const;
};

}  // namespace calculate_plot::engine
