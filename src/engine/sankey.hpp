// Derived from Matplotlib 3.11.2: lib/matplotlib/sankey.py (Sankey).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

// Sankey: flow diagrams, each a patch whose arms are as wide as its flows, joined tip to tip. This is their geometry;
// the patch and the texts are added to the Axes by who asks for it.
class Sankey {
public:
    using Point = std::array<double, 2>;
    struct Settings {
        double scale = 1, gap = 0.25, radius = 0.1, shoulder = 0.03, offset = 0.15, headAngle = 100, margin = 0.4, tolerance = 1e-6;
    };
    struct System {  // the arguments of add(); the orientations, one per flow
        std::vector<double> flows, orientations;
        double trunklength = 1;
        double pathlength = 0.25;                         // of every flow ...
        std::optional<std::vector<double>> pathlengths;   // ... or of each
        std::optional<long long> prior;
        std::array<long long, 2> connect{0, 0};
        double rotation = 0;  // degrees
    };
    struct Outline {
        std::vector<Point> vertices;
        std::vector<unsigned char> codes;
        std::vector<Point> labels;                 // where each flow's text goes
        std::vector<std::optional<double>> angles;  // none: a flow below the tolerance, not drawn
        Point center{0, 0};                        // where the text of the patch goes
    };

    static bool make(const Settings& settings, std::optional<Sankey>* out, std::string* error);
    bool add(const System& system, Outline* out, std::string* error);
    // finish(): the limits of the Axes, [xmin, xmax, ymin, ymax]
    std::array<double, 4> limits() const {
        return {extent_[0] - set_.margin, extent_[1] + set_.margin, extent_[2] - set_.margin, extent_[3] + set_.margin};
    }

private:
    struct Vertex { unsigned char code; Point at; };
    using Outlined = std::vector<Vertex>;
    struct Diagram {
        std::vector<double> flows;
        std::vector<std::optional<double>> angles;  // in quarter turns
        std::vector<Point> tips;
    };
    explicit Sankey(const Settings& settings);
    static void arc(Outlined& path, int quadrant, bool cw, double radius, Point center);
    std::pair<Point, Point> addInput(Outlined& path, double angle, double flow, double length) const;   // the dip, the label
    std::pair<Point, Point> addOutput(Outlined& path, double angle, double flow, double length) const;  // the tip, the label

    Settings set_;
    double pitch_;
    std::array<double, 4> extent_;
    std::vector<Diagram> diagrams_;
};

}  // namespace calculate_plot::engine
