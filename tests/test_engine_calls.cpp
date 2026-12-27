// What the engine answers to calls it cannot run: an error that names the call and says why, never
// a figure drawn differently from matplotlib's.
#include "axes/dates.hpp"
#include "engine/engine.hpp"
#include "render/svg_replay.hpp"
#include "model/figure_model.hpp"

#include <gtest/gtest.h>

#include <string>

namespace {

calculate_plot::engine::AggDrawing draw(const std::string& calls) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(R"({"version": 1, "calls": [)" + calls + "]}", &error);
    EXPECT_TRUE(figure.has_value()) << error;
    if (!figure) return {};
    calculate_plot::engine::DrawOptions options;
    options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    return calculate_plot::engine::drawAgg(*figure, options);
}

const std::string kSubplots = R"({"call": "subplots", "args": [1, 2], "as": ["fig", "axs"]},)";

const std::string kSubplotsFile = R"({"version": 1, "calls": [)" + kSubplots;

struct Refusal {
    const char* call;
    const char* error;
};

class LayoutRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(LayoutRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, LayoutRefusals,
    testing::Values(
        Refusal{R"({"on": "fig", "call": "tight_layout", "args": [1.0]})", "fig.tight_layout: the arguments are keywords"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"padding": 1.0}})",
                "fig.tight_layout: unsupported keyword padding"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"pad": "big"}})", "fig.tight_layout: pad must be a number"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"pad": null}})", "fig.tight_layout: pad must be a number"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"h_pad": "big"}})",
                "fig.tight_layout: h_pad must be a number"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"w_pad": [1]}})", "fig.tight_layout: w_pad must be a number"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"rect": 0.5}})",
                "fig.tight_layout: rect must be (left, bottom, right, top)"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"rect": [0, 0, 1]}})",
                "fig.tight_layout: rect must be (left, bottom, right, top)"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"rect": [0, 0, 1, 1, 1]}})",
                "fig.tight_layout: rect must be (left, bottom, right, top)"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"rect": [0, 0, 1, "top"]}})",
                "fig.tight_layout: rect must be (left, bottom, right, top)"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "args": [0.1, 0.1, 0.9, 0.9, 0.2, 0.2, 0.2]})",
                "fig.subplots_adjust: too many positional arguments"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "kwargs": {"middle": 0.5}})",
                "fig.subplots_adjust: unsupported keyword middle"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "kwargs": {"left": {"$float": "nan"}}})",
                "fig.subplots_adjust: left must be finite"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "args": [0.1, 0.1, {"$float": "inf"}]})",
                "fig.subplots_adjust: right must be finite"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "kwargs": {"wspace": {"$float": "-inf"}}})",
                "fig.subplots_adjust: wspace must be finite"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"pad": {"$float": "nan"}}})", "fig.tight_layout: pad must be finite"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"h_pad": {"$float": "inf"}}})",
                "fig.tight_layout: h_pad must be finite"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"w_pad": {"$float": "-inf"}}})",
                "fig.tight_layout: w_pad must be finite"},
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"rect": [0, 0, {"$float": "nan"}, 1]}})",
                "fig.tight_layout: rect must be (left, bottom, right, top)"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "kwargs": {"left": "wide"}})",
                "fig.subplots_adjust: left must be a number"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "args": [0.1, 0.1, 0.9, 0.9, 0.2, "tall"]})",
                "fig.subplots_adjust: hspace must be a number"},
        // matplotlib raises ValueError for these
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "kwargs": {"left": 0.9}})",
                "fig.subplots_adjust: left cannot be >= right"},
        Refusal{R"({"on": "fig", "call": "subplots_adjust", "kwargs": {"bottom": 0.9, "top": 0.5}})",
                "fig.subplots_adjust: bottom cannot be >= top"},
        // what the measuring cannot do yet stops the layout
        Refusal{R"({"on": "fig", "call": "tight_layout", "kwargs": {"pad": 2}},
                   {"on": "fig", "call": "pie"})",
                "unsupported call: fig.pie"}));

// What the measuring cannot do yet stops the layout, and says so by the call's name.
class TextRefusals : public testing::TestWithParam<Refusal> {};

// Axes.text refuses what matplotlib's Text refuses, and what a figure file cannot say yet.
TEST_P(TextRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, TextRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "text", "args": ["a", 2, "t"], "kwargs": {}})",
                "axs[0].text: Missing category information for StrCategoryConverter; this might be caused by unintendedly mixing categorical and numeric data"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, [2], "t"], "kwargs": {}})",
                "axs[0].text: x and y must be numbers"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1], "kwargs": {}})",
                "axs[0].text: x and y must be numbers"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [], "kwargs": {}})",
                "axs[0].text: x and y must be numbers"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2], "kwargs": {}})",
                "axs[0].text: the text must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, [3]], "kwargs": {}})",
                "axs[0].text: the text must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t", null, 5], "kwargs": {}})",
                "axs[0].text: too many positional arguments"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"x": 3}})",
                "axs[0].text: got multiple values for argument 'x'"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"y": 3}})",
                "axs[0].text: got multiple values for argument 'y'"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"s": "u"}})",
                "axs[0].text: got multiple values for argument 's'"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t", null], "kwargs": {"fontdict": null}})",
                "axs[0].text: got multiple values for argument 'fontdict'"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontdict": 3}})",
                "axs[0].text: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t", "bold"], "kwargs": {}})",
                "axs[0].text: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        // Text.set_language's checks, worded as matplotlib 3.11.2 words them (four of them are not
        // f-strings there: their braces are part of the message)
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": 5}})",
                "axs[0].text: 'language' must be an instance of collections.abc.Sequence, str or None, not a int"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": true}})",
                "axs[0].text: 'language' must be an instance of collections.abc.Sequence, str or None, not a bool"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": 1.5}})",
                "axs[0].text: 'language' must be an instance of collections.abc.Sequence, str or None, not a float"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": {"$dict": {}}}})",
                "axs[0].text: 'language' must be an instance of collections.abc.Sequence, str or None, not a dict"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [["en", 0, 1]]}})",
                "axs[0].text: language must be list of tuple, not {language!r}"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": {"$tuple": ["en", 0, 1]}}})",
                "axs[0].text: language must be list of tuple, not {language!r}"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": ["en", 0]}]}})",
                "axs[0].text: language must be list of tuple, not {language!r}"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": [5, 0, 1]}]}})",
                "axs[0].text: sub-language specification must be str, not {sublang!r}"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": ["en", 0.5, 1]}]}})",
                "axs[0].text: start location must be int, not {start!r}"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": ["en", null, 1]}]}})",
                "axs[0].text: start location must be int, not {start!r}"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": ["en", 0, "1"]}]}})",
                "axs[0].text: end location must be int, not {end!r}"},
        // Not supported yet: HarfBuzz shapes a range with an empty language in the language of the
        // process locale; and the layout takes C ints only (matplotlib raises TypeError when drawing)
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": ["", 0, 1]}]}})",
                "axs[0].text: a language range with an empty language is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"language": [{"$tuple": ["en", 0, 2147483648]}]}})",
                "axs[0].text: a language range beyond the C int range is not supported"},
        // Text.set_fontfeatures: check_isinstance((Sequence, None)); the items are strings (matplotlib
        // takes others and raises TypeError when drawing)
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontfeatures": 5}})",
                "axs[0].text: 'features' must be an instance of collections.abc.Sequence or None, not a int"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontfeatures": {"$dict": {"a": 1}}}})",
                "axs[0].text: 'features' must be an instance of collections.abc.Sequence or None, not a dict"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontfeatures": ["liga", 5]}})",
                "axs[0].text: fontfeatures must be strings"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"colour": "red"}})",
                "axs[0].text: unsupported keyword colour"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"bbox": [1]}})",
                "axs[0].text: bbox must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"bbox": {"$dict": {"boxstyle": "cloud"}}}})",
                "axs[0].text: Unknown style: 'cloud,pad=0.30'"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"transform": "data"}})",
                "axs[0].text: transform must be a transform the figure file made (mtransforms), transData or transAxes of an Axes, transFigure or "
                "transSubfigure of a figure ({\"$ref\": \"ax.transAxes\"}), or a sum of them ({\"$add\": [a, b]})"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontproperties": 3}})",
                "axs[0].text: fontproperties must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"color": 3}})",
                "axs[0].text: color is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"color": "no such colour"}})",
                "axs[0].text: color is not a colour: Invalid RGBA argument: no such colour"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"c": null}})",
                "axs[0].text: c is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"c": [1, 2]}})",
                "axs[0].text: c is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"ha": "middle"}})",
                "axs[0].text: ha is not an alignment: middle"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"horizontalalignment": "top"}})",
                "axs[0].text: horizontalalignment is not an alignment: top"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"horizontalalignment": null}})",
                "axs[0].text: horizontalalignment must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"va": "left"}})",
                "axs[0].text: va is not an alignment: left"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"verticalalignment": 3}})",
                "axs[0].text: verticalalignment must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"ma": "baseline"}})",
                "axs[0].text: ma is not an alignment: baseline"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"ma": null}})",
                "axs[0].text: ma must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"multialignment": "bogus"}})",
                "axs[0].text: multialignment is not an alignment: bogus"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"multialignment": 3}})",
                "axs[0].text: multialignment must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"rotation": "diagonal"}})",
                "axs[0].text: rotation must be 'vertical', 'horizontal' or a number"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"rotation": [30]}})",
                "axs[0].text: rotation must be 'vertical', 'horizontal' or a number"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"linespacing": "wide"}})",
                "axs[0].text: linespacing must be 'normal' or a number"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"linespacing": true}})",
                "axs[0].text: linespacing must be 'normal' or a number"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"rotation_mode": "free"}})",
                "axs[0].text: rotation_mode is not a rotation mode: free"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"rotation_mode": 1}})",
                "axs[0].text: rotation_mode must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"usetex": true}})",
                "axs[0].text: usetex is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"wrap": "yes"}})",
                "axs[0].text: wrap must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"transform_rotates_text": "yes"}})",
                "axs[0].text: transform_rotates_text must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"parse_math": "yes"}})",
                "axs[0].text: parse_math must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"antialiased": 1}})",
                "axs[0].text: antialiased must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"alpha": "half"}})",
                "axs[0].text: alpha must be a number or None"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"alpha": 1.5}})",
                "axs[0].text: alpha is outside the 0-1 range"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"alpha": -0.1}})",
                "axs[0].text: alpha is outside the 0-1 range"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"alpha": {"$float": "nan"}}})",
                "axs[0].text: alpha is outside the 0-1 range"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": "huge"}})",
                "axs[0].text: fontsize is not a font size: huge"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": "12pt"}})",
                "axs[0].text: size is not a font size: 12pt"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": "1e"}})",
                "axs[0].text: size is not a font size: 1e"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": ""}})",
                "axs[0].text: size is not a font size: "},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": "."}})",
                "axs[0].text: size is not a font size: ."},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": "- 3"}})",
                "axs[0].text: size is not a font size: - 3"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": "e5"}})",
                "axs[0].text: size is not a font size: e5"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": [12]}})",
                "axs[0].text: fontsize must be a number or the name of a size"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": {"$float": "nan"}}})",
                "axs[0].text: fontsize is not a font size"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": {"$float": "inf"}}})",
                "axs[0].text: fontsize is not a font size"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": "inf"}})",
                "axs[0].text: fontsize is not a font size"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": "-nan"}})",
                "axs[0].text: fontsize is not a font size"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"math_fontfamily": "arial"}})",
                "axs[0].text: math_fontfamily is not a math font family"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"math_fontfamily": 3}})",
                "axs[0].text: math_fontfamily is not a math font family"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontweight": "heavyish"}})",
                "axs[0].text: fontweight is invalid: heavyish"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": "7.5"}})",
                "axs[0].text: weight is invalid: 7.5"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": "1e2"}})",
                "axs[0].text: weight is invalid: 1e2"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": 1001}})",
                "axs[0].text: weight is invalid"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": -1}})",
                "axs[0].text: weight is invalid"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": {"$float": "inf"}}})",
                "axs[0].text: weight is invalid"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": [400]}})",
                "axs[0].text: weight must be a name or a number"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontstretch": "wide"}})",
                "axs[0].text: fontstretch is invalid: wide"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"stretch": 1001.5}})",
                "axs[0].text: stretch is invalid"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"stretch": 2000}})",
                "axs[0].text: stretch is invalid"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"stretch": "bold"}})",
                "axs[0].text: stretch is invalid: bold"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": "condensed"}})",
                "axs[0].text: weight is invalid: condensed"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontstyle": "slanted"}})",
                "axs[0].text: fontstyle is not one of the choices: slanted"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"style": 1}})",
                "axs[0].text: style must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontvariant": "caps"}})",
                "axs[0].text: fontvariant is not one of the choices: caps"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"variant": "italic"}})",
                "axs[0].text: variant is not one of the choices: italic"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"style": "small-caps"}})",
                "axs[0].text: style is not one of the choices: small-caps"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontfamily": 3}})",
                "axs[0].text: fontfamily must be a name or a list of names"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"family": ["serif", 3]}})",
                "axs[0].text: family must be a name or a list of names"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"name": true}})",
                "axs[0].text: name must be a name or a list of names"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"zorder": "top"}})",
                "axs[0].text: zorder must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"clip_on": 1}})",
                "axs[0].text: clip_on must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"clip_on": null}})",
                "axs[0].text: clip_on must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"visible": "no"}})",
                "axs[0].text: visible must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"snap": 1}})",
                "axs[0].text: snap must be True, False or None"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontsize": 10, "size": 12}})",
                "axs[0].text: size is given twice (it is an alias of fontsize)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": 10, "fontsize": 12}})",
                "axs[0].text: fontsize is given twice (it is an alias of fontsize)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"weight": "bold", "fontweight": "bold"}})",
                "axs[0].text: fontweight is given twice (it is an alias of fontweight)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"style": "italic", "fontstyle": "italic"}})",
                "axs[0].text: fontstyle is given twice (it is an alias of fontstyle)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontfamily": "serif", "family": "serif"}})",
                "axs[0].text: family is given twice (it is an alias of fontfamily)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontname": "serif", "name": "serif"}})",
                "axs[0].text: name is given twice (it is an alias of fontname)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"variant": "normal", "fontvariant": "normal"}})",
                "axs[0].text: fontvariant is given twice (it is an alias of fontvariant)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [1, 2, "t"], "kwargs": {"stretch": 500, "fontstretch": 500}})",
                "axs[0].text: fontstretch is given twice (it is an alias of fontstretch)"}));

class TextKeywordRefusals : public testing::TestWithParam<Refusal> {};

// Titles, axis labels, the suptitle and figure texts take the keywords of a text, each in its own way.
TEST_P(TextKeywordRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, TextKeywordRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"fontdict": 3}})",
                "axs[0].set_title: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"colour": "red"}})",
                "axs[0].set_title: unsupported keyword colour"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"fontsize": "huge"}})",
                "axs[0].set_title: fontsize is not a font size: huge"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"x": "left"}})",
                "axs[0].set_title: x must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"color": null}})",
                "axs[0].set_title: color is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"multialignment": "bogus"}})",
                "axs[0].set_title: multialignment is not an alignment: bogus"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"linespacing": null}})",
                "axs[0].set_title: linespacing must be 'normal' or a number"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"loc": "left", "x": 0.2}})",
                "axs[0].set_xlabel: loc cannot be given together with x, horizontalalignment or ha"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"loc": "left", "ha": "right"}})",
                "axs[0].set_xlabel: loc cannot be given together with x, horizontalalignment or ha"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": ["t"], "kwargs": {"loc": "top", "y": 0.2}})",
                "axs[0].set_ylabel: loc cannot be given together with y, horizontalalignment or ha"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": ["t"], "kwargs": {"loc": "top", "horizontalalignment": "left"}})",
                "axs[0].set_ylabel: loc cannot be given together with y, horizontalalignment or ha"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"size": 8, "fontsize": 9}})",
                "axs[0].set_xlabel: fontsize is given twice (it is an alias of fontsize)"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"color": "red", "c": "blue"}})",
                "axs[0].set_xlabel: c is given twice (it is an alias of color)"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": ["t"], "kwargs": {"ha": "left", "horizontalalignment": "left"}})",
                "axs[0].set_ylabel: horizontalalignment is given twice (it is an alias of horizontalalignment)"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"loc": "top"}})",
                "axs[0].set_xlabel: bad loc top"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": ["t"], "kwargs": {"loc": "left"}})",
                "axs[0].set_ylabel: bad loc left"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"loc": 3}})",
                "axs[0].set_xlabel: bad loc"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"labelpad": "big"}})",
                "axs[0].set_xlabel: labelpad must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"fontdict": {"$tuple": [1]}}})",
                "axs[0].set_xlabel: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"y": "low"}})",
                "axs[0].set_xlabel: y must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"color": null}})",
                "axs[0].set_xlabel: color is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": ["t"], "kwargs": {"rotation": "diagonal"}})",
                "axs[0].set_ylabel: rotation must be 'vertical', 'horizontal' or a number"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"alpha": [0.5, 2]}})",
                "axs[0].scatter: alpha must be between 0 and 1, inclusive"},
        Refusal{R"({"on": "axs[0]", "call": "pcolormesh", "args": [[[1, 2]]], "kwargs": {"alpha": []}})",
                "axs[0].pcolormesh: alpha must be a number from 0 to 1, or an array of them"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": ["t", null, 3], "kwargs": {"labelpad": 4}})",
                "axs[0].set_ylabel: got multiple values for argument 'labelpad'"},
        Refusal{R"({"on": "axs[0]", "call": "set_title", "args": ["t", null, "left", 3, 1], "kwargs": {}})",
                "axs[0].set_title: too many positional arguments"},
        Refusal{R"({"on": "axs[0].xaxis", "call": "grid", "args": [true, "major", "x"], "kwargs": {}})",
                "axs[0].xaxis.grid: too many positional arguments"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylabel", "args": [3], "kwargs": {}})",
                "axs[0].set_ylabel: the label must be a string"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"size": 8, "fontsize": 9}})",
                "fig.suptitle: fontsize is given twice (it is an alias of fontsize)"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"ha": "left", "horizontalalignment": "left"}})",
                "fig.suptitle: horizontalalignment is given twice (it is an alias of horizontalalignment)"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"x": "a"}})",
                "fig.suptitle: x must be a number"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"y": [1]}})",
                "fig.suptitle: y must be a number"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"t": "u"}})",
                "fig.suptitle: got multiple values for argument 't'"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t", "u"], "kwargs": {}})",
                "fig.suptitle: too many positional arguments"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": [3], "kwargs": {}})",
                "fig.suptitle: the title must be a string"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"colour": "red"}})",
                "fig.suptitle: unsupported keyword colour"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"fontdict": 1}})",
                "fig.suptitle: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"fontweight": "heavyish"}})",
                "fig.suptitle: fontweight is invalid: heavyish"},
        Refusal{R"({"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"rotation": "diagonal"}})",
                "fig.suptitle: rotation must be 'vertical', 'horizontal' or a number"},
        Refusal{R"({"on": "fig", "call": "text", "args": ["a", 2, "t"], "kwargs": {}})",
                "fig.text: x and y must be numbers"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, null, "t"], "kwargs": {}})",
                "fig.text: x and y must be numbers"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2], "kwargs": {}})",
                "fig.text: the text must be a string"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t", 3], "kwargs": {}})",
                "fig.text: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t"], "kwargs": {"fontdict": 3}})",
                "fig.text: fontdict must be a dict ({\"$dict\": {...}}) or None"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t", null, 5], "kwargs": {}})",
                "fig.text: too many positional arguments"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t"], "kwargs": {"s": "u"}})",
                "fig.text: got multiple values for argument 's'"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t"], "kwargs": {"x": 3}})",
                "fig.text: got multiple values for argument 'x'"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t"], "kwargs": {"transform": "data"}})",
                "fig.text: transform must be a transform the figure file made (mtransforms), transData or transAxes of an Axes, transFigure or "
                "transSubfigure of a figure ({\"$ref\": \"ax.transAxes\"}), or a sum of them ({\"$add\": [a, b]})"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t"], "kwargs": {"ha": "middle"}})",
                "fig.text: ha is not an alignment: middle"},
        Refusal{R"({"on": "fig", "call": "text", "args": [1, 2, "t"], "kwargs": {"size": 8, "fontsize": 9}})",
                "fig.text: fontsize is given twice (it is an alias of fontsize)"}));

// None is no value: the defaults stay.
TEST(TextKeywordCalls, NoneKeywordsAreTheDefaults) {
    const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": "set_xlabel", "args": ["t"], "kwargs": {"labelpad": null, "loc": null, "fontdict": null}},
        {"on": "axs[0]", "call": "set_title", "args": ["t"], "kwargs": {"fontdict": null, "rotation": null, "alpha": null}},
        {"on": "fig", "call": "suptitle", "args": ["t"], "kwargs": {"x": null, "y": null, "fontdict": null, "color": null}},
        {"on": "fig", "call": "text", "args": [0.5, 0.5, "t", null], "kwargs": {"color": null, "rotation": null}})");
    EXPECT_EQ(drawing.error, "");
}

// What the layout of a drawn text refuses stops the drawing with FT2Font's own words, as matplotlib
// raises them when it draws: a feature HarfBuzz cannot read, a language range outside the text (one
// that ends before it starts sets nothing). The measuring of a text uses neither.
TEST(TextKeywordCalls, FeaturesAndLanguagesTheLayoutRefusesStopTheDrawing) {
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0.5, 0.5, "abc"], "kwargs": {"fontfeatures": [""]}})").error,
              "failed to set font feature ");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0.5, 0.5, "abc"], "kwargs": {"fontfeatures": ["@@"]}})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0.5, 0.5, "abc"], "kwargs": {"language": [{"$tuple": ["sr", 0, 50]}]}})").error,
              "failed to set language between 0 and 50 characters to 'sr' for layout");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0.5, 0.5, "abc"], "kwargs": {"language": [{"$tuple": ["sr", 3, 3]}]}})").error,
              "failed to set language between 3 and 3 characters to 'sr' for layout");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0.5, 0.5, "abc"], "kwargs": {"language": [{"$tuple": ["sr", -1, 2]}]}})").error,
              "failed to set language between -1 and 2 characters to 'sr' for layout");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0.5, 0.5, "abc"], "kwargs": {"language": [{"$tuple": ["sr", 2, 1]}]}})").error, "");
}

class SpanRefusals : public testing::TestWithParam<Refusal> {};

// A span's colours are what to_rgba takes: a name or three or four parts.
TEST_P(SpanRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, SpanRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [0, 1], "kwargs": {"color": [1, 2]}})",
                "axs[0].axvspan: color is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [0, 1], "kwargs": {"color": 3}})",
                "axs[0].axvspan: color is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [0, 1], "kwargs": {"fc": "no such colour"}})",
                "axs[0].axhspan: fc is not a colour: Invalid RGBA argument: no such colour"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [0, 1], "kwargs": {"facecolor": [0.1, 0.2, 0.3, 0.4, 0.5]}})",
                "axs[0].axhspan: facecolor is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [0, 1], "kwargs": {"edgecolor": [0.1, 0.2, 7]}})",
                "axs[0].axhspan: edgecolor is not a colour: RGBA values should be within 0-1 range"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"facecolor": "no such colour"}})",
                "axs[0].legend: bad facecolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"edgecolor": [1, 2]}})", "axs[0].legend: bad edgecolor"}));

class LegendRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(LegendRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a"}},)" +
                              GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, LegendRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "legend", "args": [["a"], ["b"], 1]})",
                "axs[0].legend: legend() takes 0-2 positional arguments but 3 were given"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": 11}})",
                "axs[0].legend: loc must be string, coordinate tuple, or an integer 0-10"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": -1}})",
                "axs[0].legend: loc must be string, coordinate tuple, or an integer 0-10"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": 3.0}})",
                "axs[0].legend: loc must be string, coordinate tuple, or an integer 0-10"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": [0.5]}})",
                "axs[0].legend: loc must be string, coordinate tuple, or an integer 0-10"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": [0.5, "top"]}})",
                "axs[0].legend: loc must be string, coordinate tuple, or an integer 0-10"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"title": 3}})", "axs[0].legend: title must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"fontsize": "huge"}})", "axs[0].legend: unknown font size huge"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"fontsize": [8]}})", "axs[0].legend: bad fontsize"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"fontsize": true}})", "axs[0].legend: bad fontsize"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"fontsize": {"$float": "nan"}}})", "axs[0].legend: bad fontsize"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"fontsize": "inf"}})", "axs[0].legend: bad fontsize"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"title_fontsize": "Large"}})",
                "axs[0].legend: unknown font size Large"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"title_fontsize": [8]}})", "axs[0].legend: bad title_fontsize"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"title_fontsize": {"$float": "inf"}}})",
                "axs[0].legend: bad title_fontsize"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"frameon": 1}})", "axs[0].legend: frameon must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"fancybox": "yes"}})",
                "axs[0].legend: fancybox must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"markerfirst": 0}})",
                "axs[0].legend: markerfirst must be True or False"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"ncol": 0}})", "axs[0].legend: ncol must be 1 or more"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"ncol": "2"}})", "axs[0].legend: ncol must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"alignment": null}})", "axs[0].legend: None is not a valid value for alignment; supported values are 'center', 'left', 'right'"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"bogus": null}})", "axs[0].legend: unsupported keyword bogus"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"borderpad": "1"}})", "axs[0].legend: borderpad must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"columnspacing": [1]}})",
                "axs[0].legend: columnspacing must be a number"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": 5}})", "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": true}})", "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": "nocolor"}})", "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": ["red", "nocolor"]}})",
                "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": [0.1, 0.2]}})", "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": [0.1, 0.2, 7]}})", "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"labelcolor": ["red", ["green"]]}})",
                "axs[0].legend: Invalid labelcolor"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"shadow": 2}})", "axs[0].legend: Legend shadow must be a dict or bool"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"shadow": "yes"}})", "axs[0].legend: Legend shadow must be a dict or bool"},
        // locations (matplotlib's set_loc; a suggestion of close names is not given)
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": "nowhere"}})", "axs[0].legend: 'nowhere' is not a valid value for loc."},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": ""}})", "axs[0].legend: list index out of range"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": "outside"}})", "axs[0].legend: list index out of range"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": "outside upper right"}})",
                "axs[0].legend: 'outside' option for loc='outside upper right' keyword argument only works for figure legends"},
        // figure legends: no 'best' place
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": "best"}})",
                "fig.legend: Automatic legend placement (loc='best') not implemented for figure legend"},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": 0}})",
                "fig.legend: Automatic legend placement (loc='best') not implemented for figure legend"},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": false}})",
                "fig.legend: Automatic legend placement (loc='best') not implemented for figure legend"},
        Refusal{R"({"call": "figlegend", "kwargs": {"loc": "outside"}})", "plt.legend: list index out of range"},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": "outside xx"}})", "fig.legend: 'xx' is not a valid value for loc."},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": "outside  upper right"}})",
                "fig.legend: ' upper right' is not a valid value for loc."},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": "outside center "}})", "fig.legend: list index out of range"},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": "Outside upper right"}})",
                "fig.legend: 'Outside upper right' is not a valid value for loc."},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"loc": 11}})", "fig.legend: loc must be string, coordinate tuple, or an integer 0-10"},
        Refusal{R"({"on": "fig", "call": "legend", "args": [["a"], ["b"]]})", "fig.legend: handles must be artists of the figure file ({\"$ref\": name})"},
        Refusal{R"({"on": "fig", "call": "legend", "kwargs": {"bbox_transform": 1}})", 
                "fig.legend: bbox_transform must be a transform the figure file made (mtransforms), transData or transAxes of an Axes, transFigure or "
                "transSubfigure of a figure ({\"$ref\": \"ax.transAxes\"}), or a sum of them ({\"$add\": [a, b]})"}));

// What matplotlib breaks on in a legend entry for vlines or hlines: lines with no colour (the entry
// takes the first one), and white lines with labelcolor='linecolor' (their four equal numbers are
// read as four rows alike, and the first number is no colour for the text).
TEST(LegendCalls, EntriesForLinesThatMatplotlibBreaksOn) {
    const auto legend = [&](const std::string& colour, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "vlines", "args": [[1, 2], 0, 1], "kwargs": {"label": "v", "colors": )" + colour +
                    R"(}}, {"on": "axs[0]", "call": "legend", "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(legend("\"none\"", "{}"), "axs[0].legend: a legend entry for lines without a colour cannot be made");
    EXPECT_EQ(legend("\"w\"", R"({"labelcolor": "linecolor"})"),
              "axs[0].legend: labelcolor: the colour of the lines of this entry cannot be read (matplotlib breaks on it)");
    EXPECT_EQ(legend("\"w\"", R"({"labelcolor": "mec"})"),
              "axs[0].legend: labelcolor: the colour of the lines of this entry cannot be read (matplotlib breaks on it)");
    EXPECT_EQ(legend("[[0.5, 0.5, 0.5, 0.5]]", R"({"labelcolor": "mfc"})"),
              "axs[0].legend: labelcolor: the colour of the lines of this entry cannot be read (matplotlib breaks on it)");
    EXPECT_EQ(legend("\"w\"", R"({"labelcolor": "red"})"), "");
    EXPECT_EQ(legend("\"w\"", "{}"), "");
    EXPECT_EQ(legend("\"k\"", R"({"labelcolor": "linecolor"})"), "");
    EXPECT_EQ(legend("[[1, 1, 1, 0.99999]]", R"({"labelcolor": "linecolor"})"),
              "axs[0].legend: labelcolor: the colour of the lines of this entry cannot be read (matplotlib breaks on it)");
    EXPECT_EQ(legend("[[1, 1, 1, 0.9999]]", R"({"labelcolor": "linecolor"})"), "");
}

// A label colour that leaves the texts as they are: 'none' in capitals and an empty list are no
// colours, and None is the rcParams' (None there: the colour of text).
TEST(LegendCalls, LabelColoursThatChangeNothing) {
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a", "color": "red"}},)";
    const auto legend = [&](const std::string& kwargs) {
        const auto drawing = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": )" + kwargs + "}");
        EXPECT_EQ(drawing.error, "") << kwargs;
        return drawing.trace;
    };
    const std::string plain = legend("{}");
    EXPECT_EQ(legend(R"({"labelcolor": "NONE"})"), plain);
    EXPECT_EQ(legend(R"({"labelcolor": []})"), plain);
    EXPECT_EQ(legend(R"({"labelcolor": null})"), plain);
    EXPECT_EQ(legend(R"({"labelcolor": "k"})"), plain);
    EXPECT_NE(legend(R"({"labelcolor": "none"})"), plain);
    EXPECT_NE(legend(R"({"labelcolor": "linecolor"})"), plain);
    EXPECT_EQ(legend(R"({"labelcolor": "linecolor"})"), legend(R"({"labelcolor": "red"})"));
    EXPECT_EQ(legend(R"({"labelcolor": "mfc"})"), legend(R"({"labelcolor": [1, 0, 0]})"));
    EXPECT_EQ(legend(R"({"labelcolor": "mec"})"), legend(R"({"labelcolor": {"$tuple": [true, false, false, 1.0]}})"));
}

// A legend keyword that is None is the default.
TEST(LegendCalls, NoneKeywordsAreTheDefaults) {
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a"}},)";
    const auto plain = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend"})");
    const auto none = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": {"loc": null, "title": null,
        "fontsize": null, "title_fontsize": null, "frameon": null, "fancybox": null, "ncols": null, "borderpad": null,
        "facecolor": null, "framealpha": null, "edgecolor": null, "labelcolor": null, "labelspacing": null, "handlelength": null,
        "handletextpad": null, "borderaxespad": null, "columnspacing": null}})");
    ASSERT_EQ(plain.error, "");
    ASSERT_EQ(none.error, "");
    EXPECT_EQ(plain.trace, none.trace);
}

// The number of columns is ncols, or ncol when ncols is 1 (as it is, whatever was given, with fewer
// than two entries). numpy.array_split reads it: truncated to an integer that must be 1 or more;
// more columns than entries leave the rest empty.
TEST(LegendCalls, TheColumnCountIsReadAsMatplotlibReadsIt) {
    const auto legend = [](int lines, const std::string& kwargs) {
        std::string calls = kSubplots;
        for (int i = 0; i < lines; ++i)
            calls += R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, )" + std::to_string(i + 1) +
                     R"(]], "kwargs": {"label": "line )" + std::to_string(i) + R"("}},)";
        return draw(calls + R"({"on": "axs[0]", "call": "legend", "kwargs": )" + kwargs + "}");
    };
    const auto trace = [&](int lines, const std::string& kwargs) {
        const auto drawing = legend(lines, kwargs);
        EXPECT_EQ(drawing.error, "") << lines << " " << kwargs;
        return drawing.trace;
    };
    // one entry: ncols is not read
    const std::string one = trace(1, "{}");
    for (const char* ncols : {"0", "null", "\"2\"", "7", "false", R"({"$float": "nan"})", "1180591620717411303424"})
        EXPECT_EQ(trace(1, std::string(R"({"ncols": )") + ncols + "}"), one) << ncols;
    EXPECT_EQ(trace(1, R"({"ncol": 5})"), one);
    EXPECT_EQ(trace(1, R"({"ncols": 3, "ncol": true})"), one);
    EXPECT_EQ(legend(1, R"({"ncol": null})").error, "axs[0].legend: ncol must be a number");
    EXPECT_EQ(legend(1, R"({"ncols": 3, "ncol": 0.5})").error, "axs[0].legend: ncol must be 1 or more");
    EXPECT_EQ(legend(1, R"({"ncol": false})").error, "axs[0].legend: ncol must be 1 or more");
    // no entry at all
    EXPECT_EQ(trace(0, R"({"ncols": 3})"), trace(0, "{}"));
    EXPECT_EQ(trace(0, R"({"ncol": 3})"), trace(0, "{}"));
    // three entries
    const std::string plain = trace(3, "{}"), two = trace(3, R"({"ncols": 2})"), three = trace(3, R"({"ncols": 3})");
    EXPECT_NE(two, plain);
    EXPECT_NE(three, two);
    EXPECT_NE(three, plain);
    EXPECT_EQ(trace(3, R"({"ncols": 2.9})"), two);
    EXPECT_EQ(trace(3, R"({"ncols": 1, "ncol": 2})"), two);
    EXPECT_EQ(trace(3, R"({"ncol": 2, "ncols": 1.0})"), two);
    EXPECT_EQ(trace(3, R"({"ncols": true, "ncol": 3})"), three);
    EXPECT_EQ(trace(3, R"({"ncols": 2, "ncol": 0})"), two);
    EXPECT_EQ(trace(3, R"({"ncols": 2, "ncol": "x"})"), two);
    EXPECT_EQ(trace(3, R"({"ncol": true})"), plain);
    EXPECT_EQ(trace(3, R"({"ncols": 7})"), three);
    EXPECT_EQ(trace(3, R"({"ncols": 2147483647})"), three);
    EXPECT_EQ(trace(3, R"({"ncols": 2147483647.9})"), three);
    for (const char* ncols : {"0", "-3", "0.5", "false", "0.999"})
        EXPECT_EQ(legend(3, std::string(R"({"ncols": )") + ncols + "}").error, "axs[0].legend: ncols must be 1 or more") << ncols;
    for (const char* ncols : {"null", "\"2\"", "[2]"})
        EXPECT_EQ(legend(3, std::string(R"({"ncols": )") + ncols + "}").error, "axs[0].legend: ncols must be a number") << ncols;
    for (const char* ncols : {R"({"$float": "nan"})", R"({"$float": "inf"})", R"({"$float": "-inf"})"})
        EXPECT_EQ(legend(3, std::string(R"({"ncols": )") + ncols + "}").error, "axs[0].legend: ncols must be finite") << ncols;
    for (const char* ncols : {"2147483648", "1e300", "1180591620717411303424"})
        EXPECT_EQ(legend(3, std::string(R"({"ncols": )") + ncols + "}").error,
                  "axs[0].legend: more than 2147483647 columns are not supported yet")
            << ncols;
    EXPECT_EQ(legend(3, R"({"ncols": 1, "ncol": 0})").error, "axs[0].legend: ncol must be 1 or more");
    EXPECT_EQ(legend(3, R"({"ncols": 1, "ncol": null})").error, "axs[0].legend: ncol must be a number");
}

// None is the default of the legend's keywords that this engine does not take yet, too.
TEST(LegendCalls, NoneForAKeywordNotTakenYetIsItsDefault) {
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a"}},)";
    const auto plain = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend"})");
    ASSERT_EQ(plain.error, "");
    for (const char* name : {"handles", "labels", "reverse", "scatteryoffsets", "prop",  // (a name of each kind: the ones taken say what they want)
                             "linewidth", "bbox_to_anchor", "bbox_transform", "handler_map",
                             "title_fontproperties", "draggable"}) {
        const auto none = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": {")" + name + R"(": null}})");
        EXPECT_EQ(none.error, "") << name;
        EXPECT_EQ(none.trace, plain.trace) << name;
        const std::string given = name;
        const std::string why = given == "handles" ? "handles must be a list of artists" : given == "labels" ? "labels must be a list of strings"
                                : given == "bbox_to_anchor" ? "Invalid bbox: 1" : given == "bbox_transform" ? "bbox_transform must be a transform the figure file made (mtransforms), transData or transAxes of an Axes, transFigure or "
                                                                            "transSubfigure of a figure ({\"$ref\": \"ax.transAxes\"}), or a sum of them ({\"$add\": [a, b]})" : given == "prop" || given == "title_fontproperties" ? given + " must be a dict ({\"$dict\": {...}}) or None"
                                : given == "draggable" ? "a draggable legend is not supported" : "unsupported keyword " + given;
        if (given == "reverse" || given == "linewidth") continue;  // (taken)
        EXPECT_EQ(draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": {")" + name + R"(": 1}})").error,
                  "axs[0].legend: " + why);
    }
}

// numpoints, scatterpoints and markerscale: the keyword, or else the rcParams; the counts are integers.
TEST(LegendCalls, PointCountsAreIntegers) {
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a", "marker": "o"}},)";
    const auto legend = [&](const std::string& kwargs) {
        return draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(legend(R"({"numpoints": 3, "scatterpoints": 2, "markerscale": 1.5})"), "");
    EXPECT_EQ(legend(R"({"numpoints": 2.5})"), "axs[0].legend: numpoints must be an integer");
    EXPECT_EQ(legend(R"({"scatterpoints": "2"})"), "axs[0].legend: scatterpoints must be an integer");
    EXPECT_EQ(legend(R"({"numpoints": 0})"), "axs[0].legend: numpoints must be > 0; it was 0");
    EXPECT_EQ(legend(R"({"scatterpoints": 0})"), "axs[0].legend: scatterpoints below 1 are not supported yet");
    EXPECT_EQ(legend(R"({"markerscale": "big"})"), "axs[0].legend: markerscale must be a number");
}

// The legend's font sizes are read as FontProperties.set_size reads them: a number also as text.
TEST(LegendCalls, FontSizesMayBeNumbersAsText) {
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a"}},)";
    const auto legend = [&](const std::string& kwargs) {
        const auto drawing = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": )" + kwargs + "}");
        EXPECT_EQ(drawing.error, "") << kwargs;
        return drawing.trace;
    };
    EXPECT_EQ(legend(R"({"title": "T", "fontsize": " 14.5 ", "title_fontsize": "7"})"),
              legend(R"({"title": "T", "fontsize": 14.5, "title_fontsize": 7})"));
    EXPECT_NE(legend(R"({"title": "T", "fontsize": 14.5, "title_fontsize": 7})"), legend(R"({"title": "T", "fontsize": 14.5})"));
    EXPECT_NE(legend(R"({"title": "T", "fontsize": 14.5})"), legend(R"({"title": "T"})"));
}

// The constructors of matplotlib.collections and add_collection
TEST(CollectionCalls, SayWhatTheyCannotTake) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const auto made = [&](const std::string& name, const std::string& args, const std::string& kwargs = "{}", const std::string& then = "") {
        return error(R"({"on": "mcoll", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs +
                     R"(, "as": "p"}, {"on": "axs[0]", "call": "add_collection", "args": [{"$ref": "p"}]})" + then);
    };
    const std::string lines = "[[[0, 0], [1, 1]]]";
    EXPECT_EQ(made("LineCollection", "[" + lines + "]"), "");
    EXPECT_EQ(made("LineCollection", "[" + lines + ", 2]"), "mcoll.LineCollection: takes 1 positional arguments but 2 were given");
    EXPECT_EQ(made("LineCollection", "[]"), "mcoll.LineCollection: missing required argument 'segments'");
    EXPECT_EQ(made("LineCollection", "[[1, 2]]"), "mcoll.LineCollection: segments must be lists of (x, y) points");
    EXPECT_EQ(made("LineCollection", "[" + lines + "]", R"({"colour": "r"})"), "mcoll.LineCollection: unsupported keyword colour");
    EXPECT_EQ(made("LineCollection", "[" + lines + "]", R"({"linestyles": ["-", [1]]})"), "mcoll.LineCollection: bad linestyle");
    EXPECT_EQ(made("LineCollection", "[" + lines + "]", R"({"joinstyle": "sharp"})"), "mcoll.LineCollection: 'sharp' is not a valid value for joinstyle");
    EXPECT_EQ(made("LineCollection", "[" + lines + "]", R"({"transform": "data"})").find("mcoll.LineCollection: transform must be a transform"), 0u);
    EXPECT_EQ(made("LineCollection", "[" + lines + "]", R"({"colorizer": 1})"), "mcoll.LineCollection: colorizer is not supported yet");
    EXPECT_EQ(made("PolyCollection", "[" + lines + "]", R"({"colors": "r"})"), "mcoll.PolyCollection: unsupported keyword colors");
    EXPECT_EQ(made("PolyQuadMesh", "[" + lines + "]"), "mcoll.PolyQuadMesh is not supported yet");
    EXPECT_EQ(made("EventCollection", "[[1, 2], \"across\"]"),
              "mcoll.EventCollection: 'across' is not a valid value for orientation; supported values are 'horizontal', 'vertical'");
    EXPECT_EQ(made("EllipseCollection", "[1, 1, 0]", R"({"units": "cm"})"), "mcoll.EllipseCollection: Unrecognized units: 'cm'");
    EXPECT_EQ(made("EllipseCollection", "[[1, 2], [1, 2, 3], 0]"), "mcoll.EllipseCollection: widths, heights and angles have unequal sizes");
    EXPECT_EQ(made("EllipseCollection", "[[1, 2], 1, 0]", "{}", R"(, {"on": "p", "call": "set_angles", "args": [[1, 2, 3]]})"),
              "ellipses with unequal numbers of widths, heights and angles cannot be drawn");
    EXPECT_EQ(made("RegularPolyCollection", "[0]"), "mcoll.RegularPolyCollection: numsides must be a whole number from 1");
    EXPECT_EQ(made("PathCollection", "[" + lines + "]"), "mcoll.PathCollection: paths must be a list of paths the figure file made (mpath.Path)");
    EXPECT_EQ(made("PatchCollection", "[[1]]"), "mcoll.PatchCollection: patches must be a list of patches the figure file named");
    EXPECT_EQ(made("TriMesh", "[1]"), "mcoll.TriMesh: the triangulation must be one the figure file named");
    EXPECT_EQ(made("QuadMesh", "[" + lines + "]"), "mcoll.QuadMesh: coordinates must be an array of (M, N, 2) numbers ({\"$array\": ...})");
    EXPECT_EQ(made("FillBetweenPolyCollection", "[\"x\", [0, 1], [0, 1], [0, 1]]"),
              "mcoll.FillBetweenPolyCollection: t must be an array of numbers ({\"$array\": ...})");
    EXPECT_EQ(made("LineCollection", "[" + lines + "]", "{}", R"(, {"on": "axs[1]", "call": "add_collection", "args": [{"$ref": "p"}]})"),
              "axs[1].add_collection: p is in an Axes already (not supported yet)");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "add_collection", "args": [1]})"),
              "axs[0].add_collection: the collection must be one the figure file made (a {\"$ref\": name})");
    EXPECT_EQ(error(R"({"on": "mpatches", "call": "Circle", "args": [[0, 0], 1], "as": "p"}, {"on": "axs[0]", "call": "add_collection", "args": [{"$ref": "p"}]})"),
              "axs[0].add_collection: the collection must be one the figure file made (a {\"$ref\": name})");
    EXPECT_EQ(error(R"({"on": "mcoll", "call": "EllipseCollection", "args": [1, 1, 0], "kwargs": {"units": "x"}, "as": "p"}, {"on": "fig", "call": "add_artist", "args": [{"$ref": "p"}]})"),
              "fig.add_artist: ellipses in units of an Axes must be added to one");
}

// The classes of matplotlib.ticker, and the calls that take them
TEST(TickerCalls, SayWhatTheyCannotTake) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const auto locator = [&](const std::string& name, const std::string& args, const std::string& kwargs = "{}", const std::string& then = "") {
        return error(R"({"on": "mticker", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs +
                     R"(, "as": "t"}, {"on": "axs[0].xaxis", "call": "set_major_locator", "args": [{"$ref": "t"}]})" + then);
    };
    const auto formatter = [&](const std::string& name, const std::string& args, const std::string& kwargs = "{}", const std::string& then = "") {
        return error(R"({"on": "mticker", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs +
                     R"(, "as": "t"}, {"on": "axs[0].xaxis", "call": "set_major_formatter", "args": [{"$ref": "t"}]})" + then);
    };
    EXPECT_EQ(locator("MultipleLocator", "[2]"), "");
    EXPECT_EQ(locator("MultipleLocator", "[0]"), "mticker.MultipleLocator: 'step' must be positive");
    EXPECT_EQ(locator("MultipleLocator", "[1, 2, 3]"), "mticker.MultipleLocator: takes 2 positional arguments but 3 were given");
    EXPECT_EQ(locator("MultipleLocator", "[1]", R"({"step": 2})"), "mticker.MultipleLocator: got an unexpected keyword argument 'step'");
    EXPECT_EQ(locator("OldAutoLocator", "[]"), "mticker.OldAutoLocator is not supported yet");
    EXPECT_EQ(locator("IndexLocator", "[1]"), "mticker.IndexLocator: missing required argument 'offset'");
    EXPECT_EQ(locator("FixedLocator", "[3]"), "mticker.FixedLocator: locs must be a list of numbers");
    EXPECT_EQ(locator("LogLocator", "[10, \"some\"]"), "mticker.LogLocator: A subs string must be 'all' or 'auto'; found 'some'.");
    EXPECT_EQ(locator("SymmetricalLogLocator", "[]"), "mticker.SymmetricalLogLocator: Either transform, or both linthresh and base, must be provided.");
    EXPECT_EQ(locator("SymmetricalLogLocator", "[]", R"({"linthresh": 1, "base": 10, "subs": []})"), "mticker.SymmetricalLogLocator: subs must not be empty");
    EXPECT_EQ(locator("AsinhLocator", "[0]"), "mticker.AsinhLocator: linear_width must be a finite number, not 0");
    EXPECT_EQ(locator("MultipleLocator", "[1e-9]"), "a locator that makes more than a million ticks is not supported");
    EXPECT_EQ(locator("MultipleLocator", "[2]", "{}", R"(, {"on": "t", "call": "set_params", "kwargs": {"nbins": 2}})"),
              "t.set_params: set_params() got an unexpected keyword argument 'nbins'");
    EXPECT_EQ(locator("MultipleLocator", "[2]", "{}", R"(, {"on": "t", "call": "set_scientific", "args": [true]})"), "unsupported call: t.set_scientific");
    EXPECT_EQ(locator("ScalarFormatter", "[]"), "axs[0].xaxis.set_major_locator: locator must be a locator the figure file made (mticker)");
    EXPECT_EQ(formatter("PercentFormatter", "[0]"), "mticker.PercentFormatter: xmax must not be zero");
    EXPECT_EQ(formatter("ScalarFormatter", "[]", R"({"usetex": true})"), "mticker.ScalarFormatter: usetex is not supported yet");
    EXPECT_EQ(formatter("FuncFormatter", "[\"{x}\"]"), "mticker.FuncFormatter: func must be a function of x and pos ({\"$format\": text})");
    EXPECT_EQ(formatter("LogFormatter", "[1]"), "mticker.LogFormatter: base must be positive and not 1");
    EXPECT_EQ(formatter("LogFormatter", "[10, false, [1]]"), "mticker.LogFormatter: minor_thresholds must be two numbers");
    EXPECT_EQ(formatter("ScalarFormatter", "[]", "{}", R"(, {"on": "t", "call": "set_powerlimits", "args": [2]})"),
              "t.set_powerlimits: 'lims' must be a sequence of length 2");
    EXPECT_EQ(formatter("MultipleLocator", "[2]"),
              "axs[0].xaxis.set_major_formatter: formatter must be one the figure file made (mticker), a format string or a function of x and pos");
    EXPECT_EQ(formatter("PercentFormatter", "[]", "{}", R"(, {"on": "axs[0]", "call": "ticklabel_format", "kwargs": {"axis": "x", "style": "plain"}})"),
              "axs[0].ticklabel_format: This method only works with the ScalarFormatter");
    // a name another object took is no longer a locator's
    EXPECT_EQ(locator("MultipleLocator", "[2]", "{}", R"(, {"on": "axs[0]", "call": "text", "args": [0, 0, "a"], "as": "t"}, {"on": "t", "call": "set_text", "args": ["b"]})"), "");
    // a locator outlives the Axes that took it
    EXPECT_EQ(locator("FixedLocator", "[[1, 2]]", "{}", R"(, {"on": "axs[0]", "call": "remove"}, {"on": "t", "call": "set_params", "kwargs": {"nbins": 3}})"), "");
    // the text of a tick is checked as the file is read
    const auto refused = [](const std::string& text) {
        std::string why;
        const auto figure = calculate_plot::model::parseFigure(kSubplotsFile + R"({"on": "axs[0].xaxis", "call": "set_major_formatter", "args": [{"$format": ")" + text + "\"}]}]}", &why);
        EXPECT_EQ(figure.has_value(), why.empty()) << text;
        const auto open = why.find("or pos (");
        return open == std::string::npos ? why : why.substr(open + 7);
    };
    EXPECT_EQ(refused("{x:.1f} {{}} {pos}"), "");
    EXPECT_EQ(refused("{x:.1f"), "(its braces do not match)");
    EXPECT_EQ(refused("x}"), "(its braces do not match)");
    EXPECT_EQ(refused("{x!r}").substr(0, 1), "(");
    EXPECT_EQ(refused("{x:'>5}"), "(a field takes no quotes, backslashes or braces)");
    EXPECT_EQ(refused("{pos + 1}"), "(unknown name pos (the variable is x; NumPy is np))");
    EXPECT_EQ(refused("{2}"), "(the function does not use x)");
}

// Spines, the coordinates of a label, and the ticks of an axis
TEST(AxisPartCalls, SayWhatTheyCannotTake) {
    const auto on = [](const std::string& object, const std::string& name, const std::string& args, const std::string& kwargs = "{}") {
        return draw(kSubplots + R"({"on": ")" + object + R"(", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(on("axs[0].spines.left", "set_position", "[\"middle\"]"), "axs[0].spines.left.set_position: position should be 'center' or 2-tuple");
    EXPECT_EQ(on("axs[0].spines.left", "set_position", "[[\"inward\", 1]]"), "axs[0].spines.left.set_position: position[0] should be one of 'outward', 'axes', or 'data' ");
    EXPECT_EQ(on("axs[0].spines.left", "set_position", "[[\"axes\", \"1\"]]"), "axs[0].spines.left.set_position: the amount must be a finite number");
    EXPECT_EQ(on("axs[0].spines.left", "set_bounds", "[\"a\", 1]"), "axs[0].spines.left.set_bounds: the bounds must be finite numbers or None");
    EXPECT_EQ(on("axs[0].spines.left", "set_color", "[\"no colour\"]").find("axs[0].spines.left.set_color: "), 0u);
    EXPECT_EQ(on("axs[0].spines.middle", "set_visible", "[false]"), "axs[0].spines.middle is not supported yet");
    EXPECT_EQ(on("axs[0].spines['middle']", "set_visible", "[false]"), "axs[0].spines: KeyError: 'middle'");
    EXPECT_EQ(on("axs[0].spines[:]", "remove", "[]"), "unsupported call: axs[0].spines[:].remove");
    EXPECT_EQ(on("axs[0].xaxis", "set_label_coords", "[1]"), "axs[0].xaxis.set_label_coords: x and y must be finite numbers");
    EXPECT_EQ(on("axs[0].xaxis", "set_label_coords", "[1, 2, 3]"),
              "axs[0].xaxis.set_label_coords: transform must be a transform the figure file made (mtransforms), transData or transAxes of an Axes, transFigure or "
              "transSubfigure of a figure ({\"$ref\": \"ax.transAxes\"}), or a sum of them ({\"$add\": [a, b]})");
    EXPECT_EQ(on("axs[0].xaxis", "get_ticklabels", "[]", R"({"which": "all"})"),
              "axs[0].xaxis.get_ticklabels: 'all' is not a valid value for which; supported values are 'major', 'minor', 'both'");
    EXPECT_EQ(on("axs[0].xaxis", "get_major_ticks", "[-1]"), "axs[0].xaxis.get_major_ticks: numticks must be a whole number");
    EXPECT_EQ(on("axs[0].xaxis", "set_pickradius", "[3]"), "unsupported call: axs[0].xaxis.set_pickradius");
    // what a figure file may write after .spines
    const auto readable = [](const std::string& index) {
        std::string why;
        return calculate_plot::model::parseFigure(kSubplotsFile + R"({"on": "axs[0].spines[)" + index + R"(]", "call": "set_visible", "args": [false]}]})", &why).has_value();
    };
    for (const char* good : {":", "'top'", "['top']", "['top', 'left']"}) EXPECT_TRUE(readable(good)) << good;
    for (const char* bad : {"", "0", "top", "[:]", "'top", "['top' 'left']", "['top',]", "'top', 'left'", "'to p'", "''top''"}) EXPECT_FALSE(readable(bad)) << bad;
}

// Path effects made by a figure file
TEST(PathEffectCalls, SayWhatTheyCannotTake) {
    const auto made = [](const std::string& name, const std::string& args, const std::string& kwargs = "{}") {
        return draw(kSubplots + R"({"on": "patheffects", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(made("Stroke", "[[1, 2]]", R"({"linewidth": 3, "foreground": "r", "dashes": {"$dict": {"dash_offset": 0, "dash_list": [3, 1]}}})"), "");
    EXPECT_EQ(made("Stroke", "[1]"), "patheffects.Stroke: offset must be a pair of finite numbers");
    EXPECT_EQ(made("Stroke", "[]", R"({"lw": 3})"), "patheffects.Stroke: Unknown property lw");
    EXPECT_EQ(made("Stroke", "[]", R"({"foreground": "nocolour"})"), "patheffects.Stroke: foreground must be a colour");
    EXPECT_EQ(made("Stroke", "[]", R"({"capstyle": "flat"})"), "patheffects.Stroke: capstyle must be 'butt', 'projecting' or 'round'");
    EXPECT_EQ(made("Stroke", "[]", R"({"dashes": [3, 1]})").find("patheffects.Stroke: dashes must be a dict of dash_offset and dash_list"), 0u);
    EXPECT_EQ(made("Normal", "[]", R"({"linewidth": 3})"), "patheffects.Normal: got an unexpected keyword argument 'linewidth'");
    EXPECT_EQ(made("SimpleLineShadow", "[]", R"({"alpha": 2})"), "patheffects.SimpleLineShadow: alpha must be a number from 0 to 1");
    EXPECT_EQ(made("TickedStroke", "[]", R"({"spacing": 0})"), "patheffects.TickedStroke: spacing must be greater than 0");
    EXPECT_EQ(made("withNormal", "[]"), "unsupported call: patheffects.withNormal");
    const auto on = [](const std::string& calls) {
        return draw(kSubplots + R"({"on": "patheffects", "call": "SimplePatchShadow", "as": "s"}, {"on": "patheffects", "call": "TickedStroke", "as": "t"}, )" + calls).error;
    };
    EXPECT_EQ(on(R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "kwargs": {"path_effects": ["s"]}})"),
              "axs[0].plot: path_effects must be a list of effects the figure file made (patheffects)");
    // as matplotlib: a shadow of the path's own colour asks a collection's row for its truth value
    EXPECT_EQ(on(R"({"on": "axs[0]", "call": "broken_barh", "args": [[[0, 1]], [0, 1]], "kwargs": {"path_effects": [{"$ref": "s"}]}})"),
              "The truth value of an array with more than one element is ambiguous. Use a.any() or a.all()");
    EXPECT_EQ(on(R"({"on": "axs[0]", "call": "plot", "args": [[1, 1], [1, 1]], "kwargs": {"path_effects": [{"$ref": "t"}]}})"),
              "Number of samples, -1, must be non-negative.");
}

// plt.xkcd and the rcParams of the path effects
TEST(PathEffectCalls, OfTheRcParams) {
    const auto on = [](const std::string& calls) { return draw(R"({"on": "patheffects", "call": "Normal", "as": "n"}, )" + calls + R"(, {"call": "subplots", "as": ["fig", "ax"]})").error; };
    EXPECT_EQ(on(R"({"call": "xkcd"})"), "");
    EXPECT_EQ(on(R"({"call": "xkcd", "args": [1, 2, 3, 4]})"), "plt.xkcd: takes scale, length and randomness");
    EXPECT_EQ(on(R"({"call": "xkcd", "args": ["a"]})"), "plt.xkcd: scale must be a finite number");
    EXPECT_EQ(on(R"({"call": "xkcd", "kwargs": {"size": 1}})"), "plt.xkcd: got an unexpected keyword argument 'size'");
    EXPECT_EQ(on(R"({"on": "plt.rcParams", "call": "update", "args": [{"$dict": {"path.effects": [{"$ref": "n"}]}}]})"), "");
    EXPECT_EQ(on(R"({"call": "rc", "args": ["path"], "kwargs": {"effects": [{"$ref": "n"}]}})"), "");
    EXPECT_EQ(on(R"({"on": "plt.rcParams", "call": "update", "args": [{"$dict": {"path.effects": [1]}}]})"),
              "plt.rcParams.update: path_effects must be a list of effects the figure file made (patheffects)");
}

// The units of an axis: categories, datetime64, timedelta64 and datetime.timedelta
TEST(UnitCalls, SayWhatTheyCannotTake) {
    const auto on = [](const std::string& method, const std::string& args, const std::string& kwargs = "{}", const std::string& first = "") {
        return draw(kSubplots + first + R"({"on": "axs[0]", "call": ")" + method + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string day = R"({"$datetime": "2024-03-01T00:00:00"})", hour = R"({"$timedelta": [0, 3600, 0]})";
    const std::string days64 = R"({"$array": {"dtype": "datetime64[D]", "data": ["2024-03-01"]}})";
    const std::string texts = R"({"on": "axs[0]", "call": "plot", "args": [["a", "b"], [1, 2]]}, )";
    const std::string dates = R"({"on": "axs[0]", "call": "plot", "args": [[)" + day + "], [1]]}, ";
    EXPECT_EQ(on("scatter", R"([["a", 1], [1, 2]])"), "axs[0].scatter: 'value' must be an instance of str or bytes, not a int");
    EXPECT_EQ(on("bar", R"([["a", null], [1, 2]])"), "axs[0].bar: 'value' must be an instance of str or bytes, not a None");
    EXPECT_EQ(on("scatter", R"([[1, "a"], [1, 2]])"), "axs[0].scatter: could not convert string to float: 'a'");
    EXPECT_EQ(on("plot", R"([["a", 1], [1, 2]])"), "axs[0].plot: a list that mixes texts with numbers is not supported yet");
    EXPECT_EQ(on("plot", R"([["a"], [1]])", "{}", dates), "axs[0].plot: Failed to convert value(s) to axis units: texts among dates");
    EXPECT_EQ(on("scatter", "[[" + day + "], [1]]", "{}", texts), "axs[0].scatter: Failed to convert value(s) to axis units: dates among categories");
    EXPECT_EQ(on("text", R"(["a", 1, "x"])").find("axs[0].text: Missing category information for StrCategoryConverter"), 0u);
    EXPECT_EQ(on("text", R"(["b", 1, "x"])", "{}", texts), "");
    EXPECT_EQ(on("text", R"(["z", 1, "x"])", "{}", texts), "axs[0].text: a category the axis does not have yet ('z') is not supported here yet");
    EXPECT_EQ(on("set_xticks", R"([["a"]])").find("axs[0].set_xticks: Missing category information"), 0u);
    EXPECT_EQ(on("set_xlim", R"(["ab"])"), "axs[0].set_xlim: a text alone is not a pair of limits");
    EXPECT_EQ(on("set_xlim", R"(["a", 3])"), "axs[0].set_xlim: 'value' must be an instance of str or bytes, not a int");
    EXPECT_EQ(on("set_xlim", R"(["a", 3])", "{}", texts), "");
    EXPECT_EQ(on("hexbin", R"([["a"], ["b"]])").empty(), false);
    EXPECT_EQ(on("bar", R"([[1, 2], [1, 2], )" + hour + "]"), "axs[0].bar: dates are not supported yet outside the data");
    EXPECT_EQ(on("plot", "[[" + hour + "], [1]]"), "axs[0].plot: x and y must be lists of numbers");
    EXPECT_EQ(on("bar", "[[" + day + "], [1], [" + hour + ", 1]]"), "axs[0].bar: a list that mixes spans of time with others is not supported yet");
    EXPECT_EQ(on("errorbar", "[" + days64 + ", [1]]", R"({"xerr": )" + hour + "}"),
              "axs[0].errorbar: the errors of dates must be spans of time ({\"$timedelta\": ...} or an array of timedelta64)");
    EXPECT_EQ(on("errorbar", "[" + days64 + ", [1]]", R"({"xerr": {"$array": {"dtype": "timedelta64[h]", "data": [1]}}})"), "");
    // the times themselves
    const auto readable = [](const std::string& value) {
        std::string why;
        const auto read = calculate_plot::model::parseFigure(R"({"version": 1, "calls": [{"call": "plot", "args": [)" + value + "]}]}", &why);
        return read ? "" : why;
    };
    const auto array = [&](const std::string& dtype, const std::string& data) { return readable(R"({"$array": {"dtype": ")" + dtype + R"(", "data": )" + data + "}}"); };
    const std::string shape = R"( holds texts YYYY-MM-DD[THH[:MM[:SS[.f]]]] no finer than its unit, or "NaT")";
    EXPECT_EQ(array("datetime64[ns]", R"(["2024-03-01T10:20:30.123456789"])"), "");
    EXPECT_EQ(array("timedelta64[h]", R"(["NaT", -3])"), "");
    EXPECT_EQ(array("datetime64[D]", R"(["2024-03-01T10"])"), "plot: an array of datetime64[D]" + shape);
    EXPECT_EQ(array("datetime64[ns]", R"(["1500-01-01"])"), "plot: an array of datetime64[ns]" + shape);
    EXPECT_EQ(array("datetime64[D]", R"(["2024-02-30"])"), "plot: an array of datetime64[D]" + shape);
    EXPECT_EQ(array("datetime64", R"(["2024-03-01"])"), "plot: the unit of datetime64 must be one of [D], [h], [m], [s], [ms], [us], [ns]");
    EXPECT_EQ(array("timedelta64[s]", "[1.5]"), "plot: an array of timedelta64[s] holds whole numbers (less than 1e9), or \"NaT\"");
    EXPECT_EQ(readable(R"({"$timedelta": [1, 2]})"), "plot: {\"$timedelta\": ...} must be [days, seconds, microseconds], whole numbers");
    EXPECT_EQ(readable(R"({"$slice": [null, 5, -2]})"), "");
    EXPECT_EQ(readable(R"({"$slice": [0.5]})"), "plot: {\"$slice\": ...} must be one to three whole numbers or nulls, and nothing else");
    // categories that an Axes sharing the axis would have to move
    const std::string twin = texts + R"({"on": "axs[0]", "call": "twinx", "as": "t"}, {"on": "t", "call": "plot", "args": )";
    EXPECT_EQ(draw(kSubplots + twin + R"([["a", "b", "c"], [1, 2, 3]]})").error, "");
    EXPECT_EQ(draw(kSubplots + twin + R"([["b", "a"], [1, 2]]})").error, "t.plot: categories other than those of an Axes that shares the axis are not supported yet");
}

// The dividers of mpl_toolkits.axes_grid1, their sizes and their cells
TEST(DividerCalls, SayWhatTheyCannotTake) {
    const auto on = [](const std::string& calls) {
        return draw(kSubplots + R"({"on": "axes_grid1", "call": "make_axes_locatable", "args": [{"$ref": "axs[0]"}], "as": "d"}, {"on": "axes_size", "call": "Fixed", "args": [1], "as": "s"},
            {"on": "axes_divider", "call": "HBoxDivider", "args": [{"$ref": "fig"}, 111], "kwargs": {"horizontal": [{"$ref": "s"}], "vertical": [{"$ref": "s"}]}, "as": "h"}, )" + calls).error;
    };
    const auto call = [&](const std::string& who, const std::string& name, const std::string& args, const std::string& kwargs = "{}") {
        return on(R"({"on": ")" + who + R"(", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + R"(, "as": "x"})");
    };
    EXPECT_EQ(call("d", "append_axes", R"(["right", "5%"])"), "");
    EXPECT_EQ(call("d", "append_axes", R"(["middle", 1])"), "d.append_axes: 'middle' is not a valid value for position; supported values are 'left', 'right', 'bottom', 'top'");
    for (const char* size : {R"("5")", R"("a%")", R"("%")", R"("")", "null", "[1]", R"({"$ref": "axs[0]"})"})
        EXPECT_EQ(call("d", "append_axes", std::string(R"(["right", )") + size + "]"), "d.append_axes: a size must be a number of inches, a percentage such as \"5%\" or one that axes_size made") << size;
    EXPECT_EQ(call("d", "append_axes", R"(["right"])"), "d.append_axes: missing required argument 'size'");
    EXPECT_EQ(call("d", "append_axes", R"(["right", 1])", R"({"wobble": 1})"), "d.append_axes: unsupported keyword wobble");
    EXPECT_EQ(call("h", "append_axes", R"(["right", 1])"), "h.append_axes is not supported yet");
    EXPECT_EQ(call("d", "set_aspect", "[1]"), "d.set_aspect: aspect must be true or false");
    EXPECT_EQ(call("d", "set_position", "[[0, 0, 1]]"), "d.set_position: pos must be four finite numbers: left, bottom, width, height");
    EXPECT_EQ(call("d", "set_horizontal", "[[1]]"), "d.set_horizontal: the sizes must be a list of what axes_size made");
    EXPECT_EQ(call("d", "new_locator", "[1, 0]"), "d.new_locator: nx must be the number of one of the divider's cells, from 0");
    EXPECT_EQ(call("d", "new_locator", "[0]"), "d.new_locator: missing required argument: 'ny'");
    EXPECT_EQ(call("h", "new_locator", "[0, 2]"), "h.new_locator: nx1 must be the number of one of the divider's cells, from 0");
    EXPECT_EQ(call("axes_grid1", "make_axes_locatable", "[1]"), "axes_grid1.make_axes_locatable: axes must name an Axes ({\"$ref\": name})");
    EXPECT_EQ(call("axes_grid1", "HBoxDivider", R"([{"$ref": "fig"}, 111])"), "axes_grid1.HBoxDivider is not supported yet");
    EXPECT_EQ(call("axes_grid1", "Divider", "[1, 2]"), "axes_grid1.Divider: the first argument must name the figure ({\"$ref\": name})");
    EXPECT_EQ(call("axes_size", "AxesX", R"([{"$ref": "axs[0]"}, "axes"])"), "axes_size.AxesX: ref_ax must be set when aspect='axes'");
    EXPECT_EQ(call("axes_size", "Fraction", R"([0.5, 1])"), "axes_size.Fraction: ref_size must be a size that axes_size made ({\"$ref\": name})");
    EXPECT_EQ(call("axes_size", "MaxWidth", "[[]]"), "axes_size.MaxWidth is not supported yet");
    EXPECT_EQ(call("axs[0]", "set_axes_locator", "[1]"), "axs[0].set_axes_locator: locator must be null or what a divider's new_locator gave ({\"$ref\": name})");
    // what is wrong only when the Axes are placed
    const std::string placed = R"({"on": "h", "call": "new_locator", "args": [0], "as": "l"}, {"on": "axs[0]", "call": "set_axes_locator", "args": [{"$ref": "l"}]}, )";
    EXPECT_NE(on(placed + R"({"on": "h", "call": "set_horizontal", "args": [[]]})"), "");
    EXPECT_NE(on(placed + R"({"on": "h", "call": "set_vertical", "args": [[]]})"), "");
    EXPECT_NE(on(placed + R"({"on": "h", "call": "set_vertical", "args": [[{"$ref": "s"}]]})"), "");  // (nothing that may grow)
    EXPECT_EQ(on(placed + R"({"on": "h", "call": "set_vertical", "args": [[]]}, {"on": "axs[0]", "call": "set_axes_locator", "args": [null]})"), "");
    EXPECT_NE(on(placed + R"({"on": "h", "call": "set_vertical", "args": [[{"$ref": "s"}, {"$ref": "s"}]]})").find("as many horizontal as vertical sizes"), std::string::npos);
    // a cell that the lists no longer have, across or up
    const std::string cells = R"({"on": "axes_size", "call": "Scaled", "args": [1], "as": "one"}, {"on": "axes_grid1", "call": "Divider", "args": [{"$ref": "fig"}, [0.1, 0.1, 0.8, 0.8],
        [{"$ref": "one"}, {"$ref": "one"}], [{"$ref": "one"}, {"$ref": "one"}]], "as": "c"}, {"on": "c", "call": "new_locator", "args": [1, 1], "as": "l"},
        {"on": "axs[0]", "call": "set_axes_locator", "args": [{"$ref": "l"}]})";
    EXPECT_EQ(on(cells), "");
    for (const char* list : {"set_horizontal", "set_vertical"})
        EXPECT_NE(on(cells + R"(, {"on": "c", "call": ")" + list + R"(", "args": [[{"$ref": "one"}]]})").find("a divider's cell is outside its sizes"), std::string::npos) << list;
}

// The grids of mpl_toolkits.axes_grid1 and the Axes they name
TEST(GridCalls, SayWhatTheyCannotTake) {
    const auto grid = [](const std::string& args, const std::string& kwargs = "{}", const std::string& more = "", const char* kind = "ImageGrid") {
        return draw(R"({"call": "figure", "as": ["fig"]}, {"on": "axes_grid1", "call": ")" + std::string(kind) + R"(", "args": [{"$ref": "fig"}, )" + args + R"(], "kwargs": )" + kwargs + R"(, "as": "grid"})" + more).error;
    };
    EXPECT_EQ(grid("111, [1, 2]"), "");
    EXPECT_EQ(grid("[1, 1, 1], [1, 2]", "{}", "", "Grid"), "");
    EXPECT_EQ(grid("[1, 1], [1, 2]"), "axes_grid1.ImageGrid: Incorrect rect format");
    EXPECT_NE(grid("[0, 0, 1, null], [1, 2]"), "");
    EXPECT_NE(grid("\"a\", [1, 2]"), "");
    for (const char* shape : {"[0, 2]", "[1]", "2", "[1.5, 2]", "[101, 1]", "[true, 1]"}) EXPECT_EQ(grid(std::string("111, ") + shape), "axes_grid1.ImageGrid: nrows_ncols must be two integers from 1 to 100") << shape;
    EXPECT_EQ(grid("111, [100, 100]"), "axes_grid1.ImageGrid: more than 1000 Axes are not supported");
    for (const char* count : {"0", "3", "-1"}) EXPECT_EQ(grid(std::string("111, [1, 2], ") + count), "axes_grid1.ImageGrid: n_axes must be positive and not larger than nrows*ncols") << count;
    EXPECT_EQ(grid("111, [1, 2]", R"({"direction": "up"})"), "axes_grid1.ImageGrid: 'up' is not a valid value for direction");
    EXPECT_EQ(grid("111, [1, 2]", R"({"label_mode": "foo"})"), "axes_grid1.ImageGrid: 'foo' is not a valid value for label_mode");
    EXPECT_EQ(grid("111, [1, 2]", R"({"cbar_mode": "all"})"), "axes_grid1.ImageGrid: 'all' is not a valid value for cbar_mode");
    EXPECT_EQ(grid("111, [1, 2]", R"({"axes_pad": [1, 2, 3]})"), "axes_grid1.ImageGrid: axes_pad must be a number or a pair of them");
    EXPECT_EQ(grid("111, [1, 2]", R"({"cbar_mode": "each", "cbar_size": "wide"})").find("axes_grid1.ImageGrid: a size must be"), 0u);
    EXPECT_EQ(grid("111, [1, 2]", R"({"share_x": true})"), "axes_grid1.ImageGrid: got an unexpected keyword argument 'share_x'");
    EXPECT_EQ(grid("111, [1, 2]", R"({"axes_class": null})"), "axes_grid1.ImageGrid: axes_class is not supported yet");
    // fewer Axes than the bars at the edge, or than the columns, need
    EXPECT_EQ(grid("111, [3, 2], 2", R"({"cbar_mode": "edge"})"), "axes_grid1.ImageGrid: list index out of range");
    // the calls of a grid and of its Axes
    const auto then = [&](const std::string& call) { return grid("111, [1, 2]", R"({"cbar_mode": "single"})", ", " + call); };
    EXPECT_EQ(then(R"({"on": "grid.axes_row[0][1]", "call": "plot", "args": [[1, 2]]}, {"on": "grid", "call": "set_label_mode", "args": ["all"]})"), "");
    EXPECT_NE(then(R"({"on": "grid[2]", "call": "plot", "args": [[1, 2]]})"), "");
    EXPECT_EQ(then(R"({"on": "grid", "call": "set_axes_pad", "args": [1]})"), "grid.set_axes_pad: axes_pad must be a pair of numbers");
    EXPECT_EQ(then(R"({"on": "grid", "call": "set_label_mode", "args": ["foo"]})"), "grid.set_label_mode: 'foo' is not a valid value for mode; supported values are 'all', 'L', '1', 'keep'");
    EXPECT_EQ(then(R"({"on": "grid", "call": "get_vsize_hsize"})"), "grid.get_vsize_hsize is not supported yet");
    EXPECT_NE(then(R"({"on": "grid[0]", "call": "colorbar", "args": [1]})"), "");
    EXPECT_NE(then(R"({"on": "grid.cbar_axes[0]", "call": "colorbar", "args": [1]})"), "");
}

// The insets of mpl_toolkits.axes_grid1.inset_locator and the marks of what they show
TEST(InsetLocatorCalls, SayWhatTheyCannotTake) {
    const auto after = [](const std::string& calls) {
        return draw(R"({"call": "subplots", "args": [1, 2], "as": ["fig", "axs"]}, {"on": "axs[0]", "call": "plot", "args": [[1, 2]]}, )" + calls).error;
    };
    const auto inset = [&](const std::string& args, const std::string& kwargs = "{}", const char* call = "inset_axes") {
        return after(R"({"on": "inset_locator", "call": ")" + std::string(call) + R"(", "args": [{"$ref": "axs[0]"}, )" + args + R"(], "kwargs": )" + kwargs + R"(, "as": "ins"})");
    };
    EXPECT_EQ(inset("1, 1"), "");
    EXPECT_EQ(inset("\"30%\", 1, 10"), "");
    EXPECT_EQ(inset("1").find("inset_locator.inset_axes: "), 0u);
    EXPECT_EQ(inset("\"wide\", 1").find("inset_locator.inset_axes: a size must be"), 0u);
    for (const char* loc : {"\"up\"", "0", "11", "1.0", "true", "null"}) EXPECT_NE(inset(std::string("1, 1, ") + loc).find("is not a valid value for loc"), std::string::npos) << loc;
    EXPECT_EQ(inset("1, 1", R"({"borderpad": "a"})"), "inset_locator.inset_axes: borderpad must be a finite number or a pair of them");
    EXPECT_EQ(inset("1, 1", R"({"bbox_to_anchor": [1, 1]})"), "");
    EXPECT_NE(inset("\"40%\", 1", R"({"bbox_to_anchor": [1, 1]})").find("requires to provide a 4-tuple"), std::string::npos);
    EXPECT_EQ(inset("\"40%\", \"30%\"", R"({"bbox_transform": {"$ref": "axs[0].transAxes"}})"), "");  // (all of it, with a warning in matplotlib)
    EXPECT_EQ(inset("1, 1", R"({"axes_class": 1})"), "inset_locator.inset_axes: axes_class is not supported yet");
    EXPECT_NE(inset("1, 1", R"({"axes_kwargs": 1})"), "");
    EXPECT_NE(inset("1, 1", R"({"axes_kwargs": {"$dict": {"nothing": 1}}})"), "");
    EXPECT_EQ(inset("1, 1", R"({"zoom": 1})"), "inset_locator.inset_axes: got an unexpected keyword argument 'zoom'");
    EXPECT_EQ(inset("null", "{}", "zoomed_inset_axes"), "inset_locator.zoomed_inset_axes: zoom must be a finite number");
    EXPECT_EQ(inset("1", "{}", "InsetPosition"), "inset_locator.InsetPosition is not supported yet");
    EXPECT_EQ(after(R"({"on": "inset_locator", "call": "inset_axes", "args": [{"$ref": "fig"}, 1, 1]})"), "inset_locator.inset_axes: parent_axes must name an Axes ({\"$ref\": name})");
    const auto mark = [&](const std::string& args, const std::string& kwargs = "{}", const std::string& as = "[\"a\", \"b\", \"c\"]") {
        return after(R"({"on": "inset_locator", "call": "mark_inset", "args": [{"$ref": "axs[0]"}, )" + args + R"(], "kwargs": )" + kwargs + R"(, "as": )" + as + "}");
    };
    EXPECT_EQ(mark(R"({"$ref": "axs[1]"}, 1, 2)"), "");
    EXPECT_EQ(mark(R"({"$ref": "fig"}, 1, 2)"), "inset_locator.mark_inset: parent_axes and inset_axes must name Axes ({\"$ref\": name})");
    EXPECT_EQ(mark(R"({"$ref": "axs[1]"}, 1, 5)"), "inset_locator.mark_inset: loc2 must be 1, 2, 3 or 4");
    EXPECT_EQ(mark(R"({"$ref": "axs[1]"}, 1, 2)", R"({"transform": null})"), "inset_locator.mark_inset: transform should not be set");
    EXPECT_NE(mark(R"({"$ref": "axs[1]"}, 1, 2)", R"({"nothing": 1})"), "");
    EXPECT_EQ(mark(R"({"$ref": "axs[1]"}, 1, 2)", "{}", "[\"a\"]"), "inset_locator.mark_inset returns three patches: name none or three");
    // what they follow taken out of the figure: matplotlib draws the inset where it was
    for (const char* gone : {"axs[0]", "axs[1]"})
        EXPECT_EQ(after(R"({"on": "inset_locator", "call": "zoomed_inset_axes", "args": [{"$ref": "axs[0]"}, 1], "as": "ins"},
                           {"on": "inset_locator", "call": "mark_inset", "args": [{"$ref": "axs[1]"}, {"$ref": "axs[0]"}, 1, 2]}, {"on": "fig", "call": "delaxes", "args": [{"$ref": ")" + std::string(gone) + R"("}]})"), "") << gone;
}

// The boxes with something in them of mpl_toolkits.axes_grid1.anchored_artists
TEST(AnchoredArtistsCalls, SayWhatTheyCannotTake) {
    const auto made = [](const std::string& kind, const std::string& args, const std::string& kwargs = "{}", const std::string& more = "") {
        return draw(R"({"call": "subplots", "as": ["fig", "ax"]}, {"on": "anchored_artists", "call": ")" + kind + R"(", "args": [)" + args + R"(], "kwargs": )" + kwargs + R"(, "as": "a"})" + more).error;
    };
    const std::string data = R"({"$ref": "ax.transData"})", axes = R"({"$ref": "ax.transAxes"})", added = R"(, {"on": "ax", "call": "add_artist", "args": [{"$ref": "a"}]})";
    EXPECT_EQ(made("AnchoredSizeBar", data + ", 0.1, \"m\", 1", "{}", added + R"(, {"on": "a.txt_label", "call": "set_visible", "args": [false]})"), "");
    EXPECT_EQ(made("AnchoredSizeBar", "1, 0.1, \"m\", 1").find("anchored_artists.AnchoredSizeBar: "), 0u);
    EXPECT_EQ(made("AnchoredSizeBar", data + ", \"long\", \"m\", 1").find("anchored_artists.AnchoredSizeBar: "), 0u);
    EXPECT_EQ(made("AnchoredSizeBar", data + ", 1, \"m\", 11").find("anchored_artists.AnchoredSizeBar: 11 is not a valid value for loc"), 0u);
    EXPECT_EQ(made("AnchoredSizeBar", data + ", 1, \"m\", 1", R"({"size_vertical": "a"})"), "anchored_artists.AnchoredSizeBar: size_vertical must be a finite number");
    EXPECT_NE(made("AnchoredSizeBar", data + ", 1, \"m\", 1", R"({"color": "nothing"})"), "");
    EXPECT_NE(made("AnchoredSizeBar", data + ", 1, \"m\", 1", R"({"fontproperties": 3})"), "");
    EXPECT_EQ(made("AnchoredSizeBar", data + ", 1, \"m\", 1", R"({"child": null})"), "anchored_artists.AnchoredSizeBar: got multiple values for keyword argument 'child'");
    EXPECT_NE(made("AnchoredSizeBar", data + ", 1, \"m\", 1", R"({"nothing": 1})"), "");
    EXPECT_EQ(made("AnchoredDrawingArea", "40, 20, 0, 0, 1", R"({"prop": {"$dict": {"size": 5}}})", added), "");
    EXPECT_EQ(made("AnchoredDrawingArea", "40, null, 0, 0, 1"), "anchored_artists.AnchoredDrawingArea: height must be a finite number");
    EXPECT_NE(made("AnchoredAuxTransformBox", "null, 1"), "");
    EXPECT_EQ(made("AnchoredDirectionArrows", axes + ", \"X\", \"Y\"", "{}", added), "");
    EXPECT_EQ(made("AnchoredDirectionArrows", axes + ", \"\", \"\"", "{}", added), "");  // (no letters: empty paths)
    EXPECT_EQ(made("AnchoredDirectionArrows", axes + ", 1, \"Y\""), "anchored_artists.AnchoredDirectionArrows: label_x must be a text");
    EXPECT_NE(made("AnchoredDirectionArrows", axes + ", \"$\\\\nothing$\", \"Y\""), "");
    EXPECT_EQ(made("AnchoredDirectionArrows", axes + ", \"X\", \"Y\"", R"({"angle": "a"})"), "anchored_artists.AnchoredDirectionArrows: angle must be a finite number");
    EXPECT_NE(made("AnchoredDirectionArrows", axes + ", \"X\", \"Y\"", R"({"arrow_props": {"$dict": {"nothing": 1}}})"), "");
    EXPECT_NE(made("AnchoredDirectionArrows", axes + ", \"X\", \"Y\"", R"({"head_width": "a"})"), "");
    EXPECT_EQ(made("AnchoredEllipse", "1"), "anchored_artists.AnchoredEllipse is not supported yet");
    // made twice under one name, the first in the Axes
    EXPECT_EQ(made("AnchoredSizeBar", data + ", 0.1, \"m\", 1", "{}", added + R"(, {"on": "anchored_artists", "call": "AnchoredSizeBar", "args": [)" + data + R"(, 0.2, "n", 2], "as": "a"})" + added), "");
}

// The Axes that share a host's place (mpl_toolkits.axes_grid1.parasite_axes) and the three of axes_rgb
TEST(ParasiteCalls, SayWhatTheyCannotTake) {
    const auto host = [](const std::string& args, const std::string& kwargs = "{}", const std::string& more = "") {
        return draw(R"({"call": "figure", "as": ["fig"]}, {"on": "parasite_axes", "call": "host_subplot", "args": [)" + args + R"(], "kwargs": )" + kwargs + R"(, "as": "h"})" + more).error;
    };
    const auto then = [&](const std::string& calls) { return host("111", "{}", ", " + calls); };
    EXPECT_EQ(host("111"), "");
    EXPECT_EQ(host("[0.1, 0.1, 0.5, 0.5]", R"({"figure": {"$ref": "fig"}})"), "");
    EXPECT_EQ(draw(R"({"on": "parasite_axes", "call": "host_axes", "args": [111], "as": "h"})").error.find("parasite_axes.host_axes: this") , std::string::npos);
    EXPECT_EQ(host("114").find("parasite_axes.host_subplot"), 0u);
    EXPECT_EQ(host("111", R"({"axes_class": 1})"), "parasite_axes.host_subplot: axes_class must be one of axisartist's (Axes, Subplot, AxesZero, SubplotZero, HostAxes) or floating_axes.FloatingAxes");
    EXPECT_EQ(host("111", R"({"figure": 1})"), "parasite_axes.host_subplot: figure must name the figure ({\"$ref\": name})");
    EXPECT_EQ(host("111", R"({"projection": "polar"})"), "parasite_axes.host_subplot: got an unexpected keyword argument 'projection'");
    EXPECT_EQ(then(R"({"on": "parasite_axes", "call": "HostAxes"})"), "parasite_axes.HostAxes is not supported yet");
    EXPECT_NE(then(R"({"on": "h", "call": "twin", "args": [3]})"), "");
    EXPECT_EQ(then(R"({"on": "h", "call": "twinx", "kwargs": {"axes_class": 1}})"), "h.twinx: axes_class is not supported yet");
    EXPECT_EQ(then(R"({"on": "h", "call": "get_aux_axes", "kwargs": {"viewlim_mode": "same"}})").find("h.get_aux_axes: 'same' is not a valid value for mode"), 0u);
    EXPECT_EQ(then(R"({"on": "h", "call": "get_aux_axes", "kwargs": {"viewlim_mode": "transform"}})"), "h.get_aux_axes: viewlim_mode 'transform' needs a transform");
    EXPECT_EQ(then(R"({"on": "h", "call": "twinx", "as": "p"}, {"on": "p", "call": "twinx"})"), "p.twinx: a twin of a parasite Axes is not supported yet");
    EXPECT_EQ(then(R"({"on": "h", "call": "twinx", "as": "p"}, {"on": "h", "call": "clear"})"), "h.clear: clearing parasite Axes or their host is not supported yet");
    // one that was removed can still be called, and removed again
    EXPECT_EQ(then(R"({"on": "h", "call": "twin", "as": "p"}, {"on": "p", "call": "remove"}, {"on": "p", "call": "plot", "args": [[1, 2]]}, {"on": "h", "call": "set_xlim", "args": [0, 3]}, {"on": "p", "call": "remove"})"), "");
    EXPECT_EQ(then(R"({"on": "h", "call": "twinx", "as": "p"}, {"on": "fig", "call": "delaxes", "args": [{"$ref": "h"}]}, {"on": "p", "call": "plot", "args": [[1, 2]]})"), "");
    // a transform that cannot be inverted
    EXPECT_NO_FATAL_FAILURE(then(R"({"on": "mtransforms", "call": "Affine2D", "as": "t"}, {"on": "t", "call": "scale", "args": [0]}, {"on": "h", "call": "twin", "args": [{"$ref": "t"}]}, {"on": "h", "call": "set_xlim", "args": [0, 3]})"));
}
TEST(RgbAxesCalls, SayWhatTheyCannotTake) {
    const auto after = [](const std::string& call) { return draw(R"({"call": "subplots", "as": ["fig", "ax"]}, )" + call).error; };
    EXPECT_EQ(after(R"({"on": "axes_rgb", "call": "make_rgb_axes", "args": [{"$ref": "ax"}], "as": ["r", "g", "b"]})"), "");
    EXPECT_EQ(after(R"({"on": "axes_rgb", "call": "make_rgb_axes", "args": [{"$ref": "ax"}], "as": "r"})"), "axes_rgb.make_rgb_axes returns three Axes: name none or three");
    EXPECT_EQ(after(R"({"on": "axes_rgb", "call": "make_rgb_axes", "args": [1]})"), "axes_rgb.make_rgb_axes: ax must name an Axes ({\"$ref\": name})");
    EXPECT_EQ(after(R"({"on": "axes_rgb", "call": "make_rgb_axes", "args": [{"$ref": "ax"}, "a"]})"), "axes_rgb.make_rgb_axes: pad must be a finite number");
    EXPECT_NE(after(R"({"on": "axes_rgb", "call": "RGBAxes", "args": [{"$ref": "fig"}, [0, 1]]})"), "");
    EXPECT_EQ(after(R"({"on": "axes_rgb", "call": "RGBAxes", "args": [{"$ref": "fig"}, 111], "kwargs": {"axes_class": null}})"), "axes_rgb.RGBAxes: axes_class is not supported yet");
    EXPECT_NE(after(R"({"on": "axes_rgb", "call": "RGBAxes", "args": [{"$ref": "fig"}, 111], "as": "rgb"}, {"on": "rgb", "call": "imshow_rgb", "args": [[[1]], [[1]], [[1]]]})"), "");
}

// The Axes of mpl_toolkits.axisartist and the axes they draw
TEST(AxisArtistCalls, SayWhatTheyCannotTake) {
    const auto made = [](const std::string& cls, const std::string& calls = "") {
        return draw(R"({"call": "figure", "as": ["fig"]}, {"on": "fig", "call": "add_subplot", "args": [111], "kwargs": {"axes_class": )" + cls + R"(}, "as": "ax"})" + (calls.empty() ? "" : ", " + calls)).error;
    };
    const std::string lines = R"({"$ref": "axisartist.Axes"})", not_ = "axes_class must be one of axisartist's (Axes, Subplot, AxesZero, SubplotZero, HostAxes) or floating_axes.FloatingAxes";
    for (const char* cls : {"Axes", "Subplot", "AxesZero", "SubplotZero"}) EXPECT_EQ(made(R"({"$ref": "axisartist.)" + std::string(cls) + "\"}"), "") << cls;
    EXPECT_EQ(made("null", R"({"on": "ax", "call": "plot", "args": [[1, 2]]})"), "");
    EXPECT_EQ(made("1"), "fig.add_subplot: " + not_);
    EXPECT_EQ(made(R"({"$ref": "fig"})"), "fig.add_subplot: " + not_);
    // (refused as the file is read)
    const auto read = [](const std::string& call) {
        std::string why;
        const auto figure = calculate_plot::model::parseFigure(R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, )" + call + "]}", &why);
        return figure ? std::string() : why;
    };
    EXPECT_NE(read(R"({"on": "fig", "call": "add_subplot", "kwargs": {"axes_class": {"$ref": "axisartist.OtherAxes"}}})"), "");
    EXPECT_NE(read(R"({"on": "ax.axis['left' 'top']", "call": "toggle"})"), "");
    EXPECT_NE(read(R"({"on": "ax.axis['left\"]", "call": "toggle"})"), "");
    EXPECT_NE(read(R"({"on": "ax.axis[]", "call": "toggle"})"), "");
    EXPECT_NE(read(R"({"on": "ax.axis['a);b']", "call": "toggle"})"), "");
    EXPECT_NE(read(R"({"on": "ax.axis", "call": "__setitem__", "args": ["a"]})").find("__setitem__ takes a key and a value"), std::string::npos);
    EXPECT_NE(read(R"({"on": "ax.axis", "call": "__setitem__", "args": ["a", 1], "as": "b"})"), "");
    EXPECT_NE(draw(R"({"call": "figure", "as": ["fig"]}, {"on": "fig", "call": "add_subplot", "kwargs": {"axes_class": {"$ref": "axisartist.Axes"}, "projection": "polar"}})").error, "");
    const auto then = [&](const std::string& call) { return made(lines, call); };
    // names of axes, one or several
    EXPECT_EQ(then(R"({"on": "ax.axis[:]", "call": "toggle", "kwargs": {"all": false}})"), "");
    EXPECT_NE(then(R"({"on": "ax.axis['middle']", "call": "toggle"})").find("KeyError: 'middle'"), std::string::npos);
    EXPECT_NE(then(R"({"on": "ax.axis['left', 'none']", "call": "toggle"})").find("KeyError: 'none'"), std::string::npos);
    EXPECT_NE(then(R"({"on": "ax.axis['left'].nothing", "call": "set_visible", "args": [true]})"), "");
    EXPECT_EQ(then(R"({"on": "ax.axis['left', 'top'].major_ticks", "call": "set_ticksize", "args": [3]})"), "");
    EXPECT_NE(draw(R"({"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax.axis['left']", "call": "toggle"})").error, "");  // (an Axes of matplotlib's own)
    // what they take
    EXPECT_EQ(then(R"({"on": "ax.axis['left']", "call": "set_axis_direction", "args": ["up"]})"), "ax.axis['left'].set_axis_direction: give it 'left', 'right', 'top' or 'bottom'");
    EXPECT_EQ(then(R"({"on": "ax.axis['left']", "call": "set_ticklabel_direction", "args": ["left"]})"), "ax.axis['left'].set_ticklabel_direction: give it '+' or '-'");
    EXPECT_EQ(then(R"({"on": "ax.axis['left']", "call": "set_axisline_style", "args": ["->,size=2"]})"), "");
    EXPECT_EQ(then(R"({"on": "ax.axis['left']", "call": "set_axisline_style", "args": ["=>"]})"), "ax.axis['left'].set_axisline_style: Unknown style: '=>'");
    EXPECT_EQ(then(R"({"on": "ax.axis['left']", "call": "set_axisline_style", "args": ["->,size"]})"), "ax.axis['left'].set_axisline_style: Incorrect style argument: 'size'");
    EXPECT_EQ(then(R"({"on": "ax.axis['left']", "call": "set_axisline_style", "args": ["->"], "kwargs": {"facecolor": "r"}})"), "ax.axis['left'].set_axisline_style: got an unexpected keyword argument 'facecolor'");
    EXPECT_NE(then(R"({"on": "ax.axis['left'].major_ticks", "call": "set_tick_direction", "args": ["up"]})"), "");
    EXPECT_NE(then(R"({"on": "ax.axis['left'].major_ticklabels", "call": "set_pad", "args": ["a"]})"), "");
    EXPECT_NE(then(R"({"on": "ax.axis['left'].label", "call": "set_color", "args": ["nothing"]})"), "");
    EXPECT_EQ(then(R"({"on": "ax.axis['left'].label", "call": "set_color", "args": ["auto"]})"), "");
    EXPECT_EQ(then(R"({"on": "ax", "call": "new_fixed_axis", "args": ["middle"]})"), "ax.new_fixed_axis: loc must be 'left', 'right', 'top' or 'bottom'");
    EXPECT_EQ(then(R"({"on": "ax", "call": "new_floating_axis", "args": [2, 0]})"), "ax.new_floating_axis: nth_coord must be 0 or 1");
    EXPECT_EQ(then(R"({"on": "ax", "call": "new_floating_axis", "args": [0, null]})"), "ax.new_floating_axis: value must be a finite number");
    EXPECT_EQ(then(R"({"on": "ax", "call": "clear"})"), "");
    EXPECT_EQ(then(R"({"on": "ax", "call": "clear", "args": [1]})"), then(R"({"on": "ax", "call": "cla", "args": [1]})").replace(0, 6, "ax.clear"));
    EXPECT_EQ(then(R"({"on": "ax", "call": "new_floating_axis", "args": [0, 1], "as": "f"}, {"on": "f", "call": "get_helper", "as": "h"}, {"on": "h", "call": "set_extremes", "args": [0, 1]})"),
              "h.set_extremes: only the floating axes of a curvilinear grid have extremes");
    // ax.axis["name"] = an axis
    const std::string floating = R"({"on": "ax", "call": "new_floating_axis", "args": [0, 0.5], "as": "f"}, )";
    EXPECT_EQ(then(floating + R"({"on": "ax.axis", "call": "__setitem__", "args": ["left", {"$ref": "f"}]}, {"on": "f.label", "call": "set_text", "args": ["a"]})"), "");
    EXPECT_NE(then(R"({"on": "ax.axis", "call": "__setitem__", "args": ["a", {"$ref": "ax"}]})"), "");
    EXPECT_NE(then(R"({"on": "ax", "call": "__setitem__", "args": ["a", 1]})"), "");
}

// The grids of mpl_toolkits.axisartist: grid_finder, angle_helper, grid_helper_curvelinear and floating_axes
// The axes that a grid helper makes, and the extremes of a floating one
TEST(CurvedGridCalls, OfAGridHelperSayWhatTheyCannotTake) {
    const auto then = [](const std::string& calls) {
        return draw(R"({"call": "figure", "as": ["fig"]}, {"on": "mtransforms", "call": "Affine2D", "as": "t"}, {"on": "grid_helper_curvelinear", "call": "GridHelperCurveLinear", "args": [{"$ref": "t"}], "as": "gh"},
            {"on": "fig", "call": "add_subplot", "args": [121], "kwargs": {"axes_class": {"$ref": "axisartist.Axes"}, "grid_helper": {"$ref": "gh"}}, "as": "ax"}, {"on": "fig", "call": "add_subplot", "args": [122], "as": "bx"}, )" + calls).error;
    };
    const auto made = [&](const std::string& call, const std::string& args, const std::string& kwargs) {
        return then(R"({"on": "gh", "call": ")" + call + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + R"(, "as": "a"})");
    };
    const std::string in = R"({"axes": {"$ref": "ax"}})", fixed = "gh.new_fixed_axis: ", floating = "gh.new_floating_axis: ";
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", in), "");
    EXPECT_EQ(made("new_floating_axis", "[0, 0.5]", in), "");
    EXPECT_EQ(made("new_other", "[]", in), "gh.new_other is not supported yet");
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", "{}"), fixed + "give it axes, the Axes to draw it in");
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", R"({"axes": {"$ref": "bx"}})"), fixed + "axes must be an axisartist Axes");
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", R"({"axes": 3})"), fixed + "axes must be an axisartist Axes");
    EXPECT_EQ(made("new_fixed_axis", R"(["middle"])", in), fixed + "loc must be 'left', 'right', 'top' or 'bottom'");
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", R"({"axes": {"$ref": "ax"}, "axis_direction": 1})"), fixed + "axis_direction must be 'left', 'right', 'top' or 'bottom'");
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", R"({"axes": {"$ref": "ax"}, "nth_coord": 2})"), fixed + "nth_coord must be 0 or 1");
    EXPECT_NE(made("new_fixed_axis", R"(["left"])", R"({"axes": {"$ref": "ax"}, "offset": [1, 1]})"), "");
    EXPECT_EQ(made("new_fixed_axis", R"(["left"])", R"({"axes": {"$ref": "ax"}, "other": 1})"), fixed + "got an unexpected keyword argument 'other'");
    EXPECT_EQ(made("new_floating_axis", "[null, 0.5]", in), floating + "nth_coord must be 0 or 1");
    EXPECT_EQ(made("new_floating_axis", R"([1, "a"])", in), floating + "value must be a finite number");
    const auto helper = [&](const std::string& on, const std::string& call, const std::string& args) {
        return then(R"({"on": "ax", "call": "new_floating_axis", "args": [0, 0.5], "as": "f"}, {"on": ")" + on + R"(", "call": "get_helper", "as": "h"}, {"on": "h", "call": ")" + call + R"(", "args": )" + args + "}");
    };
    EXPECT_EQ(helper("f", "set_extremes", "[null, 0.5]"), "");
    EXPECT_EQ(helper("f", "set_extremes", "[0]"), "h.set_extremes: e1 and e2 must be finite numbers or None");
    EXPECT_EQ(helper("f", "set_extremes", R"(["a", 1])"), "h.set_extremes: e1 and e2 must be finite numbers or None");
    EXPECT_EQ(helper("f", "update_lim", "[]"), "h.update_lim is not supported yet");
    EXPECT_EQ(helper("ax.axis['left']", "set_extremes", "[0, 1]"), "h.set_extremes: only the floating axes of a curvilinear grid have extremes");
}

// ax.axis of the Axes of axes_grid1: its sides
TEST(AxisSideCalls, SayWhatTheyCannotTake) {
    const auto then = [](const std::string& on, const std::string& call, const std::string& args) {
        return draw(R"({"on": "parasite_axes", "call": "host_subplot", "args": [121], "as": "host"}, {"call": "subplot", "args": [122], "as": "plain"}, {"on": ")" + on + R"(", "call": ")" + call + R"(", "args": )" + args + "}").error;
    };
    EXPECT_EQ(then("host.axis['left']", "toggle", "[false]"), "");
    EXPECT_EQ(then("host.axis['left']", "toggle", "[1, 2, 3, 4, 5]").empty(), false);
    EXPECT_EQ(then("host.axis[:]", "set_visible", "[false]"), "");
    EXPECT_EQ(then("host.axis['left']", "set_label", "[[1]]"), "host.axis['left'].set_label: the text must be a string");
    EXPECT_EQ(then("host.axis['left']", "set_zorder", "[1]"), "host.axis['left'].set_zorder is not supported yet");
    EXPECT_NE(then("host.axis['middle']", "toggle", "[]"), "");
    EXPECT_NE(then("host.axis['left'].major_ticks", "set_color", R"(["r"])"), "");
    EXPECT_NE(then("host.axis", "__setitem__", R"(["left", {"$ref": "host"}])"), "");
    EXPECT_NE(then("plain.axis['left']", "toggle", "[false]"), "");
}

TEST(CurvedGridCalls, SayWhatTheyCannotTake) {
    const auto then = [](const std::string& calls) {
        return draw(R"({"call": "figure", "as": ["fig"]}, {"on": "mtransforms", "call": "Affine2D", "as": "t"}, {"on": "grid_finder", "call": "MaxNLocator", "args": [4], "as": "l"}, {"on": "grid_finder", "call": "FormatterPrettyPrint", "as": "p"}, )" + calls).error;
    };
    const auto part = [&](const std::string& on, const std::string& call, const std::string& args, const std::string& kwargs = "{}") {
        return then(R"({"on": ")" + on + R"(", "call": ")" + call + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + R"(, "as": "a"})");
    };
    EXPECT_EQ(part("grid_finder", "MaxNLocator", "[]", R"({"steps": [1, 2, 5, 10], "prune": "both", "trim": false})"), "");
    EXPECT_EQ(part("grid_finder", "MaxNLocator", "[]", R"({"other": 1})"), "grid_finder.MaxNLocator: got an unexpected keyword argument 'other'");
    EXPECT_NE(part("grid_finder", "MaxNLocator", R"(["many"])"), "");
    EXPECT_EQ(part("grid_finder", "FixedLocator", R"(["a"])"), "grid_finder.FixedLocator: locs must be a list of numbers");
    EXPECT_NE(part("grid_finder", "FixedLocator", "[]"), "");
    EXPECT_EQ(part("grid_finder", "GridFinder", "[]"), "grid_finder.GridFinder is not supported yet");
    EXPECT_EQ(part("grid_finder", "DictFormatter", R"([{"$dict": [[1, "one"]]}])", R"({"formatter": {"$ref": "p"}})"), "");
    EXPECT_EQ(part("grid_finder", "DictFormatter", R"([{"$dict": [[1, "one"]]}])", R"({"formatter": {"$ref": "l"}})"), "grid_finder.DictFormatter: formatter must be one that grid_finder or angle_helper made");
    EXPECT_NE(part("grid_finder", "DictFormatter", R"([{"$dict": {"a": "one"}}])"), "");
    EXPECT_NE(part("grid_finder", "DictFormatter", R"([{"$dict": [[1, 2]]}])"), "");
    EXPECT_EQ(part("angle_helper", "LocatorDMS", "[0]"), "angle_helper.LocatorDMS: nbins must be a number above 0");
    EXPECT_EQ(part("angle_helper", "LocatorHM", "[4, false]"), "");
    EXPECT_EQ(part("angle_helper", "ExtremeFinderCycle", "[0, 5]"), "angle_helper.ExtremeFinderCycle: nx and ny must be whole numbers from 1 to 1000");
    EXPECT_EQ(part("angle_helper", "ExtremeFinderCycle", "[5, 5]", R"({"lon_cycle": "a"})"), "angle_helper.ExtremeFinderCycle: lon_cycle must be a finite number or None");
    EXPECT_NE(part("angle_helper", "ExtremeFinderCycle", "[5, 5]", R"({"lat_minmax": 3})"), "");
    EXPECT_EQ(part("PolarAxes", "PolarTransform", "[]"), "");
    EXPECT_EQ(part("PolarAxes", "PolarAffine", "[]"), "PolarAxes.PolarAffine is not supported yet");
    // the grids
    const std::string curved = "grid_helper_curvelinear", floating = "floating_axes", make = "GridHelperCurveLinear";
    EXPECT_NE(part(curved, make, "[1]"), "");
    EXPECT_EQ(part(curved, make, R"([{"$ref": "t"}, {"$ref": "l"}])"), curved + "." + make + ": extreme_finder must be one that grid_finder or angle_helper made");
    EXPECT_EQ(part(curved, make, R"([{"$ref": "t"}])", R"({"grid_locator2": {"$ref": "p"}})"), curved + "." + make + ": grid_locator2 must be a locator that grid_finder or angle_helper made");
    EXPECT_EQ(part(curved, make, R"([{"$ref": "t"}])", R"({"tick_formatter1": {"$ref": "l"}})"), curved + "." + make + ": tick_formatter1 must be a formatter that grid_finder or angle_helper made");
    EXPECT_EQ(part(curved, make, R"([[{"$lambda": ["x", "y"]}]])"), curved + "." + make + ": 'aux_trans' must be either a Transform instance or a pair of callables");
    EXPECT_NE(part(curved, make, R"([[{"$lambda": "x"}, {"$lambda": "x"}]])"), "");
    EXPECT_NE(part(curved, make, R"([[{"$lambda": ["x", "y + 1 / 0"]}, {"$lambda": ["x", "y"]}]])").find("division by zero"), std::string::npos);
    EXPECT_EQ(then(R"({"on": "t", "call": "scale", "args": [0]}, {"on": "grid_helper_curvelinear", "call": "GridHelperCurveLinear", "args": [{"$ref": "t"}]})"), curved + "." + make + ": Singular matrix");
    EXPECT_NE(part(floating, make, R"([{"$ref": "t"}])"), "");
    EXPECT_EQ(part(floating, make, R"([{"$ref": "t"}, [0, 1, 2]])"), floating + "." + make + ": extremes must be four numbers: x0, x1, y0, y1");
    // the Axes that take them
    const auto axes = [&](const std::string& kwargs, const std::string& more = "") {
        return then(R"({"on": "grid_helper_curvelinear", "call": "GridHelperCurveLinear", "args": [{"$ref": "t"}], "as": "g"}, {"on": "floating_axes", "call": "GridHelperCurveLinear", "args": [{"$ref": "t"}, [0, 1, 0, 1]], "as": "f"}, {"on": "fig", "call": "add_subplot", "kwargs": )" + kwargs + R"(, "as": "ax"})" + more);
    };
    EXPECT_NE(axes(R"({"grid_helper": {"$ref": "g"}})"), "");
    EXPECT_NE(axes(R"({"axes_class": {"$ref": "axisartist.Axes"}, "grid_helper": {"$ref": "t"}})"), "");
    EXPECT_NE(axes(R"({"axes_class": {"$ref": "floating_axes.FloatingAxes"}})"), "");
    EXPECT_NE(axes(R"({"axes_class": {"$ref": "floating_axes.FloatingAxes"}, "grid_helper": {"$ref": "g"}})"), "");
    EXPECT_EQ(axes(R"({"axes_class": {"$ref": "floating_axes.FloatingAxes"}, "grid_helper": {"$ref": "f"}})"), "");
    EXPECT_EQ(axes(R"({"axes_class": {"$ref": "axisartist.Axes"}, "grid_helper": {"$ref": "g"}})", R"(, {"on": "ax", "call": "new_fixed_axis", "args": ["left"], "kwargs": {"offset": [10, 0]}})"),
              "ax.new_fixed_axis: matplotlib leaves out the offset of an axis of a curvilinear grid; ask for none");
    // refused as the file is read
    const auto read = [](const std::string& value) {
        std::string why;
        const auto figure = calculate_plot::model::parseFigure(R"({"version": 1, "calls": [{"on": "grid_finder", "call": "DictFormatter", "args": [)" + value + "]}]}", &why);
        return figure ? std::string() : why;
    };
    EXPECT_NE(read(R"({"$dict": [["a", "one"]]})"), "");
    EXPECT_NE(read(R"({"$dict": [[1, "one", 2]]})"), "");
    EXPECT_NE(read(R"({"$lambda": ["x"]})"), "");
    EXPECT_NE(read(R"({"$lambda": ["x", "z"]})"), "");
    EXPECT_NE(read(R"({"$lambda": ["x", "2"]})"), "");
    EXPECT_NE(read(R"({"$lambda": "x + y"})"), "");
}

// The boxes of matplotlib.offsetbox
TEST(OffsetboxCalls, SayWhatTheyCannotTake) {
    const auto on = [](const std::string& calls) {
        return draw(kSubplots + R"({"on": "offsetbox", "call": "TextArea", "args": ["t"], "as": "t"}, {"on": "offsetbox", "call": "DrawingArea", "args": [10, 10], "as": "d"},
            {"on": "mpatches", "call": "Circle", "args": [[0, 0]], "as": "c"}, )" + calls).error;
    };
    const auto made = [&](const std::string& name, const std::string& args, const std::string& kwargs = "{}") {
        return on(R"({"on": "offsetbox", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + R"(, "as": "x"})");
    };
    EXPECT_EQ(made("AnchoredText", R"(["s", 10])"), "");
    EXPECT_EQ(made("AnchoredText", R"(["s", 0])").find("offsetbox.AnchoredText: 0 is not a valid value for loc"), 0u);
    EXPECT_EQ(made("AnchoredText", R"(["s", "best"])").find("offsetbox.AnchoredText: 'best' is not a valid value for loc"), 0u);
    EXPECT_EQ(made("AnchoredText", R"(["s", 1])", R"({"prop": {"$dict": {"va": "top"}}})"), "offsetbox.AnchoredText: Mixing verticalalignment with AnchoredText is not supported.");
    EXPECT_EQ(made("AnchoredText", R"(["s", 1])", R"({"bbox_to_anchor": [1, 2, 3]})"), "offsetbox.AnchoredText: bbox_to_anchor must be (x, y) or (x, y, width, height), or None");
    EXPECT_EQ(made("AnchoredText", R"(["s", 1])", R"({"borderpad": "a"})"), "offsetbox.AnchoredText: borderpad must be a finite number or a pair of them");
    EXPECT_EQ(made("AnchoredText", R"(["s", 1])", R"({"wobble": 1})"), "offsetbox.AnchoredText: unsupported keyword wobble");
    EXPECT_EQ(made("AnchoredOffsetbox", "[1]"), "offsetbox.AnchoredOffsetbox: child must be a box the figure file made (offsetbox)");
    EXPECT_EQ(made("AnchoredOffsetbox", "[1]", R"({"child": {"$ref": "t"}, "prop": {"$dict": {"color": "r"}}})"), "offsetbox.AnchoredOffsetbox: prop: got an unexpected keyword argument 'color'");
    EXPECT_EQ(made("TextArea", "[]"), "offsetbox.TextArea: missing required argument 's'");
    EXPECT_EQ(made("DrawingArea", R"(["a", 1])"), "offsetbox.DrawingArea: width must be a finite number");
    EXPECT_EQ(made("DrawingArea", "[1, 1]", R"({"colour": 1})"), "offsetbox.DrawingArea: got an unexpected keyword argument 'colour'");
    EXPECT_EQ(made("AuxTransformBox", "[1]").find("offsetbox.AuxTransformBox: aux_transform must be a transform"), 0u);
    EXPECT_EQ(made("HPacker", "[]"), "offsetbox.HPacker: children must be a list of boxes");
    EXPECT_EQ(made("HPacker", "[]", R"({"children": [{"$ref": "c"}]})"), "offsetbox.HPacker: children must be boxes the figure file made (offsetbox)");
    EXPECT_EQ(made("VPacker", "[]", R"({"children": [{"$ref": "t"}], "align": "middle"})"), "offsetbox.VPacker: 'middle' is not a valid value for align");
    EXPECT_EQ(made("VPacker", "[]", R"({"children": [{"$ref": "t"}], "mode": "loose"})"), "offsetbox.VPacker: 'loose' is not a valid value for mode");
    EXPECT_EQ(made("PaddedBox", "[1]"), "offsetbox.PaddedBox: child must be a box the figure file made (offsetbox)");
    EXPECT_EQ(made("OffsetImage", "[1]").find("offsetbox.OffsetImage: "), 0u);
    EXPECT_EQ(made("AnnotationBbox", R"([{"$ref": "t"}, [0, 0]])", R"({"xycoords": "offset points"})"), "offsetbox.AnnotationBbox: xycoords cannot be an offset coordinate");
    EXPECT_EQ(made("AnnotationBbox", R"([{"$ref": "t"}, [0, 0]])", R"({"boxcoords": "offset fontsize"})"), "offsetbox.AnnotationBbox: 'AnnotationBbox' object has no attribute 'get_size'");
    EXPECT_EQ(made("AnnotationBbox", R"([{"$ref": "t"}, [0, 0]])", R"({"arrowprops": 1})"), "offsetbox.AnnotationBbox: arrowprops must be a dict ({\"$dict\": {...}}) or None");
    EXPECT_EQ(made("DraggableOffsetBox", "[1, 2]"), "offsetbox.DraggableOffsetBox is not supported yet");
    // what is put in them, and where they are put
    EXPECT_EQ(on(R"({"on": "d", "call": "add_artist", "args": [{"$ref": "t"}]})"), "d.add_artist: give it a patch or a collection the figure file made and no Axes has");
    EXPECT_EQ(on(R"({"on": "axs[0]", "call": "add_patch", "args": [{"$ref": "c"}]}, {"on": "d", "call": "add_artist", "args": [{"$ref": "c"}]})"),
              "d.add_artist: give it a patch or a collection the figure file made and no Axes has");
    EXPECT_EQ(on(R"({"on": "d", "call": "set_width", "args": [null]})"), "d.set_width: width must be a finite number");
    EXPECT_EQ(on(R"({"on": "t", "call": "set_zoom", "args": [2]})"), "t.set_zoom: unsupported keyword zoom");
    const std::string placed = "fig.add_artist: a box placed by an Axes must be added to one (or give it a bbox_to_anchor, or coordinates of the figure)";
    EXPECT_EQ(on(R"({"on": "offsetbox", "call": "AnchoredText", "args": ["s", 1], "as": "a"}, {"on": "fig", "call": "add_artist", "args": [{"$ref": "a"}]})"), placed);
    EXPECT_EQ(on(R"({"on": "offsetbox", "call": "AnnotationBbox", "args": [{"$ref": "t"}, [0, 0]], "as": "a"}, {"on": "fig", "call": "add_artist", "args": [{"$ref": "a"}]})"), placed);
    // as matplotlib: nothing to measure
    const std::string anchored = R"({"on": "offsetbox", "call": "AnchoredOffsetbox", "args": [1], "kwargs": {"child": {"$ref": "b"}}, "as": "a"}, {"on": "axs[0]", "call": "add_artist", "args": [{"$ref": "a"}]})";
    EXPECT_EQ(on(R"({"on": "offsetbox", "call": "VPacker", "kwargs": {"children": []}, "as": "b"}, )" + anchored), "max() iterable argument is empty");
    EXPECT_EQ(on(R"({"on": "offsetbox", "call": "HPacker", "kwargs": {"children": []}, "as": "b"}, )" + anchored), "");
    EXPECT_EQ(on(R"({"on": "offsetbox", "call": "AuxTransformBox", "args": [{"$ref": "axs[0].transData"}], "as": "b"}, )" + anchored), "'bboxes' cannot be empty");
}

// Transforms made by a figure file
TEST(TransformCalls, SayWhatTheyCannotTake) {
    const auto made = [](const std::string& name, const std::string& args, const std::string& kwargs = "{}") {
        return draw(kSubplots + R"({"on": "mtransforms", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string data = R"({"$ref": "axs[0].transData"})", eye = R"({"$array": {"data": [[1, 0, 0], [0, 1, 0], [0, 0, 1]], "dtype": "float64"}})";
    EXPECT_EQ(made("Affine2D", "[" + eye + "]"), "");
    EXPECT_EQ(made("Affine2D", "[[[1, 0, 0], [0, 1, 0], [0, 0, 1]]]"), "mtransforms.Affine2D: the matrix must be an array of 3 by 3 numbers ({\"$array\": ...})");
    EXPECT_EQ(made("Affine2D", R"([{"$array": {"data": [[1, 0, 0], [0, 1, 0], [0, 1, 1]], "dtype": "float64"}}])"),
              "mtransforms.Affine2D: the last row of the matrix must be 0, 0, 1");
    EXPECT_EQ(made("offset_copy", "[" + data + "]", R"({"x": 1, "units": "points"})"), "mtransforms.offset_copy: For units of inches or points a fig kwarg is needed");
    EXPECT_EQ(made("offset_copy", "[" + data + "]", R"({"x": 1, "units": "cm"})"),
              "mtransforms.offset_copy: 'cm' is not a valid value for units; supported values are 'dots', 'points', 'inches'");
    EXPECT_EQ(made("offset_copy", "[" + data + ", " + data + ", 1, 1]"), "mtransforms.offset_copy: fig must be a figure the figure file named");
    EXPECT_EQ(made("ScaledTranslation", "[1, 1]"), "mtransforms.ScaledTranslation: missing a required argument: 'scale_trans'");
    EXPECT_EQ(made("blended_transform_factory", "[" + data + ", 1]").find("mtransforms.blended_transform_factory: y_transform must be a transform"), 0u);
    EXPECT_EQ(made("Bbox", "[]"), "unsupported call: mtransforms.Bbox");
    const auto on = [](const std::string& calls) { return draw(kSubplots + R"({"on": "mtransforms", "call": "Affine2D", "as": "t"}, )" + calls).error; };
    EXPECT_EQ(on(R"({"on": "t", "call": "rotate_deg", "args": ["a"]})"), "t.rotate_deg: degrees must be a finite number");
    EXPECT_EQ(on(R"({"on": "t", "call": "translate", "args": [1]})"), "t.translate: missing a required argument: 'ty'");
    EXPECT_EQ(on(R"({"on": "t", "call": "wobble"})"), "unsupported call: t.wobble");
    EXPECT_EQ(on(R"({"on": "t", "call": "scale", "args": [0]}, {"on": "t", "call": "inverted", "as": "i"})"), "t.inverted: Singular matrix");
    EXPECT_EQ(on(R"({"on": "axs[0]", "call": "get_xaxis_transform", "args": ["tick3"], "as": "x"})"),
              "axs[0].get_xaxis_transform: 'tick3' is not a valid value for which; supported values are 'grid', 'tick1', 'tick2'");
    EXPECT_EQ(on(R"({"on": "axs[0]", "call": "axhline", "args": [1], "kwargs": {"transform": {"$ref": "t"}}})"),
              "axs[0].axhline: 'transform' is not allowed as a keyword argument; axhline generates its own transform.");
    // what a sum may hold
    const auto readable = [](const std::string& parts) {
        std::string why;
        return calculate_plot::model::parseFigure(kSubplotsFile + R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "kwargs": {"transform": {"$add": )" + parts + "}}}]}", &why).has_value();
    };
    EXPECT_TRUE(readable("[" + data + ", " + data + "]"));
    EXPECT_TRUE(readable("[{\"$add\": [" + data + ", " + data + "]}, " + data + "]"));
    for (const std::string& bad : {std::string("[]"), "[" + data + "]", "[" + data + ", 1]", data, std::string("[{\"$ref\": \"nothing\"}, {\"$ref\": \"nothing\"}]")})
        EXPECT_FALSE(readable(bad)) << bad;
}

TEST(LayoutCalls, WhatCannotBeMeasuredStopsTheLayout) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(
        R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "fig", "call": "tight_layout"}]})", &error);
    ASSERT_TRUE(figure.has_value()) << error;
    // (the tick labels cannot be measured without their font)
    calculate_plot::engine::DrawOptions options;
    options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/no such directory";
    EXPECT_EQ(calculate_plot::engine::drawAgg(*figure, options).error,
              "fig.tight_layout: LastResortHE-Regular.ttf: FT_New_Face failed with FreeType error 1");
}

// svg.fonttype 'none': a text with a link stays text inside it, and so does mathtext (as matplotlib 3.11.2 writes them)
TEST(SvgText, StaysTextInsideItsLink) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(R"json({"version": 1, "rc": {"svg.fonttype": "none"}, "calls": [
        {"call": "figure", "as": ["fig"]},
        {"on": "fig", "call": "text", "args": [0.5, 0.5, "here"], "kwargs": {"family": "DejaVu Sans"}, "as": "t"},
        {"on": "t", "call": "set_url", "args": ["https://example.org/?a=1&b=2"]},
        {"on": "fig", "call": "text", "args": [0.5, 0.7, "$x$"], "kwargs": {"family": "DejaVu Sans"}, "as": "m"},
        {"on": "m", "call": "set_url", "args": ["https://example.org/?a=1&b=2"]}]})json", &error);
    ASSERT_TRUE(figure.has_value()) << error;
    calculate_plot::engine::DrawOptions options;
    options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    const auto drawing = calculate_plot::engine::drawSvg(*figure, options);
    ASSERT_EQ(drawing.error, "");
    const auto written = calculate_plot::render::replaySvgTrace(drawing.trace, options.fontDirectory);
    ASSERT_EQ(written.error, "");
    const auto from = written.svg.find("<g id=\"text_1\">");
    ASSERT_NE(from, std::string::npos);
    EXPECT_EQ(written.svg.substr(from), R"svg(<g id="text_1">
   <a xlink:href="https://example.org/?a=1&amp;b=2" target="_blank">
    <text style="font-size: 10px; font-family: 'DejaVu Sans'; text-anchor: start" x="230.4" y="172.8" transform="rotate(-0 230.4 172.8)">here</text>
   </a>
  </g>
  <g id="text_2">
   <a xlink:href="https://example.org/?a=1&amp;b=2" target="_blank">
    <!-- $x$ -->
    <g transform="translate(230.4 103.68)">
     <text>
      <tspan x="0" y="-0.53125" style="font-style: oblique; font-size: 10px; font-family: 'DejaVu Sans'">x</tspan>
     </text>
    </g>
   </a>
  </g>
 </g>
</svg>
)svg");
}

// Settings that matplotlib takes and then breaks on when they are used stop the drawing with the reason.
TEST(RcCalls, SettingsThatBreakWhenUsed) {
    const auto errors = [](const std::string& rc, const std::string& calls) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": )" + rc + R"(, "calls": [{"call": "subplots", "as": ["fig", "ax"]})" + calls + "]}", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::pair<std::string, std::string>();
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        // (the SVG renderer's own errors come when the calls are replayed)
        const auto svg = calculate_plot::engine::drawSvg(*figure, options);
        const std::string svgError = svg.error.empty() ? calculate_plot::render::replaySvgTrace(svg.trace, options.fontDirectory).error : svg.error;
        return std::make_pair(calculate_plot::engine::drawAgg(*figure, options).error, svgError);
    };
    const auto both = [&](const std::string& rc, const std::string& calls, const std::string& error) {
        const auto got = errors(rc, calls);
        EXPECT_EQ(got.first, error) << rc;
        EXPECT_EQ(got.second, error) << rc;
    };
    // SubplotParams, when the figure is made
    both(R"({"figure.subplot.left": 0.95})", "", "plt.subplots: left cannot be >= right");
    both(R"({"figure.subplot.right": 0.125})", "", "plt.subplots: left cannot be >= right");
    both(R"({"figure.subplot.top": 0.1})", "", "plt.subplots: bottom cannot be >= top");
    both(R"({"figure.subplot.bottom": 0.88})", "", "plt.subplots: bottom cannot be >= top");
    both(R"({"figure.subplot.bottom": 0.87, "figure.subplot.left": 0.89})", "", "");
    {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": {"figure.subplot.left": 0.95}, "calls": [{"call": "figure", "as": ["fig"]}]})", &parseError);
        ASSERT_TRUE(figure.has_value()) << parseError;
        EXPECT_EQ(calculate_plot::engine::drawAgg(*figure, {}).error, "plt.figure: left cannot be >= right");
    }
    // the marker every line starts with (matplotlib breaks when the first line without one is made:
    // here no figure is drawn with such a setting)
    both(R"({"lines.marker": "Auto"})", "", "rc lines.marker: marker 'Auto' is not supported yet");
    both(R"({"lines.marker": "both"})", R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]]})",
         "rc lines.marker: marker 'both' is not supported yet");
    both(R"({"lines.marker": "s", "markers.fillstyle": "none"})", R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]]})", "");
    both(R"({"lines.marker": "$x$"})", "", "rc lines.marker: the mathtext marker '$x$' is not supported here yet");
    both("{}", R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"marker": "$x$"}})", "");
    both("{}", R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"marker": "$x^^2$"}})",
         "Expected a placeable after the script");
    both(R"({"lines.marker": "", "markers.fillstyle": "left"})", R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]]})", "");
    // the colours of the grid: a colour with its alpha is not read yet
    both(R"({"grid.major.color": {"$tuple": ["C1", 0.5]}})", "", "rc grid.major.color: this value of grid.major.color is not supported yet");
    both(R"({"grid.minor.color": [0.1, 0.2, 0.3]})", "", "rc grid.minor.color: this value of grid.minor.color is not supported yet");
    both(R"({"grid.minor.color": "C1", "grid.major.color": "#ff000080"})", "", "");
    // the legend's frame
    const std::string legend = R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a"}}, {"on": "ax", "call": "legend")";
    both(R"({"legend.framealpha": 2})", legend + "}", "ax.legend: framealpha is outside the 0-1 range");
    both(R"({"legend.framealpha": -0.5})", legend + "}", "ax.legend: framealpha is outside the 0-1 range");
    both(R"({"legend.framealpha": 2})", legend + R"(, "kwargs": {"framealpha": 0.5}})", "");
    both("{}", legend + R"(, "kwargs": {"framealpha": 1.5}})", "ax.legend: framealpha is outside the 0-1 range");
    both(R"({"legend.framealpha": 2})", "", "");  // (no legend, no harm)
    both(R"({"legend.framealpha": 1})", legend + "}", "");
    // the edge colour of scatter's markers
    const std::string scatter = R"(, {"on": "ax", "call": "scatter", "args": [[0, 1], [0, 1]])";
    both(R"({"scatter.edgecolors": "nocolor"})", scatter + "}", "ax.scatter: rcParams[\"scatter.edgecolors\"] is not a colour");
    both(R"({"scatter.edgecolors": "t"})", scatter + "}", "ax.scatter: rcParams[\"scatter.edgecolors\"] is not a colour");
    both(R"({"scatter.edgecolors": "nocolor"})", scatter + R"(, "kwargs": {"edgecolors": "red"}})", "");
    both(R"({"scatter.edgecolors": "nocolor"})", "", "");
    both(R"({"scatter.edgecolors": "C3"})", scatter + "}", "");
    // dashes: none may be negative, and one must be positive
    const std::string dashed = R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1], "--"]})";
    both(R"({"lines.dashed_pattern": [-1, 2]})", dashed, "All values in the dash list must be non-negative");
    both(R"({"lines.dashed_pattern": [0, 0]})", dashed, "At least one value in the dash list must be positive");
    both(R"({"lines.dashed_pattern": [0, 2]})", dashed, "");
    both(R"({"lines.dashed_pattern": [-1, 2]})", R"(, {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1], "-."]})", "");
    // a patch sets its dashes when it has an edge to draw
    const std::string span = R"(, {"on": "ax", "call": "axvspan", "args": [0, 1], "kwargs": {"linestyle": "--")";
    both(R"({"lines.dashed_pattern": [-1, 2]})", span + R"(, "linewidth": 2, "edgecolor": "k"}})",
         "All values in the dash list must be non-negative");
    both(R"({"lines.dashed_pattern": [0, 0]})", span + R"(, "linewidth": 2, "edgecolor": "k"}})",
         "At least one value in the dash list must be positive");
    both(R"({"lines.dashed_pattern": [-1, 2]})", span + R"(, "linewidth": 2}})", "");  // (no edge colour: no edge)
    both(R"({"lines.dashed_pattern": [-1, 2]})", span + "}}", "");
    // a collection of several lines is drawn by the Agg renderer without a look at its dashes; the
    // SVG renderer looks
    const std::string lines = R"(, {"on": "ax", "call": "hlines", "args": [[1, 2], 0, 1], "kwargs": {"linestyles": "dashed"}})";
    const auto zero = errors(R"({"lines.linewidth": 0})", lines);
    EXPECT_EQ(zero.first, "");
    EXPECT_EQ(zero.second, "At least one value in the dash list must be positive");
    const auto negative = errors(R"({"lines.dashed_pattern": [3, -1]})", lines);
    EXPECT_EQ(negative.first, "");
    EXPECT_EQ(negative.second, "All values in the dash list must be non-negative");
}

// An Axes of no width has a transform that cannot be inverted, and matplotlib stops with numpy's
// "Singular matrix" where the inverse is first needed: not for an axhline on fresh limits (its
// transform then equals the Axes' own and no inverse is taken), but after a plot has changed them.
// A property cycle gives a new line every property it has: one that a line does not have, or a
// value a line does not take, breaks plot and errorbar. The fills and scatter take its colour only.
TEST(RcCalls, APropertyCycleWithWhatALineDoesNotTakeStopsPlot) {
    const auto error = [](const std::string& cycle, const std::string& call) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": {"axes.prop_cycle": ")" + cycle + R"("}, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": ")" +
                call + R"(", "args": [[1, 2], [1, 2]]}]})",
            &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string("?");
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        return calculate_plot::engine::drawAgg(*figure, options).error;
    };
    EXPECT_EQ(error("cycler(fc='rg')", "plot"), "ax.plot: unsupported keyword facecolor");
    EXPECT_EQ(error("cycler(ec='rg')", "errorbar"), "ax.errorbar: unsupported keyword edgecolor");
    EXPECT_EQ(error("cycler(fc='rg')", "scatter"), "");
    EXPECT_EQ(error("cycler(fc='rg')", "fill_between"), "");
    EXPECT_EQ(error("cycler(alpha=[2])", "plot"), "ax.plot: alpha must be a number from 0 to 1");
    EXPECT_EQ(error("cycler(alpha=[2])", "errorbar"), "ax.errorbar: alpha must be a number from 0 to 1");
    EXPECT_EQ(error("cycler(alpha=[2])", "scatter"), "");
    EXPECT_EQ(error("cycler(color='rg', lw=[1, 2])", "plot"), "");
    EXPECT_EQ(error("cycler(fc='rg')", "fill"), "");  // (every property a cycle may have is a polygon's, or a marker's)
    EXPECT_EQ(error("cycler(marker=['o'])", "fill"), "");  // (the markers are left out for a polygon)
    EXPECT_EQ(error("cycler(color='rg', lw=[1, 2])", "fill"), "");
}

// The number of points of a legend entry: at least one (matplotlib raises for less along a line;
// what it draws with no scatter point is not ported).
TEST(RcCalls, ALegendEntryHasAtLeastOnePoint) {
    const auto error = [](const std::string& rc) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": )" + rc + R"(, "calls": [{"call": "subplots", "as": ["fig", "ax"]},
                {"on": "ax", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"label": "a"}}, {"on": "ax", "call": "legend"}]})",
            &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string("?");
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        return calculate_plot::engine::drawAgg(*figure, options).error;
    };
    EXPECT_EQ(error(R"({"legend.numpoints": 0})"), "ax.legend: numpoints must be > 0; it was 0");
    EXPECT_EQ(error(R"({"legend.numpoints": -2})"), "ax.legend: numpoints must be > 0; it was -2");
    EXPECT_EQ(error(R"({"legend.scatterpoints": 0})"), "ax.legend: scatterpoints below 1 are not supported yet");
    EXPECT_EQ(error(R"({"legend.scatterpoints": -1})"), "ax.legend: scatterpoints below 1 are not supported yet");
    EXPECT_EQ(error(R"({"legend.numpoints": 1, "legend.scatterpoints": 1, "legend.markerscale": 0.5})"), "");
    EXPECT_EQ(error(R"({"legend.numpoints": 4, "legend.scatterpoints": 7})"), "");
}

TEST(RcCalls, ATransformThatCannotBeInvertedStopsTheDrawing) {
    const auto error = [](const std::string& calls) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": {"figure.subplot.wspace": 1e300}, "calls": [{"call": "subplots", "args": [2, 2], "as": ["fig", "axs"]})" +
                calls + "]}", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string();
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const std::string agg = calculate_plot::engine::drawAgg(*figure, options).error;
        EXPECT_EQ(calculate_plot::engine::drawSvg(*figure, options).error, agg);
        return agg;
    };
    const std::string plot = R"(, {"on": "axs[0, 0]", "call": "plot", "args": [[1, 2], [1, 2]]})";
    const std::string line = R"(, {"on": "axs[0, 0]", "call": "axhline", "args": [3.0]})";
    EXPECT_EQ(error(""), "");
    EXPECT_EQ(error(plot), "");
    EXPECT_EQ(error(line), "");
    EXPECT_EQ(error(plot + line), "axs[0, 0].axhline: Singular matrix");
    EXPECT_EQ(error(plot + line + plot), "axs[0, 0].axhline: Singular matrix");
    // and the next figure starts clean
    EXPECT_EQ(error(plot), "");
}

// A log axis whose view reaches zero or below, with no positive data to stand in (minpos), has no
// ticks: LogLocator.tick_values raises "Data cannot be log-scaled because all values are <= 0." and
// the drawing ends there.
TEST(RcCalls, ALogAxisWithNothingPositiveStopsTheDrawing) {
    const auto error = [](const std::string& calls) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]})" + calls + "]}", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string("?");
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const std::string agg = calculate_plot::engine::drawAgg(*figure, options).error;
        EXPECT_EQ(calculate_plot::engine::drawSvg(*figure, options).error, agg);
        return agg;
    };
    const std::string raised = "Data cannot be log-scaled because all values are <= 0.";
    const std::string xlim = R"(, {"on": "ax", "call": "set_xlim", "args": [-4.2, 5.8]})";
    const std::string ylim = R"(, {"on": "ax", "call": "set_ylim", "args": [-2.9, -2.8]})";
    const std::string plot = R"(, {"on": "ax", "call": "plot", "args": [[1, 2], [1, 2]]})";
    EXPECT_EQ(error(xlim + R"(, {"on": "ax", "call": "set_xscale", "args": ["log"]})"), raised);
    EXPECT_EQ(error(ylim + R"(, {"on": "ax", "call": "semilogy"})"), raised);
    EXPECT_EQ(error(plot + xlim + R"(, {"on": "ax", "call": "set_xscale", "args": ["log"]})"), "");
    // limits the other way round: tick_values swaps them after that test, and math.ceil of the logarithm
    // of a negative value (NaN) or of 0 (-inf) raises
    EXPECT_EQ(error(R"(, {"on": "ax", "call": "set_xlim", "args": [0.333, -1.667]}, {"on": "ax", "call": "loglog"})"),
              "cannot convert float NaN to integer");
    EXPECT_EQ(error(R"(, {"on": "ax", "call": "set_xlim", "args": [0.5, 0]}, {"on": "ax", "call": "semilogx"})"),
              "cannot convert float infinity to integer");
    // and the next figure starts clean
    EXPECT_EQ(error(plot), "");
}

// Once a figure has a colorbar, its layout engine cannot change between the constrained layout and another.
TEST(RcCalls, AColorbarFixesTheKindOfLayoutEngine) {
    const auto error = [](const std::string& layout, const std::string& calls) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "calls": [{"call": "subplots", "kwargs": {"layout": )" + layout + R"(}, "as": ["fig", "ax"]},
                {"on": "ax", "call": "imshow", "args": [[[0, 1], [2, 3]]], "as": "m"})" + calls + "]}", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string("?");
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        return calculate_plot::engine::drawAgg(*figure, options).error;
    };
    const std::string raised = "Colorbar layout of new layout engine not compatible with old engine, and a colorbar has been created.  Engine not changed.";
    const std::string colorbar = R"(, {"on": "fig", "call": "colorbar", "args": [{"$ref": "m"}]})";
    const std::string tight = R"(, {"on": "fig", "call": "tight_layout"})";
    EXPECT_EQ(error("\"constrained\"", colorbar + tight), "fig.tight_layout: " + raised);
    EXPECT_EQ(error("\"constrained\"", colorbar + R"(, {"on": "fig", "call": "set_layout_engine", "args": ["tight"]})"),
              "fig.set_layout_engine: " + raised);
    EXPECT_EQ(error("\"tight\"", colorbar + R"(, {"on": "fig", "call": "set_layout_engine", "args": ["compressed"]})"),
              "fig.set_layout_engine: " + raised);
    EXPECT_EQ(error("\"constrained\"", tight), "");
    EXPECT_EQ(error("\"constrained\"", colorbar + R"(, {"on": "fig", "call": "set_layout_engine", "args": ["none"]})"), "");
    EXPECT_EQ(error("\"tight\"", colorbar + tight), "");
    EXPECT_EQ(error("null", colorbar + tight), "");
}

// A logit axis whose smallest positive datum is 1 or more: LogitLocator.nonsingular puts the upper limit at
// 1 - minpos (<= 0), and int() of its logarithm raises (it hung the port: a loop over 2**63 decades).
TEST(RcCalls, ALogitAxisWithMinposFromOneUpStopsTheDrawing) {
    const auto error = [](const std::string& calls) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]})" + calls + "]}", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string("?");
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const std::string agg = calculate_plot::engine::drawAgg(*figure, options).error;
        EXPECT_EQ(calculate_plot::engine::drawSvg(*figure, options).error, agg);
        return agg;
    };
    const auto logit = [](const char* xs, const char* lim) {
        return std::string(R"(, {"on": "ax", "call": "plot", "args": [)") + xs + R"(, [1, 2]]}, {"on": "ax", "call": "set_xlim", "args": )" +
               lim + R"(}, {"on": "ax", "call": "set_xscale", "args": ["logit"]})";
    };
    EXPECT_EQ(error(logit("[1.5, 3]", "[0.2, 2]")), "cannot convert float NaN to integer");
    EXPECT_EQ(error(logit("[1.0, 3]", "[0.2, 2]")), "cannot convert float infinity to integer");
    EXPECT_EQ(error(logit("[2, 3]", "[0.2, 0.9]")), "");
}

// A pie on a logit axis: its limits (-1.25, 1.25) have no logit, so the equal aspect leaves the Axes' box
// NaN. A locator that asks the axis how many labels fit then raises (int() of NaN); with the ticks fixed by
// the pie, tight_layout takes the wedges' extents, finds no finite curve and raises too.
TEST(RcCalls, APieOnALogitAxisStopsTheDrawing) {
    const auto error = [](const std::string& calls) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]})" + calls + "]}", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string("?");
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const std::string agg = calculate_plot::engine::drawAgg(*figure, options).error;
        EXPECT_EQ(calculate_plot::engine::drawSvg(*figure, options).error, agg);
        return agg;
    };
    // (a wedge wholly left of x = 0 has no finite point at all)
    const std::string pie = R"(, {"on": "ax", "call": "pie", "args": [[9, 1, 0.5, 0.906, 8.433]]})";
    const std::string logit = R"(, {"on": "ax", "call": "set_xscale", "args": ["logit"]})";
    const std::string tight = R"(, {"on": "fig", "call": "tight_layout"})";
    EXPECT_EQ(error(pie + logit), "cannot convert float NaN to integer");
    EXPECT_EQ(error(logit + pie + tight), "fig.tight_layout: need at least one array to concatenate");
    EXPECT_EQ(error(logit + pie), "");
    EXPECT_EQ(error(logit + R"(, {"on": "ax", "call": "pie", "args": [[9, 1, 0.5]]})" + tight), "");
}

// One round marker with a size that is negative, nan or infinite: matplotlib takes the extents of
// the marker's curves, finds none and breaks ("need at least one array to concatenate").
TEST(CollectionCalls, OneCurvedMarkerOfNoFiniteSizeIsRefused) {
    for (const char* size : {"-1", R"({"$float": "nan"})", R"({"$float": "inf"})", R"({"$float": "-inf"})"}) {
        const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2, 3], [1, 3, 2]], "kwargs": {"s": )" +
                                  size + "}}");
        EXPECT_EQ(drawing.error, "need at least one array to concatenate") << size;
    }
    for (const char* size : {"0", "[-1, 4, 9]", "4"})
        EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2, 3], [1, 3, 2]], "kwargs": {"s": )" + size + "}}").error, "")
            << size;
}

class KeywordRefusals : public testing::TestWithParam<Refusal> {};

// Keyword values that matplotlib refuses (or breaks on when it draws) are refused by the call, never
// drawn as something else: colours that are none, alphas outside 0-1, widths and orders that are
// not finite, line styles that are none.
TEST_P(KeywordRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, KeywordRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"color": "t"}})", "axs[0].plot: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"color": [0.1, 0.2, {"$float": "nan"}]}})",
                "axs[0].plot: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"color": "\u0660.\u0665"}})", "axs[0].plot: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"markerfacecolor": "nocolor"}})",
                "axs[0].plot: bad markerfacecolor"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"markeredgecolor": [2, 0, 0]}})",
                "axs[0].plot: bad markeredgecolor"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"alpha": 2}})",
                "axs[0].plot: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"alpha": -0.1}})",
                "axs[0].plot: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"alpha": {"$float": "nan"}}})",
                "axs[0].plot: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"linewidth": {"$float": "inf"}}})",
                "axs[0].plot: linewidth must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"zorder": {"$float": "nan"}}})",
                "axs[0].plot: zorder must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "axhline", "args": [1], "kwargs": {"color": "T"}})", "axs[0].axhline: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "axvline", "args": [1], "kwargs": {"alpha": 3}})",
                "axs[0].axvline: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [1, 2], "kwargs": {"alpha": 1.5}})",
                "axs[0].axhspan: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [1, 2], "kwargs": {"linestyle": "t"}})", "axs[0].axvspan: bad linestyle"},
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [1, 2], "kwargs": {"ls": "Dashed"}})", "axs[0].axvspan: bad linestyle"},
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [1, 2], "kwargs": {"linewidth": {"$float": "-inf"}}})",
                "axs[0].axvspan: linewidth must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [1, 2], "kwargs": {"zorder": {"$float": "inf"}}})",
                "axs[0].axhspan: zorder must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [1, 2], "kwargs": {"color": [0.1, 0.2, {"$float": "nan"}]}})",
                "axs[0].axhspan: color is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"edgecolor": "t"}})",
                "axs[0].scatter: bad edgecolors"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"c": ["red", "nocolor"]}})",
                "axs[0].scatter: 'c' must be a color or a sequence of colors"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"alpha": 2}})",
                "axs[0].scatter: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"linewidths": []}})",
                "axs[0].scatter: bad linewidths"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"linewidths": [1, {"$float": "nan"}]}})",
                "axs[0].scatter: bad linewidths"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"zorder": {"$float": "nan"}}})",
                "axs[0].scatter: zorder must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [1, 2]], "kwargs": {"facecolors": "t"}})",
                "axs[0].fill_between: bad facecolors"},
        Refusal{R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [1, 2]], "kwargs": {"ec": "nocolor"}})",
                "axs[0].fill_between: bad ec"},
        Refusal{R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [1, 2]], "kwargs": {"alpha": 2}})",
                "axs[0].fill_between: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [1, 2]], "kwargs": {"linewidth": {"$float": "nan"}}})",
                "axs[0].fill_between: linewidth must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "hlines", "args": [[1, 2], 0, 1], "kwargs": {"colors": "t"}})", "axs[0].hlines: bad colors"},
        Refusal{R"({"on": "axs[0]", "call": "vlines", "args": [[1, 2], 0, 1], "kwargs": {"alpha": 2}})",
                "axs[0].vlines: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "hlines", "args": [[1, 2], 0, 1], "kwargs": {"linewidth": []}})", "axs[0].hlines: bad linewidths"},
        Refusal{R"({"on": "axs[0]", "call": "vlines", "args": [[1, 2], 0, 1], "kwargs": {"zorder": {"$float": "nan"}}})",
                "axs[0].vlines: zorder must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "color": "t"}})",
                "axs[0].errorbar: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "ecolor": "t"}})",
                "axs[0].errorbar: bad ecolor"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "alpha": 2}})",
                "axs[0].errorbar: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "fmt": "none", "alpha": 2}})",
                "axs[0].errorbar: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "fmt": "none", "linewidth": "wide"}})",
                "axs[0].errorbar: linewidth must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "fmt": null}})",
                "axs[0].errorbar: fmt must be a string"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "capsize": {"$float": "inf"}}})",
                "axs[0].errorbar: capsize must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2], [1, 2]], "kwargs": {"yerr": 0.1, "zorder": {"$float": "nan"}}})",
                "axs[0].errorbar: zorder must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"linestyle": "t"}})", "axs[0].grid: bad linestyle"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"color": "nocolor"}})", "axs[0].grid: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"c": "t"}})", "axs[0].grid: bad c"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"alpha": 2}})",
                "axs[0].grid: alpha must be a number from 0 to 1"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"linewidth": {"$float": "inf"}}})",
                "axs[0].grid: linewidth must be a finite number"},
        Refusal{R"({"on": "axs[0]", "call": "legend", "kwargs": {"edgecolor": [0.1, 0.2, {"$float": "nan"}]}})",
                "axs[0].legend: bad edgecolor"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"color": "red", "c": "blue"}})",
                "axs[0].grid: c is given twice (it is an alias of color)"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"ls": ":", "linestyle": "--"}})",
                "axs[0].grid: linestyle is given twice (it is an alias of linestyle)"},
        Refusal{R"({"on": "axs[0]", "call": "grid", "args": [true], "kwargs": {"lw": 1, "linewidth": 2}})",
                "axs[0].grid: linewidth is given twice (it is an alias of linewidth)"},
        Refusal{R"({"on": "axs[0]", "call": "axhline", "args": [1], "kwargs": {"c": null}})", "axs[0].axhline: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [1, 2], "kwargs": {"color": "red", "facecolor": "nocolor"}})",
                "axs[0].axvspan: facecolor is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [1, 2], "kwargs": {"edgecolor": [1, 2], "color": "red"}})",
                "axs[0].axhspan: edgecolor is not a colour"},
        Refusal{R"({"on": "axs[0]", "call": "axvline", "args": [1], "kwargs": {"c": null}})", "axs[0].axvline: bad color"},
        Refusal{R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [1, 2]], "kwargs": {"step": false}})",
                "axs[0].fill_between: step must be 'pre', 'post' or 'mid'"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlim", "kwargs": {"left": {"$float": "nan"}}})",
                "axs[0].set_xlim: limits cannot be NaN or Inf"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlim", "args": [0, {"$float": "inf"}]})", "axs[0].set_xlim: limits cannot be NaN or Inf"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylim", "args": [[{"$float": "-inf"}, 1]]})", "axs[0].set_ylim: limits cannot be NaN or Inf"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylim", "kwargs": {"top": {"$float": "nan"}}})",
                "axs[0].set_ylim: limits cannot be NaN or Inf"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlim", "kwargs": {"left": 18446744073709551616}})",
                "axs[0].set_xlim: an integer limit must fit in 64 bits"},
        Refusal{R"({"on": "axs[0]", "call": "set_ylim", "args": [-9223372036854775809, 1]})",
                "axs[0].set_ylim: an integer limit must fit in 64 bits"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2], "\u0663"]})",
                "'\u0663' is not a valid format string (unrecognized character '\u0663')"}));

// The integers numpy holds (64 bits, signed or not) are limits like any other number.
TEST(LimitCalls, TheLargestIntegersAreTaken) {
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_xlim", "args": [0, 18446744073709551615]})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_xlim", "args": [-9223372036854775808, 1]})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_ylim", "args": [0, 1.8446744073709552e+30]})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_ylim", "args": [0, 28446744073709551615]})").error,
              "axs[0].set_ylim: an integer limit must fit in 64 bits");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_ylim", "args": [-19223372036854775808, 0]})").error,
              "axs[0].set_ylim: an integer limit must fit in 64 bits");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_ylim", "args": [0, 100000000000000000000]})").error,
              "axs[0].set_ylim: an integer limit must fit in 64 bits");
}

// A keyword that names an argument already given by position is refused, as Python refuses it.
TEST(ArgumentForms, AKeywordCannotRepeatAPositionalArgument) {
    struct Row {
        const char* on;
        const char* call;
        std::vector<const char*> names;
        std::vector<const char*> values;
    };
    const std::vector<Row> rows = {
        {"axs[0]", "scatter", {"x", "y", "s", "c"}, {"[1, 2]", "[1, 2]", "30", "\"red\""}},
        {"axs[0]", "errorbar", {"x", "y", "yerr", "xerr", "fmt"}, {"[1, 2]", "[1, 2]", "0.2", "0.1", "\"o\""}},
        {"axs[0]", "fill_between", {"x", "y1", "y2"}, {"[1, 2]", "[1, 2]", "[0, 0]"}},
        {"axs[0]", "axhline", {"y", "xmin", "xmax"}, {"1", "0.1", "0.9"}},
        {"axs[0]", "axvline", {"x", "ymin", "ymax"}, {"1", "0.1", "0.9"}},
        {"axs[0]", "axhspan", {"ymin", "ymax", "xmin", "xmax"}, {"1", "2", "0.1", "0.9"}},
        {"axs[0]", "axvspan", {"xmin", "xmax", "ymin", "ymax"}, {"1", "2", "0.1", "0.9"}},
        {"axs[0]", "vlines", {"x", "ymin", "ymax", "colors", "linestyles", "label"}, {"[1, 2]", "0", "1", "\"red\"", "\"dashed\"", "\"l\""}},
        {"axs[0]", "hlines", {"y", "xmin", "xmax", "colors", "linestyles", "label"}, {"[1, 2]", "0", "1", "\"red\"", "\"dashed\"", "\"l\""}},
        {"axs[0]", "grid", {"visible"}, {"true"}},
        {"axs[0]", "text", {"x", "y", "s", "fontdict"}, {"1", "2", "\"t\"", "null"}},
        {"fig", "text", {"x", "y", "s", "fontdict"}, {"0.5", "0.5", "\"t\"", "null"}},
        {"axs[0]", "set_title", {"label"}, {"\"t\""}},
        {"axs[0]", "set_xlabel", {"xlabel"}, {"\"t\""}},
        {"axs[0]", "set_ylabel", {"ylabel"}, {"\"t\""}},
        {"axs[0]", "set_xlim", {"left", "right"}, {"0", "5"}},
        {"axs[0]", "set_ylim", {"bottom", "top"}, {"0", "5"}},
        {"fig", "suptitle", {"t"}, {"\"t\""}},
        {"fig", "subplots_adjust", {"left", "bottom", "right", "top", "wspace", "hspace"}, {"0.1", "0.1", "0.9", "0.9", "0.2", "0.2"}},
    };
    for (const Row& row : rows)
        for (std::size_t i = 0; i < row.names.size(); ++i) {
            std::string args;
            for (std::size_t k = 0; k <= i; ++k) args += std::string(k ? ", " : "") + row.values[k];
            const std::string call = std::string(R"({"on": ")") + row.on + R"(", "call": ")" + row.call + R"(", "args": [)" + args +
                                     R"(], "kwargs": {")" + row.names[i] + R"(": )" + row.values[i] + "}}";
            EXPECT_EQ(draw(kSubplots + call).error,
                      std::string(row.on) + "." + row.call + ": got multiple values for argument '" + row.names[i] + "'")
                << call;
        }
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [1], "kwargs": {"nrows": 1}})").error,
              "plt.subplots: got multiple values for argument 'nrows'");
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [1, 2], "kwargs": {"ncols": 2}})").error,
              "plt.subplots: got multiple values for argument 'ncols'");
    // (a keyword of another call's argument is that call's business)
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "axhline", "args": [1], "kwargs": {"xmin": 0.2}})").error, "");
}

// More positional arguments than the call has parameters for are refused.
TEST(ArgumentForms, TooManyPositionalArgumentsAreRefused) {
    const auto error = [](const std::string& on, const std::string& call, const std::string& args) {
        return draw(kSubplots + R"({"on": ")" + on + R"(", "call": ")" + call + R"(", "args": [)" + args + "]}").error;
    };
    EXPECT_EQ(error("axs[0]", "axhline", "1, 0.1, 0.9, 1"), "axs[0].axhline: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "axvline", "1, 0.1, 0.9, 1"), "axs[0].axvline: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "axhspan", "1, 2, 0.1, 0.9, 1"), "axs[0].axhspan: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "axvspan", "1, 2, 0.1, 0.9, 1"), "axs[0].axvspan: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "vlines", R"([1, 2], 0, 1, "red", "dashed", "l", 1)"), "axs[0].vlines: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "hlines", R"([1, 2], 0, 1, "red", "dashed", "l", 1)"), "axs[0].hlines: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "set_xlim", "0, 5, 1"), "axs[0].set_xlim: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "set_ylim", "0, 5, 1"), "axs[0].set_ylim: too many positional arguments");
    EXPECT_EQ(error("fig", "suptitle", R"("t", 1)"), "fig.suptitle: too many positional arguments");
    EXPECT_EQ(error("axs[0]", "text", R"(1, 2, "t", null, 1)"), "axs[0].text: too many positional arguments");
    EXPECT_EQ(error("fig", "text", R"(0.5, 0.5, "t", null, 1)"), "fig.text: too many positional arguments");
    EXPECT_EQ(error("fig", "subplots_adjust", "0.1, 0.1, 0.9, 0.9, 0.2, 0.2, 1"), "fig.subplots_adjust: too many positional arguments");
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [1, 2, 3]})").error, "plt.subplots: too many positional arguments");
    // as many as there are parameters
    EXPECT_EQ(error("axs[0]", "axhline", "1, 0.1, 0.9"), "");
    EXPECT_EQ(error("axs[0]", "axvspan", "1, 2, 0.1, 0.9"), "");
    EXPECT_EQ(error("axs[0]", "set_xlim", "0, 5"), "");
}

// vlines and hlines take their colours, line styles and label by position too.
TEST(ArgumentForms, VlinesTakesColoursStylesAndLabelByPosition) {
    const auto lines = [](const std::string& call, const std::string& args, const std::string& kwargs) {
        const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": ")" + call + R"(", "args": [[1, 2], 0, 1)" + args +
                                  R"(], "kwargs": )" + kwargs + R"(}, {"on": "axs[0]", "call": "legend"})");
        EXPECT_EQ(drawing.error, "") << call << args << kwargs;
        return drawing.trace;
    };
    for (const std::string call : {"vlines", "hlines"}) {
        const std::string plain = lines(call, "", R"({"label": "l"})");
        const std::string all = lines(call, "", R"({"colors": "red", "linestyles": "dashed", "label": "l"})");
        EXPECT_NE(lines(call, "", R"({"colors": "red", "label": "l"})"), plain);
        EXPECT_NE(all, lines(call, "", R"({"colors": "red", "label": "l"})"));
        EXPECT_EQ(lines(call, R"(, "red")", R"({"label": "l"})"), lines(call, "", R"({"colors": "red", "label": "l"})"));
        EXPECT_EQ(lines(call, R"(, "red", "dashed")", R"({"label": "l"})"), all);
        EXPECT_EQ(lines(call, R"(, "red", "dashed", "l")", "{}"), all);
        EXPECT_NE(lines(call, R"(, "red", "dashed", "another")", "{}"), all);
    }
}

// colors=None is vlines' default; color=None comes after it as a keyword and sets the default colour again.
TEST(ArgumentForms, VlinesColorNoneSetsTheDefaultColourAgain) {
    const auto lines = [](const std::string& call, const std::string& kwargs) {
        const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": ")" + call + R"(", "args": [[1, 2], 0, 1], "kwargs": )" + kwargs + "}");
        EXPECT_EQ(drawing.error, "") << call << kwargs;
        return drawing.trace;
    };
    for (const std::string call : {"vlines", "hlines"}) {
        const std::string plain = lines(call, "{}"), blue = lines(call, R"({"colors": "blue"})");
        EXPECT_NE(blue, plain);
        EXPECT_EQ(lines(call, R"({"colors": "blue", "color": null})"), plain);
        EXPECT_EQ(lines(call, R"({"color": null, "colors": "blue"})"), plain);
        EXPECT_EQ(lines(call, R"({"colors": null, "color": "blue"})"), blue);
        EXPECT_EQ(lines(call, R"({"colors": null})"), plain);
    }
}

// Where matplotlib normalises the keywords of a call (cbook.normalize_kwargs), a property given by
// two of its names is refused.
TEST(ArgumentForms, APropertyGivenByTwoOfItsNamesIsRefused) {
    const auto error = [](const std::string& call, const std::string& args, const std::string& first, const std::string& second) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": ")" + call + R"(", "args": [)" + args + R"(], "kwargs": {")" + first +
                    R"(": 1, ")" + second + R"(": 1}})")
            .error;
    };
    const std::vector<std::pair<const char*, const char*>> line = {
        {"aa", "antialiased"}, {"c", "color"}, {"ds", "drawstyle"}, {"ls", "linestyle"}, {"lw", "linewidth"},
        {"mec", "markeredgecolor"}, {"mew", "markeredgewidth"}, {"mfc", "markerfacecolor"},
        {"mfcalt", "markerfacecoloralt"}, {"ms", "markersize"}};
    for (const std::string call : {"plot", "errorbar"})
        for (const auto& [alias, name] : line) {
            EXPECT_EQ(error(call, "[1, 2], [1, 2]", name, alias),
                      "axs[0]." + call + ": " + alias + " is given twice (it is an alias of " + name + ")");
            EXPECT_EQ(error(call, "[1, 2], [1, 2]", alias, name),
                      "axs[0]." + call + ": " + name + " is given twice (it is an alias of " + name + ")");
        }
    const std::vector<std::pair<const char*, const char*>> collection = {
        {"aa", "antialiased"}, {"antialiaseds", "antialiased"}, {"ec", "edgecolor"}, {"edgecolors", "edgecolor"},
        {"fc", "facecolor"}, {"facecolors", "facecolor"}, {"dashes", "linestyle"}, {"linestyles", "linestyle"},
        {"ls", "linestyle"}, {"linewidths", "linewidth"}, {"lw", "linewidth"}};
    for (const std::string call : {"scatter", "fill_between"})
        for (const auto& [alias, name] : collection) {
            EXPECT_EQ(error(call, "[1, 2], [1, 2]", name, alias),
                      "axs[0]." + call + ": " + alias + " is given twice (it is an alias of " + name + ")");
            EXPECT_EQ(error(call, "[1, 2], [1, 2]", alias, name),
                      "axs[0]." + call + ": " + name + " is given twice (it is an alias of " + name + ")");
        }
    EXPECT_EQ(error("scatter", "[1, 2], [1, 2]", "ec", "edgecolors"),
              "axs[0].scatter: edgecolors is given twice (it is an alias of edgecolor)");
}

// plot gives its keywords to Line2D: None for one of Line2D's own parameters is its default.
TEST(ArgumentForms, NoneForAParameterOfALineIsItsDefault) {
    const auto plot = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": )" + kwargs + "}");
    };
    const auto plain = plot("{}");
    ASSERT_EQ(plain.error, "");
    for (const char* name : {"linewidth", "linestyle", "color", "gapcolor", "marker", "markersize", "markeredgewidth", "markeredgecolor",
                             "markerfacecolor", "markerfacecoloralt", "fillstyle", "antialiased", "dash_capstyle", "solid_capstyle",
                             "dash_joinstyle", "solid_joinstyle", "pickradius", "drawstyle", "markevery", "lw", "ls", "c", "ms", "mew", "mec",
                             "mfc", "mfcalt", "aa", "ds"}) {
        const auto none = plot(std::string(R"({")") + name + R"(": null})");
        EXPECT_EQ(none.error, "") << name;
        EXPECT_EQ(none.trace, plain.trace) << name;
    }
    // (the keywords that are no parameter of Line2D go to their setters, None or not)
    EXPECT_EQ(plot(R"({"zorder": null})").error, "axs[0].plot: zorder must be a finite number");
    EXPECT_EQ(plot(R"({"drawstyle": "steps"})").error, "");
    EXPECT_EQ(plot(R"({"drawstyle": "stairs"})").error,
              "axs[0].plot: drawstyle must be one of 'default', 'steps-mid', 'steps-pre', 'steps-post', 'steps'");
    EXPECT_EQ(plot(R"({"ds": 1})").error,
              "axs[0].plot: drawstyle must be one of 'default', 'steps-mid', 'steps-pre', 'steps-post', 'steps'");
    EXPECT_EQ(plot(R"({"bogus": null})").error, "axs[0].plot: unsupported keyword bogus");
}

// fill_between draws straight between the points: no interpolation of crossings, no steps.
TEST(ArgumentForms, FillBetweenTakesInterpolationAndStepsByName) {
    const auto fill = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [1, 2]], "kwargs": )" + kwargs + "}");
    };
    const auto plain = fill("{}");
    ASSERT_EQ(plain.error, "");
    for (const char* kwargs : {R"({"interpolate": false})", R"({"interpolate": null})", R"({"interpolate": 0})", R"({"step": null})"}) {
        EXPECT_EQ(fill(kwargs).error, "") << kwargs;
        EXPECT_EQ(fill(kwargs).trace, plain.trace) << kwargs;
    }
    // (the region then starts and ends on f1: the curves do not cross before the first point)
    EXPECT_EQ(fill(R"({"interpolate": true})").error, "");
    EXPECT_NE(fill(R"({"interpolate": true})").trace, plain.trace);
    EXPECT_EQ(fill(R"({"interpolate": 2})").trace, fill(R"({"interpolate": true})").trace);
    EXPECT_EQ(fill(R"({"interpolate": "yes"})").error, "axs[0].fill_between: interpolate must be true or false");
    EXPECT_EQ(fill(R"({"step": "pre"})").error, "");
    EXPECT_EQ(fill(R"({"step": "steps"})").error, "axs[0].fill_between: step must be 'pre', 'post' or 'mid'");
    EXPECT_EQ(fill(R"({"step": "Pre"})").error, "axs[0].fill_between: step must be 'pre', 'post' or 'mid'");
}

// scatter's own edgecolors and linewidths join the keywords only when they are not None.
TEST(ArgumentForms, ScattersOwnParametersThatAreNoneAreNotKeywords) {
    const auto scatter = [](const std::string& kwargs) {
        const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": )" + kwargs + "}");
        EXPECT_EQ(drawing.error, "") << kwargs;
        return drawing.trace;
    };
    EXPECT_EQ(scatter(R"({"edgecolors": null, "ec": "red"})"), scatter(R"({"ec": "red"})"));
    EXPECT_EQ(scatter(R"({"lw": 3, "linewidths": null})"), scatter(R"({"lw": 3})"));
    EXPECT_NE(scatter(R"({"lw": 3})"), scatter("{}"));
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "scatter", "args": [[1, 2], [1, 2]], "kwargs": {"ec": null, "edgecolor": "red"}})").error,
              "axs[0].scatter: edgecolor is given twice (it is an alias of edgecolor)");
}

// markerfirst=None is not the default: it is false, and the markers come last.
TEST(LegendCalls, MarkerFirstNoneIsFalse) {
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"label": "a"}},)";
    const auto legend = [&](const std::string& kwargs) {
        const auto drawing = draw(kSubplots + plot + R"({"on": "axs[0]", "call": "legend", "kwargs": )" + kwargs + "}");
        EXPECT_EQ(drawing.error, "") << kwargs;
        return drawing.trace;
    };
    EXPECT_EQ(legend(R"({"markerfirst": null})"), legend(R"({"markerfirst": false})"));
    EXPECT_NE(legend(R"({"markerfirst": null})"), legend("{}"));
    EXPECT_EQ(legend(R"({"markerfirst": true})"), legend("{}"));
}

// None for the optional keywords is the same as leaving them out.
TEST(LayoutCalls, NoneKeywordsAreTheDefaults) {
    const auto plain = draw(kSubplots + R"({"on": "fig", "call": "tight_layout"})");
    const auto none = draw(kSubplots + R"({"on": "fig", "call": "tight_layout", "kwargs": {"h_pad": null, "w_pad": null, "rect": null}})");
    const auto untouched = draw(kSubplots.substr(0, kSubplots.size() - 1));
    EXPECT_EQ(plain.error, "");
    EXPECT_EQ(none.error, "");
    EXPECT_EQ(none.trace, plain.trace);
    EXPECT_NE(plain.trace, untouched.trace);
    const auto adjusted = draw(kSubplots + R"({"on": "fig", "call": "subplots_adjust", "args": [null, null, null, null, null, null]})");
    EXPECT_EQ(adjusted.error, "");
    EXPECT_EQ(adjusted.trace, untouched.trace);
}

// plt.subplots(sharex=, sharey=): True, False or one of matplotlib's four words.
TEST(SubplotsCalls, RefuseUnknownSharing) {
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [2, 2], "kwargs": {"sharex": "diagonal"}})").error,
              "plt.subplots: sharex must be True, False, 'all', 'row', 'col' or 'none'");
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [2, 2], "kwargs": {"sharey": 1}})").error,
              "plt.subplots: sharey must be True, False, 'all', 'row', 'col' or 'none'");
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [2, 2], "kwargs": {"sharey": null}})").error,
              "plt.subplots: sharey must be True, False, 'all', 'row', 'col' or 'none'");
}

// What plt.subplots and plt.figure refuse of the figure's keywords, or cannot draw with.
TEST(SubplotsCalls, RefuseFigureKeywordsThatMatplotlibRefuses) {
    const auto error = [](const std::string& kwargs) { return draw(R"({"call": "subplots", "kwargs": )" + kwargs + "}").error; };
    for (const char* dpi : {"0", "-1", R"({"$float": "nan"})", R"({"$float": "inf"})", R"({"$float": "-inf"})"})
        EXPECT_EQ(error(std::string(R"({"dpi": )") + dpi + "}"), "plt.subplots: dpi must be positive and finite") << dpi;
    EXPECT_EQ(error(R"({"dpi": 50.5})"), "");
    for (const char* figsize : {"[-7, 7]", "[4, -0.001]", R"([{"$float": "nan"}, 1])", R"([1, {"$float": "inf"}])"})
        EXPECT_EQ(error(std::string(R"({"figsize": )") + figsize + "}"), "plt.subplots: figsize must be finite and not negative") << figsize;
    EXPECT_EQ(error(R"({"figsize": [0, 3]})"), "");  // (no pixels to save, but a figure)
    EXPECT_EQ(error(R"({"figsize": [4, 0]})"), "");
    for (const char* count : {"1.0", "1.5", "true", "null", "\"1\""}) {
        EXPECT_EQ(error(std::string(R"({"nrows": )") + count + "}"), "plt.subplots: nrows must be an integer") << count;
        EXPECT_EQ(error(std::string(R"({"ncols": )") + count + "}"), "plt.subplots: ncols must be an integer") << count;
    }
    EXPECT_EQ(error(R"({"nrows": 2, "ncols": 2})"), "");
    for (const char* color : {"\"t\"", "\"2\"", "[0.1, 0.2]", "true", "0.5", "\"auto\""}) {
        EXPECT_EQ(error(std::string(R"({"facecolor": )") + color + "}"), "plt.subplots: bad facecolor") << color;
        EXPECT_EQ(error(std::string(R"({"edgecolor": )") + color + "}"), "plt.subplots: bad edgecolor") << color;
    }
    EXPECT_EQ(draw(R"({"call": "figure", "kwargs": {"facecolor": "t"}})").error, "plt.figure: bad facecolor");
    EXPECT_EQ(draw(R"({"call": "figure", "kwargs": {"dpi": 0}})").error, "plt.figure: dpi must be positive and finite");
}

// The figure's colours are any colour: a name, a tuple, 'none'; None is the rcParams'.
TEST(SubplotsCalls, TheFiguresColoursAreAnyColour) {
    const auto trace = [](const std::string& kwargs) {
        const auto drawing = draw(R"({"call": "subplots", "kwargs": )" + kwargs + "}");
        EXPECT_EQ(drawing.error, "") << kwargs;
        return drawing.trace;
    };
    const std::string plain = trace("{}");
    EXPECT_EQ(trace(R"({"facecolor": null, "edgecolor": null})"), plain);
    EXPECT_NE(trace(R"({"facecolor": "red"})"), plain);
    EXPECT_EQ(trace(R"({"facecolor": [1, 0, 0]})"), trace(R"({"facecolor": "red"})"));
    EXPECT_EQ(trace(R"({"facecolor": {"$tuple": [1.0, 0.0, 0.0, 0.2]}})"), trace(R"({"facecolor": "#ff000033"})"));
    EXPECT_NE(trace(R"({"facecolor": "#ff000033"})"), trace(R"({"facecolor": "red"})"));
    EXPECT_EQ(trace(R"({"edgecolor": [0, 0, 1]})"), trace(R"({"edgecolor": "blue"})"));
    EXPECT_NE(trace(R"({"facecolor": "none"})"), plain);
}

TEST(SubplotsCalls, FalseAndNoneShareNothing) {
    const std::string plot = R"(, {"on": "axs[0]", "call": "plot", "args": [[0, 5], [1, 9]]})";
    const auto plain = draw(R"({"call": "subplots", "args": [2, 1], "as": ["fig", "axs"]})" + plot);
    const auto no = draw(R"({"call": "subplots", "args": [2, 1], "kwargs": {"sharex": false, "sharey": "none"}, "as": ["fig", "axs"]})" + plot);
    const auto all = draw(R"({"call": "subplots", "args": [2, 1], "kwargs": {"sharex": true}, "as": ["fig", "axs"]})" + plot);
    const auto word = draw(R"({"call": "subplots", "args": [2, 1], "kwargs": {"sharex": "all"}, "as": ["fig", "axs"]})" + plot);
    EXPECT_EQ(plain.error, "");
    EXPECT_EQ(no.error, "");
    EXPECT_EQ(all.error, "");
    EXPECT_EQ(no.trace, plain.trace);
    EXPECT_NE(all.trace, plain.trace);
    EXPECT_EQ(word.trace, all.trace);
}

// rcParams["savefig.*"] that matplotlib would not take (or could not save with) stop the drawing.
TEST(SaveOptions, RefuseWhatCannotBeSaved) {
    const auto error = [](const std::string& rc) {
        std::string parseError;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": )" + rc + R"(, "calls": [{"call": "subplots", "as": ["fig", "ax"]}]})", &parseError);
        EXPECT_TRUE(figure.has_value()) << parseError;
        if (!figure) return std::string();
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const std::string agg = calculate_plot::engine::drawAgg(*figure, options).error;
        EXPECT_EQ(calculate_plot::engine::drawSvg(*figure, options).error, agg);
        return agg;
    };
    EXPECT_EQ(error(R"({"savefig.dpi": 0})"), "rc savefig.dpi must be positive");
    EXPECT_EQ(error(R"({"savefig.dpi": -72})"), "rc savefig.dpi must be positive");
    EXPECT_EQ(error(R"({"savefig.dpi": {"$float": "nan"}})"),
              "rc savefig.dpi: this value of savefig.dpi is not supported yet");
    EXPECT_EQ(error(R"({"savefig.dpi": "screen"})"),
              "rc savefig.dpi: the value given for savefig.dpi is not valid: the value is not the string \"figure\" and could "
              "not be converted to float");
    EXPECT_EQ(error(R"({"savefig.bbox": "loose"})"),
              "rc savefig.bbox: the value given for savefig.bbox is not valid: bbox should be 'tight' or 'standard'");
    EXPECT_EQ(error(R"({"savefig.bbox": 1})"),
              "rc savefig.bbox: the value given for savefig.bbox is not valid: bbox should be 'tight' or 'standard'");
    EXPECT_EQ(error(R"({"savefig.facecolor": "not a colour"})"),
              "rc savefig.facecolor: the value given for savefig.facecolor is not valid: the value does not look like a color arg");
    EXPECT_EQ(error(R"({"savefig.edgecolor": "not a colour"})"),
              "rc savefig.edgecolor: the value given for savefig.edgecolor is not valid: the value does not look like a color arg");
    EXPECT_EQ(error(R"({"savefig.bbox": null, "savefig.dpi": 50.5, "savefig.facecolor": "auto", "savefig.edgecolor": "C1"})"), "");
    // the other spellings matplotlib takes
    EXPECT_EQ(error(R"({"savefig.bbox": "Standard", "savefig.dpi": "150", "savefig.facecolor": "Auto", "savefig.edgecolor": "ff0000"})"),
              "rc savefig.facecolor: the value given for savefig.facecolor is not valid: the value does not look like a color arg");
    EXPECT_EQ(error(R"({"savefig.bbox": "Standard", "savefig.dpi": "150", "savefig.facecolor": "auto", "savefig.edgecolor": "ff0000"})"), "");
    EXPECT_EQ(error(R"({"savefig.bbox": "TIGHT", "savefig.dpi": "Figure"})"),
              "rc savefig.dpi: the value given for savefig.dpi is not valid: the value is not the string \"figure\" and could "
              "not be converted to float");
}

}  // namespace

class AxisRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(AxisRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, AxisRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0].xaxis", "call": "set_major_formatter"})",
                "axs[0].xaxis.set_major_formatter: missing 1 required positional argument: 'formatter'"},
        Refusal{R"({"on": "axs[0].xaxis", "call": "set_major_formatter", "args": [{"$new": "NullFormatter"}, 1]})",
                "axs[0].xaxis.set_major_formatter: too many positional arguments"},
        Refusal{R"({"on": "axs[0].xaxis", "call": "set_major_formatter", "args": [{"$new": "NullFormatter"}],
                    "kwargs": {"formatter": {"$new": "NullFormatter"}}})",
                "axs[0].xaxis.set_major_formatter: got multiple values for argument 'formatter'"},
        Refusal{R"({"on": "axs[0].yaxis", "call": "set_minor_formatter", "kwargs": {"fmt": {"$new": "NullFormatter"}}})",
                "axs[0].yaxis.set_minor_formatter: got an unexpected keyword argument 'fmt'"},
        Refusal{R"({"on": "axs[0].yaxis", "call": "set_minor_formatter", "args": [3]})",
                "axs[0].yaxis.set_minor_formatter: formatter must be one the figure file made (mticker), a format string or a function of x and pos"},
        Refusal{R"({"on": "axs[0].yaxis", "call": "set_minor_formatter", "args": [{"$new": "ScalarFormatter"}]})",
                "axs[0].yaxis.set_minor_formatter: formatter must be one the figure file made (mticker), a format string or a function of x and pos"},
        Refusal{R"({"on": "axs[0].xaxis", "call": "set_major_locator", "args": [{"$new": "NullLocator"}]})",
                "axs[0].xaxis.set_major_locator: locator must be a locator the figure file made (mticker)"},
        Refusal{R"({"on": "axs[0].zaxis", "call": "set_major_formatter", "args": [{"$new": "NullFormatter"}]})",
                "axs[0].zaxis is not supported yet"},
        Refusal{R"({"on": "fig.xaxis", "call": "set_major_formatter", "args": [{"$new": "NullFormatter"}]})",
                "fig.xaxis is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [{"$new": "NullFormatter"}]})",
                "axs[0].plot: y must be a list of numbers"}));

// A line style (offset, on-off sequence) is a tuple; Matplotlib refuses the rest, and dashes that are
// negative or all zero when the line is drawn.
TEST(LineCalls, DashTuplesAreReadAsMatplotlibReadsThem) {
    const auto plot = [](const std::string& style) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]], "kwargs": {"linestyle": )" + style + "}}").error;
    };
    EXPECT_EQ(plot(R"({"$tuple": [0, {"$tuple": [4, 2]}]})"), "");
    EXPECT_EQ(plot(R"({"$tuple": [1, null]})"), "");
    EXPECT_EQ(plot(R"([0, [4, 2]])"), "axs[0].plot: bad linestyle");
    EXPECT_EQ(plot(R"({"$tuple": [null, {"$tuple": [4, 2]}]})"), "axs[0].plot: bad linestyle");
    EXPECT_EQ(plot(R"({"$tuple": [0, {"$tuple": [4, 2]}, 1]})"), "axs[0].plot: bad linestyle");
    EXPECT_EQ(plot(R"({"$tuple": [0, "4 2"]})"), "axs[0].plot: bad linestyle");
    EXPECT_EQ(plot(R"({"$tuple": [0, {"$tuple": [4, -2]}]})"), "All values in the dash list must be non-negative");
    EXPECT_EQ(plot(R"({"$tuple": [0, {"$tuple": [0, 0]}]})"), "At least one value in the dash list must be positive");
}

// Markers 0 to 11 (TICKLEFT ... CARETDOWNBASE) are numbers, as markers.py's dict finds them (a bool or a
// float of the same value too); their names are no marker a figure file can give.
TEST(MarkerCalls, IntegerMarkersAreMatplotlibs) {
    const auto error = [](const std::string& call, const std::string& marker) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": ")" + call + R"(", "args": [[0, 1], [0, 1]], "kwargs": {"marker": )" +
                    marker + "}}")
            .error;
    };
    for (const char* call : {"plot", "scatter"}) {
        for (const char* ok : {"0", "4", "11", "true", "false", "4.0"}) EXPECT_EQ(error(call, ok), "") << call << " " << ok;
        const std::string where = std::string("axs[0].") + call + ": ";
        EXPECT_EQ(error(call, "12"), where + "Unrecognized marker style 12");
        EXPECT_EQ(error(call, "-1"), where + "Unrecognized marker style -1");
        EXPECT_EQ(error(call, "4.5"), where + "Unrecognized marker style 4.5");
        EXPECT_EQ(error(call, R"("tickleft")"), where + "Unrecognized marker style 'tickleft'");
        EXPECT_EQ(error(call, R"("caretdownbase")"), where + "Unrecognized marker style 'caretdownbase'");
    }
}

// add_subplot and plt.subplot read their arguments as SubplotSpec._from_subplot_args does.
TEST(SubplotCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args) {
        return draw(R"({"call": "figure", "as": "fig"}, {"on": "fig", "call": "add_subplot", "args": )" + args + "}").error;
    };
    EXPECT_EQ(error("[]"), "");
    EXPECT_EQ(error("[111]"), "");
    EXPECT_EQ(error(R"([2, 2, {"$tuple": [-1, 4]}])"), "");
    EXPECT_EQ(error("[1111]"), "fig.add_subplot: Single argument to subplot must be a three-digit integer, not 1111");
    EXPECT_EQ(error("[true]"), "fig.add_subplot: Single argument to subplot must be a three-digit integer, not True");
    EXPECT_EQ(error("[110]"), "fig.add_subplot: num must be an integer with 1 <= num <= 1, not 0");
    EXPECT_EQ(error("[2, 2, 5]"), "fig.add_subplot: num must be an integer with 1 <= num <= 4, not 5");
    EXPECT_EQ(error(R"([2, 2, {"$tuple": [0, 1]}])"), "fig.add_subplot: GridSpec slice would result in no space allocated for subplot");
    EXPECT_EQ(error(R"([2, 2, {"$tuple": [3, 1]}])"), "fig.add_subplot: GridSpec slice would result in no space allocated for subplot");
    EXPECT_EQ(error("[0, 1, 1]"), "fig.add_subplot: Number of rows must be a positive integer, not 0");
    EXPECT_EQ(error("[1.5, 1, 1]"), "fig.add_subplot: Number of rows must be a positive integer, not 1.5");
    EXPECT_EQ(error("[1, 2]"), "fig.add_subplot: subplot() takes 1 or 3 positional arguments but 2 were given");
    EXPECT_EQ(error(R"([2, 2, {"$tuple": [1, 2.5]}])"), "fig.add_subplot: Subplot specifier tuple must contain integers, not (1, 2.5)");
    EXPECT_EQ(draw(R"({"call": "plot", "args": [[0, 1]]}, {"call": "xlim"})").error,
              "plt.xlim() without arguments (the limits as they are) is not supported yet");
}

// ax.set(**kwargs): each keyword through its setter, in order; positional arguments are refused.
TEST(AxesCalls, SetGoesThroughTheSetters) {
    const auto error = [](const std::string& call) { return draw(kSubplots + call).error; };
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "kwargs": {"xlim": [0, 1], "title": "t"}})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "args": [1]})"), "axs[0].set: set() takes 1 positional argument but 2 were given");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "kwargs": {"aspect": "equal"}})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "kwargs": {"facecolor": "r"}})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "kwargs": {"fc": "r", "facecolor": "g"}})"),
              "axs[0].set: Got both 'fc' and 'facecolor', which are aliases of one another");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "kwargs": {"navigate": true}})"), "axs[0].set: set(navigate=...) is not supported yet");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_aspect", "args": [-1]})"), "axs[0].set_aspect: aspect must be finite and positive ");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_aspect", "args": [1, "datalim"]})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_aspect", "args": [1, "data"]})"),
              "axs[0].set_aspect: 'data' is not a valid value for adjustable. Supported values are 'box', 'datalim'");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_aspect", "args": [1], "kwargs": {"anchor": "X"}})"),
              "axs[0].set_aspect: argument must be among C, SW, S, SE, E, NE, N, NW, W");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set", "kwargs": {"xlim": [0, {"$float": "nan"}]}})").find("axs[0].set_xlim"), 0u);
}

// fig.add_axes(rect) and plt.axes(rect): four finite numbers, not negative in size.
TEST(SubplotCalls, AxesAtARect) {
    const auto error = [](const std::string& call) { return draw(R"({"call": "figure", "as": "fig"}, )" + call).error; };
    EXPECT_EQ(error(R"({"on": "fig", "call": "add_axes", "args": [[0.1, 0.1, 0.5, 0.5]]})"), "");
    EXPECT_EQ(error(R"({"on": "fig", "call": "add_axes", "args": [[0.1, 0.1, 0.5]]})"), "fig.add_axes: rect must be (left, bottom, width, height)");
    EXPECT_EQ(error(R"({"on": "fig", "call": "add_axes", "args": [[0.1, 0.1, -0.5, 0.5]]})"), "fig.add_axes: Width and height specified must be non-negative");
    EXPECT_EQ(error(R"({"on": "fig", "call": "add_axes", "args": [[0.1, {"$float": "inf"}, 0.5, 0.5]]})"),
              "fig.add_axes: all entries in rect must be finite not [0.1, inf, 0.5, 0.5]");
    EXPECT_EQ(error(R"({"call": "axes", "args": [[0.1, 0.1, 0.5, 0.5]], "kwargs": {"wobble": "r"}})"),
              "plt.axes: unsupported keyword wobble");
    EXPECT_EQ(error(R"({"call": "plot", "args": [[1, 2]]}, {"call": "waitforbuttonpress"})"), "unsupported call: plt.waitforbuttonpress");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "loglog", "args": [[1, 2]], "kwargs": {"base": 2}})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "loglog", "args": [[1, 2]], "kwargs": {"basex": 2}})").error,
              "axs[0].loglog: LogScale.__init__() got an unexpected keyword argument 'basex'");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_xscale", "args": ["log"], "kwargs": {"base": 1}})").error,
              "axs[0].set_xscale: The log base cannot be <= 0 or == 1");
}

// bar and barh: their arguments broadcast together; labels one per bar or one for all.
TEST(BarCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "bar", "args": [[1, 2, 3], [4, 5, 6]], "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("{}"), "");
    EXPECT_EQ(error(R"({"width": [0.5, 0.5]})"), "axs[0].bar: the arguments cannot be broadcast to one shape");
    EXPECT_EQ(error(R"({"label": ["a", "b"]})"), "axs[0].bar: number of labels (2) does not match number of bars (3).");
    EXPECT_EQ(error(R"({"align": "left"})"), "axs[0].bar: align must be 'center' or 'edge'");
    EXPECT_EQ(error(R"({"tick_label": ["a", "b", "c"]})"), "");
    EXPECT_EQ(error(R"({"tick_label": ["a", "b"]})"), "axs[0].bar: tick_label must be one label, or one for each bar");
    EXPECT_EQ(error(R"({"yerr": 1, "error_kw": {"$dict": {"capsize": 2, "zorder": null}}})"), "");
    EXPECT_EQ(error(R"({"yerr": 1, "error_kw": 3})"), "axs[0].bar: error_kw must be a dict");
    EXPECT_EQ(error(R"({"yerr": 1, "error_kw": {"$dict": {"fmt": "o"}}})"),
              "axs[0].bar: errorbar() got multiple values for keyword argument 'fmt'");
    EXPECT_EQ(error(R"({"lw": 1, "linewidth": 2})").find("axs[0].bar:"), 0u);
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "bar", "args": [[1, 2]]})").error, "axs[0].bar: height is required");
}

// Axes.fill: (x, y[, colour]) groups as plot reads them; the keywords go to the polygons, whose
// properties are what Polygon.set takes.
TEST(FillCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "fill", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string one = "[[0, 1, 2], [0, 1, 0]]";
    EXPECT_EQ(error(one, "{}"), "");
    EXPECT_EQ(error("[]", "{}"), "");  // (no polygon)
    EXPECT_EQ(error("[[0, 1, 2], [0, 1, 0], [3, 4], [0, 1]]", R"({"label": "a"})"), "");
    EXPECT_EQ(error(one, R"({"x": [1, 2]})"), "axs[0].fill: got an unexpected keyword argument 'x'");
    EXPECT_EQ(error(one, R"({"y": [1, 2]})"), "axs[0].fill: got an unexpected keyword argument 'y'");
    EXPECT_EQ(error("[[0, 1, 2], [0, 1, 0], [3, 4], [0, 1]]", R"({"label": ["a", "b"]})"),
              "axs[0].fill: plot() with multiple groups of data (i.e., pairs of x and y) does not support multiple labels");
    EXPECT_EQ(error("[[0, 1], [0, 1], [0, 1]]", "{}"), "");  // (x, y, then y alone: two polygons)
    EXPECT_EQ(error("[[0, 1, 2], [0, 1]]", "{}"), "axs[0].fill: x and y must have same first dimension");
    EXPECT_EQ(error(one, R"({"data": [1]})"), "");  // ([0, 1, 0] can be read as a colour, so it is taken for a format, then drawn as data)
    EXPECT_EQ(error("[[0, 1, 2], [0, 5, 0]]", R"({"data": [1]})"),
              "axs[0].fill: with data, a list as the second of two arguments is neither a data key nor a format string: give an array");
    EXPECT_EQ(error(one, R"({"markevery": 2})"), "axs[0].fill: unsupported keyword markevery");
    EXPECT_EQ(error(one, R"({"closed": "yes"})"), "axs[0].fill: closed must be True, False or None");
    EXPECT_EQ(error(one, R"({"c": "r", "color": "g"})").find("axs[0].fill:"), 0u);
    EXPECT_EQ(error(one, R"({"fc": "r", "facecolor": "g"})").find("axs[0].fill:"), 0u);
    EXPECT_EQ(error(one, R"({"facecolor": "nonsense"})").find("axs[0].fill: facecolor is not a colour"), 0u);
    EXPECT_EQ(draw(R"({"call": "fill", "args": [[0, 1, 2], [0, 1, 0]]})").error, "");  // (plt.fill: on the current Axes)
}

// plt.Polygon(xy, closed=True, **kwargs) makes a patch the figure file names; ax.add_patch adds it.
TEST(FillCalls, APolygonIsMadeThenAdded) {
    const std::string tri = R"({"call": "Polygon", "args": [[[0, 0], [1, 1], [1, 0]]], "as": "tri"},)";
    const std::string add = R"({"on": "axs[0]", "call": "add_patch", "args": [{"$ref": "tri"}]})";
    EXPECT_EQ(draw(kSubplots + tri + add).error, "");
    EXPECT_EQ(draw(kSubplots + R"({"call": "Polygon", "args": [[[0, 0], [1, 1]]]})").error, "");  // (made, not added)
    EXPECT_EQ(draw(kSubplots + tri + add + "," + add).error, "axs[0].add_patch: tri is in an Axes already (not supported yet)");
    EXPECT_EQ(draw(kSubplots + R"({"call": "Polygon", "args": [[0, 1, 2]], "as": "p"})").error,
              "plt.Polygon: xy must be a list of (x, y) points");
    EXPECT_EQ(draw(kSubplots + R"({"call": "Polygon", "args": [], "as": "p"})").error, "plt.Polygon: xy is required");
    EXPECT_EQ(draw(kSubplots + R"({"call": "Polygon", "args": [[[0, 0]]], "kwargs": {"markevery": 2}, "as": "p"})").error,
              "plt.Polygon: unsupported keyword markevery");
    EXPECT_EQ(draw(kSubplots + R"({"call": "Polygon", "args": [[[0, 0]]], "as": ["p", "q"]})").error,
              "plt.Polygon returns one object: name it once");
    EXPECT_EQ(draw(kSubplots + R"({"call": "subplots", "as": ["f2", "a2"]},)" + tri +
                   R"({"on": "a2", "call": "add_patch", "args": [{"$ref": "tri"}]})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "add_patch", "args": [1]})").error,
              "axs[0].add_patch: the patch must be one the figure file made (a {\"$ref\": name})");
}

// Axes.annotate(text, xy, xytext=None, xycoords='data', textcoords=None, arrowprops=None,
// annotation_clip=None, **Text properties); arrows are not drawn yet.
TEST(AnnotateCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "annotate", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error(R"(["a", [1, 2]])", "{}"), "");
    EXPECT_EQ(error(R"(["a"])", R"({"xy": [1, 2], "xytext": [3, 4], "textcoords": "offset points"})"), "");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": {"$tuple": ["data", "axes fraction"]}})"), "");
    EXPECT_EQ(error(R"(["a"])", "{}"), "axs[0].annotate: xy is required");
    EXPECT_EQ(error(R"(["a", [1, 2, 3]])", "{}"), "axs[0].annotate: xy must be a pair of numbers");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"arrowprops": {"$tuple": []}})"), "axs[0].annotate: arrowprops must be a dict ({\"$dict\": {...}}) or None");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": "offset points"})"), "axs[0].annotate: xycoords cannot be an offset coordinate");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"textcoords": "axes"})"), "axs[0].annotate: 'axes' is not a valid coordinate");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"textcoords": "figure inches"})"), "axs[0].annotate: 'inches' is not a recognized unit");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": "polar"})"), "");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": {"$ref": "axs[1]"}})"), "");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": 3})").find("axs[0].annotate: 'xycoords' must be an instance of str"), 0u);
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": {"$tuple": ["data"]}})"), "axs[0].annotate: a tuple of coordinates must have two");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"xycoords": {"$ref": "axs[0].xaxis"}})"), "axs[0].annotate: the box of axs[0].xaxis as coordinates is not supported yet");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"wrap": "yes"})"), "axs[0].annotate: wrap must be True or False");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"annotation_clip": "yes"})"), "axs[0].annotate: annotation_clip must be True, False or None");
    EXPECT_EQ(error(R"(["a", [1, 2]])", R"({"fontsize": "huge"})").find("axs[0].annotate:"), 0u);
    EXPECT_EQ(draw(kSubplots + R"({"call": "annotate", "args": ["a", [1, 2]]})").error, "");  // (plt.annotate)
}

// matplotlib.sankey: what Sankey() and add() refuse
TEST(SankeyCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto made = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "sankey", "call": "Sankey", "args": [{"$ref": "axs[0]"}], "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(made("{}"), "");
    EXPECT_EQ(made(R"({"gap": -1})"), "sankey.Sankey: 'gap' is negative, which is not allowed because it would cause the paths to overlap");
    EXPECT_EQ(made(R"({"gap": 0.05})"), "sankey.Sankey: 'radius' is greater than 'gap', which is not allowed because it would cause the paths to overlap");
    EXPECT_EQ(made(R"({"head_angle": -1})").find("sankey.Sankey: 'head_angle' is negative"), 0u);
    EXPECT_EQ(made(R"({"tolerance": -1})"), "sankey.Sankey: 'tolerance' is negative, but it must be a magnitude");
    EXPECT_EQ(made(R"({"scale": "a"})"), "sankey.Sankey: scale must be a finite number");
    EXPECT_EQ(made(R"({"unit": 3})"), "sankey.Sankey: unit must be a string or None");
    EXPECT_EQ(made(R"({"format": 3})"), "sankey.Sankey: format must be a format string (a callable is not supported)");
    EXPECT_EQ(made(R"({"wobble": 3})").find("sankey.Sankey: "), 0u);  // (it is add's, and then the patch's)
    EXPECT_EQ(draw(kSubplots + R"({"on": "sankey", "call": "Sankey", "args": [3]})").error.find("sankey.Sankey: ax must be an Axes"), 0u);
    EXPECT_EQ(draw(kSubplots + R"({"on": "sankey", "call": "River"})").error, "sankey.River is not supported yet");
    const auto add = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "sankey", "call": "Sankey", "args": [{"$ref": "axs[0]"}], "kwargs": {"flows": [1, 1e-9, -1]}, "as": "s"},
                                   {"on": "s", "call": "add", "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(add("{}"), "");
    EXPECT_EQ(add(R"({"flows": "a"})"), "s.add: flows must be a list of numbers");
    EXPECT_EQ(add(R"({"flows": []})").find("s.add: flows must"), 0u);
    EXPECT_EQ(add(R"({"orientations": [0, 0, 0]})"), "s.add: The shapes of 'flows' (2,) and 'orientations' (3,) are incompatible");
    EXPECT_EQ(add(R"({"orientations": [0, 5]})"), "s.add: The value of orientations[1] is 5, but it must be -1, 0, or 1");
    EXPECT_EQ(add(R"({"labels": ["a", "b", "c"]})"), "s.add: The shapes of 'flows' (2,) and 'labels' (3,) are incompatible");
    EXPECT_EQ(add(R"({"labels": 3})"), "s.add: labels must be strings or None");
    EXPECT_EQ(add(R"({"trunklength": -1})"), "s.add: 'trunklength' is negative, which is not allowed because it would cause poor layout");
    EXPECT_EQ(add(R"({"pathlengths": [1]})"), "s.add: The lengths of 'flows' (2) and 'pathlengths' (1) are incompatible");
    EXPECT_EQ(add(R"({"prior": -1})"), "s.add: The index of the prior diagram is negative");
    EXPECT_EQ(add(R"({"prior": 1})"), "s.add: The index of the prior diagram is 1, but there are only 1 other diagrams");
    EXPECT_EQ(add(R"({"prior": 0, "connect": [-1, 0]})"), "s.add: At least one of the connection indices is negative");
    EXPECT_EQ(add(R"({"prior": 0, "connect": [3, 0]})"), "s.add: The connection index to the source diagram is 3, but that diagram has only 3 flows");
    EXPECT_EQ(add(R"({"prior": 0, "connect": [2, 2]})"), "s.add: The connection index to this diagram is 2, but this diagram has only 2 flows");
    EXPECT_EQ(add(R"({"prior": 0, "connect": [1, 0]})").find("s.add: The connection cannot be made"), 0u);
    EXPECT_EQ(add(R"({"prior": 0})"), "s.add: The scaled sum of the connected flows is 2.0, which is not within the tolerance (1e-06)");
    EXPECT_EQ(add(R"({"prior": 0, "connect": [2, 0]})"), "");
    EXPECT_EQ(add(R"({"wobble": 1})").find("s.add: "), 0u);
}

// What stands for a font: None, a fontconfig pattern or a dict
TEST(TextCalls, FontPropertiesAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& font) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "text", "args": [0, 0, "a"], "kwargs": {"fontproperties": )" + font + "}}").error;
    };
    EXPECT_EQ(error("null"), "");
    EXPECT_EQ(error(R"("serif:bold")"), "");
    EXPECT_EQ(error(R"("serif:wobble")"), "axs[0].text: fontproperties: 'serif:wobble' is not a fontconfig pattern");
    EXPECT_EQ(error(R"("serif:file=x.ttf")"), "axs[0].text: fontproperties: a font file is not supported yet");
    EXPECT_EQ(error(R"({"$dict": {"fname": "x.ttf"}})"), "axs[0].text: fontproperties: a font file is not supported yet");
    EXPECT_EQ(error(R"({"$dict": {"wobble": 1}})"), "axs[0].text: FontProperties.__init__() got an unexpected keyword argument 'wobble'");
    EXPECT_EQ(error("3"), "axs[0].text: fontproperties must be a dict ({\"$dict\": {...}}) or None");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "legend", "kwargs": {"title_fontsize": 3, "title_fontproperties": "serif"}})").error.find(
                  "axs[0].legend: title_fontsize and title_fontproperties can't be specified at the same time"), 0u);
}

// A new figure forgets the diagrams of the one before
TEST(SankeyCalls, AreForgottenWithTheirFigure) {
    EXPECT_NE(draw(kSubplots + R"({"on": "sankey", "call": "Sankey", "args": [{"$ref": "axs[0]"}], "as": "s"}, {"call": "figure"}, {"on": "s", "call": "add"})").error, "");
}

// Colormaps made by a figure file: matplotlib.colors' classes, and their methods
TEST(ColormapCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const auto listed = [&](const std::string& rest) { return error(R"({"on": "colors", "call": "ListedColormap", )" + rest + "}"); };
    EXPECT_EQ(listed(R"("args": [["r", "g"]])"), "");
    EXPECT_EQ(listed(R"("args": [["r", "g"], "two", 5])"), "");
    EXPECT_EQ(listed(R"("args": [[]])"), "colors.ListedColormap: colors must be a list of colours");
    EXPECT_EQ(listed(R"("args": [["r", "nocolour"]])"), "colors.ListedColormap: colors must be a list of colours");
    EXPECT_EQ(listed(R"("args": [["r"], "one", 0])"), "colors.ListedColormap: N must be an integer from 1 to 65536");
    EXPECT_EQ(listed(R"("args": [["r"]], "kwargs": {"over": "nocolour"})").find("colors.ListedColormap: over"), 0u);
    EXPECT_EQ(listed(R"("args": [["r"]], "kwargs": {"wobble": 1})"), "colors.ListedColormap: got an unexpected keyword argument 'wobble'");
    const auto fromList = [&](const std::string& rest) { return error(R"({"on": "colors.LinearSegmentedColormap", "call": "from_list", )" + rest + "}"); };
    EXPECT_EQ(fromList(R"("args": ["a", [[0, "r"], [1, "g"]]])"), "");
    EXPECT_EQ(fromList(R"("args": ["a", [[0, "r"], [0.9, "g"]]])"), "colors.LinearSegmentedColormap.from_list: data mapping points must start with x=0 and end with x=1");
    EXPECT_EQ(fromList(R"("args": ["a", [[0, "r"], [2, "b"], [1, "g"]]])"),
              "colors.LinearSegmentedColormap.from_list: the values passed in the (value, color) pairs must increase monotonically from 0 to 1.");
    EXPECT_EQ(fromList(R"("args": ["a", ["r", "g"]], "kwargs": {"gamma": -1})"), "colors.LinearSegmentedColormap.from_list: gamma must be a positive number");
    const auto segmented = [&](const std::string& data) { return error(R"({"on": "colors", "call": "LinearSegmentedColormap", "args": ["s", )" + data + "]}"); };
    const std::string ramp = "[[0, 0, 0], [1, 1, 1]]";
    EXPECT_EQ(segmented(R"({"$dict": {"red": )" + ramp + R"(, "green": )" + ramp + R"(, "blue": )" + ramp + "}}"), "");
    EXPECT_EQ(segmented(R"({"$dict": {"red": )" + ramp + "}}"), "colors.LinearSegmentedColormap: KeyError: 'green'");
    EXPECT_EQ(segmented(R"({"$dict": {"red": [[0.5, 0, 0], [1, 1, 1]], "green": )" + ramp + R"(, "blue": )" + ramp + "}}"),
              "colors.LinearSegmentedColormap: data mapping points must start with x=0 and end with x=1");
    EXPECT_EQ(segmented("3"), "colors.LinearSegmentedColormap: segmentdata must be a dict ({\"$dict\": {...}})");
}

TEST(ColormapCalls, MethodsSayWhatTheyCannotTake) {
    const auto on = [](const std::string& rest, const std::string& more = "") {
        return draw(kSubplots + R"({"call": "get_cmap", "args": ["viridis"], "as": "cm"}, )" + more + R"({"on": "cm", )" + rest + "}").error;
    };
    EXPECT_EQ(on(R"("call": "set_bad", "args": ["r"])"), "");
    EXPECT_EQ(on(R"("call": "with_alpha", "args": [2])"), "cm.with_alpha: 'alpha' must be between 0 and 1, inclusive");
    EXPECT_EQ(on(R"("call": "resampled", "args": [0])"), "cm.resampled: lutsize must be an integer from 1 to 65536");
    EXPECT_EQ(on(R"("call": "is_gray")"), "cm.is_gray is not supported yet");
    EXPECT_EQ(on(R"("call": "set_over", "args": ["r"])", R"({"on": "axs[0]", "call": "imshow", "args": [[[1, 2], [3, 4]]], "kwargs": {"cmap": {"$ref": "cm"}}},)"),
              "cm.set_over: changing a colormap that is in use is not supported yet: use with_extremes, or change it before");
    EXPECT_EQ(on(R"("call": "__call__", "args": [[[1, 2], [3, 4]]])"), "cm: takes an array ({\"$array\": ...}, or one a call gave)");
    EXPECT_EQ(draw(kSubplots + R"({"call": "get_cmap", "args": ["virids"]})").error, "plt.get_cmap: 'virids' is not a valid value for name");
    EXPECT_EQ(draw(kSubplots + R"({"on": "colors", "call": "ListedColormap", "args": [["r"], "own"], "as": "cm"}, {"call": "set_cmap", "args": [{"$ref": "cm"}]})").error,
              "plt.set_cmap: 'own' is not the name of a registered colormap: matplotlib cannot save the figure then");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "imshow", "args": [[[1, 2], [3, 4]]], "kwargs": {"cmap": {"$ref": "axs"}}})").error,
              "axs[0].imshow: axs is not a colormap the figure file made");
    // a name used again is no longer the colormap
    EXPECT_EQ(on(R"("call": "copy")", R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "as": "cm"},)"), "unsupported call: cm.copy");
}

TEST(ColormapCalls, SeveralVariablesAreReadAsMatplotlibReadsThem) {
    const std::string x = R"({"$array": {"dtype": "float64", "data": [[0.1, 0.2], [0.3, 0.4]]}})";
    const auto bi = [&](const std::string& rest) { return draw(kSubplots + R"({"on": "mpl.bivar_colormaps", "call": "__getitem__", "args": ["BiCone"], "as": "cm"}, {"on": "cm", )" + rest + "}").error; };
    EXPECT_EQ(bi(R"("call": "__call__", "args": [[)" + x + "," + x + "]]"), "");
    EXPECT_EQ(bi(R"("call": "__call__", "args": [[)" + x + "]]"), "cm: the data must be a sequence of 2 arrays");
    EXPECT_EQ(bi(R"("call": "__call__", "args": [[)" + x + R"(, {"$array": {"dtype": "float64", "data": [[1, 2]]}}]])"), "cm: the arrays must have the same shape");
    EXPECT_EQ(bi(R"("call": "__call__", "args": [[)" + x + R"(, {"$array": {"dtype": "int64", "data": [[1, 2], [3, 4]]}}]])"),
              "cm: Circular bivariate colormaps are only implemented for use with with floats");
    EXPECT_EQ(bi(R"("call": "__getitem__", "args": [2])"), "cm: KeyError: only 0 or 1 are valid keys for BivarColormap");
    EXPECT_EQ(bi(R"("call": "with_extremes", "kwargs": {"shape": "star"})"),
              "cm.with_extremes: 'star' is not a valid value for shape; supported values are 'square', 'circle', 'ignore', 'circleignore'");
    EXPECT_EQ(bi(R"("call": "resampled", "args": [[1, 2, 3]])"), "cm.resampled: lutshape must be of length 2");
    EXPECT_EQ(draw(kSubplots + R"({"on": "mpl.bivar_colormaps", "call": "__getitem__", "args": ["viridis"]})").error,
              "mpl.bivar_colormaps: KeyError: \"'viridis' is not a known colormap name\"");
    EXPECT_EQ(draw(kSubplots + R"({"on": "mpl.rcParams", "call": "__getitem__", "args": ["x"]})").error, "mpl.rcParams.__getitem__ is not supported yet");
    const auto several = [&](const std::string& args) { return draw(kSubplots + R"({"on": "colors", "call": "MultivarColormap", "args": )" + args + "}").error; };
    EXPECT_EQ(several(R"([["Reds", "Blues"], "sRGB_add"])"), "");
    EXPECT_EQ(several(R"([["Reds"], "sRGB_add"])"), "colors.MultivarColormap: A MultivarColormap must have more than one colormap.");
    EXPECT_EQ(several(R"([["Reds", "Blues"], "add"])"), "colors.MultivarColormap: 'add' is not a valid value for combination_mode; supported values are 'sRGB_add', 'sRGB_sub'");
    const auto multi = [&](const std::string& rest) { return draw(kSubplots + R"({"on": "mpl.multivar_colormaps", "call": "__getitem__", "args": ["3VarAddA"], "as": "cm"}, {"on": "cm", )" + rest + "}").error; };
    EXPECT_EQ(multi(R"("call": "with_extremes", "kwargs": {"under": ["r"]})"), "cm.with_extremes: *under* must contain a color for each scalar colormap i.e. be of length 3");
    EXPECT_EQ(multi(R"("call": "__call__", "args": [[)" + x + "," + x + "," + x + R"(]], "kwargs": {"bytes": true, "clip": false})"),
              "cm: clip cannot be false while bytes is true as uint8 does not support values below 0 or above 255.");
}

TEST(LightCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const std::string z = R"({"$array": {"dtype": "float64", "data": [[1, 2], [3, 4]]}})";
    const auto light = [&](const std::string& rest) {
        return draw(kSubplots + R"({"call": "get_cmap", "as": "cm"}, {"on": "colors", "call": "LightSource", "as": "ls"}, {"on": "ls", )" + rest + "}").error;
    };
    EXPECT_EQ(light(R"("call": "hillshade", "args": [)" + z + "]"), "");
    EXPECT_EQ(light(R"("call": "hillshade", "args": [[[1, 2], [3, 4]]])"), "ls.hillshade: elevation must be an array ({\"$array\": ...}, or one a call gave)");
    EXPECT_EQ(light(R"("call": "hillshade", "args": [{"$array": {"dtype": "float64", "data": [[1, 2]]}}])"),
              "ls.hillshade: Shape of array too small to calculate a numerical gradient, at least (edge_order + 1) elements are required.");
    EXPECT_EQ(light(R"("call": "hillshade", "args": [{"$array": {"dtype": "uint8", "data": [[1, 2], [3, 4]]}}])"), "ls.hillshade: elevation of uint8 is not supported yet: use float64");
    EXPECT_EQ(light(R"("call": "shade", "args": [)" + z + R"(, {"$ref": "cm"}])"), "");
    EXPECT_EQ(light(R"("call": "shade", "args": [)" + z + R"(, "viridis"])"), "ls.shade: cmap must be a colormap object (plt.get_cmap gives them), not a name");
    EXPECT_EQ(light(R"("call": "shade", "args": [)" + z + R"(, {"$ref": "cm"}], "kwargs": {"blend_mode": "burn"})"),
              "ls.shade: \"blend_mode\" must be 'hsv', 'soft' or 'overlay' (a function is not supported)");
    EXPECT_EQ(light(R"("call": "shade", "args": [)" + z + R"(, {"$ref": "cm"}], "kwargs": {"hsv_max_sat": 1})"), "ls.shade: blend_mode 'overlay' got an unexpected hsv keyword argument");
    const std::string rgb = R"({"$array": {"dtype": "float32", "data": [[[0, 0, 0], [1, 1, 1]]]}})";
    EXPECT_EQ(light(R"("call": "shade_rgb", "args": [)" + rgb + "," + z + "]"), "ls.shade_rgb: the colours and the elevations must have the same shape");
    EXPECT_EQ(light(R"("call": "blend_hsv", "args": [)" + rgb + R"(, {"$array": {"dtype": "float64", "data": [[[0], [1]]]}}])"),
              "ls.blend_hsv: Cannot cast array data from dtype('float64') to dtype('float32') according to the rule 'safe'");
    const auto blended = [&](const std::string& first) {
        return light(R"("call": "blend_hsv", "args": [{"$array": {"dtype": "float64", "data": [[)" + first + R"(, [1, 1, 1]]]}}, {"$array": {"dtype": "float64", "data": [[[0], [1]]]}}])");
    };
    EXPECT_EQ(blended("[1, 0, 0]"), "");
    for (const char* outside : {"[1.5, 0, 0]", "[0, 0, 1.5]", "[-0.5, 0, 0]"}) EXPECT_EQ(blended(outside), "ls.blend_hsv: Input array must be in the range [0, 1].") << outside;
    EXPECT_EQ(light(R"("call": "shine")"), "ls.shine is not supported yet");
    EXPECT_EQ(draw(kSubplots + R"({"on": "colors", "call": "LightSource", "args": ["a"]})").error, "colors.LightSource: azdeg must be a finite number");
}

// Axes.bar_label(container, labels=None, *, fmt='%g', label_type='edge', padding=0, **kwargs): the
// container is a bar call's result, named in the figure file.
TEST(BarCalls, LabelsAreReadAsMatplotlibReadsThem) {
    const std::string bars = R"({"on": "axs[0]", "call": "bar", "args": [[1, 2, 3], [4, 5, 6]], "as": "bars"},)";
    const auto error = [&](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + bars + R"({"on": "axs[0]", "call": "bar_label", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string ref = R"([{"$ref": "bars"}])";
    EXPECT_EQ(error(ref, "{}"), "");
    EXPECT_EQ(error(R"([{"$ref": "bars"}, ["a", "b", "c"]])", R"({"padding": [1, 2, 3], "fmt": "{:.1f}"})"), "");
    EXPECT_EQ(error(ref, R"({"ha": "left"})"), "axs[0].bar_label: Passing 'ha' to bar_label() is not supported.");
    EXPECT_EQ(error(ref, R"({"verticalalignment": "top"})"), "axs[0].bar_label: Passing 'verticalalignment' to bar_label() is not supported.");
    EXPECT_EQ(error(ref, R"({"label_type": "middle"})"),
              "axs[0].bar_label: 'middle' is not a valid value for label_type; supported values are 'edge', 'center'");
    EXPECT_EQ(error(ref, R"({"padding": [1, 2]})"), "axs[0].bar_label: padding must be of length 3 when passed as a sequence");
    EXPECT_EQ(error(R"([{"$ref": "bars"}, ["a", "b", "c", "d"]])", "{}"),
              "axs[0].bar_label: 'NoneType' object has no attribute 'get_bbox'");
    EXPECT_EQ(error(ref, R"({"fmt": "{1}"})"), "axs[0].bar_label: IndexError: Replacement index 1 out of range for positional args tuple");
    EXPECT_EQ(error(ref, R"({"fmt": "%*d"})"), "axs[0].bar_label: this fmt is not supported yet ('*' widths)");
    EXPECT_EQ(error("[1]", "{}"), "axs[0].bar_label: the container must be a bar call's result (a {\"$ref\": name})");
    EXPECT_EQ(error(ref, R"({"fontsize": "huge"})").find("axs[0].bar_label:"), 0u);
}

// Axes.step (plot with a step draw style) and Axes.stairs (a StepPatch)
TEST(StepCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& call, const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": ")" + call + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("step", "[[1, 2], [3, 4]]", R"({"where": "post", "drawstyle": "default"})"), "");
    EXPECT_EQ(error("step", "[[1, 2], [3, 4]]", R"({"where": "after"})"),
              "axs[0].step: 'after' is not a valid value for where; supported values are 'pre', 'post', 'mid'");
    EXPECT_EQ(error("step", "[[1, 2]]", "{}"), "axs[0].step: x and y are required");
    EXPECT_EQ(error("stairs", "[[1, 2]]", R"({"baseline": [0, 1], "fill": true})"), "");
    EXPECT_EQ(error("stairs", "[[1, 2]]", R"({"edges": [0, 1]})"),
              "axs[0].stairs: Size mismatch between \"values\" and \"edges\". Expected `len(values) + 1 == len(edges)`, but "
              "`len(values) = 2` and `len(edges) = 2`.");
    EXPECT_EQ(error("stairs", "[[1, 2]]", R"({"edges": [0, {"$float": "nan"}, 2]})"), "axs[0].stairs: Nan values in \"edges\" are disallowed");
    EXPECT_EQ(error("stairs", "[[1, 2]]", R"({"baseline": [0, 1, 2]})").find("axs[0].stairs: operands could not be broadcast"), 0u);
    EXPECT_EQ(error("stairs", "[[1, 2]]", R"({"capstyle": "round"})"), "");
    EXPECT_EQ(error("stairs", "[[1, 2]]", R"({"capstyle": "flat"})"), "axs[0].stairs: 'flat' is not a valid value for capstyle");
}

// The constructors of matplotlib.patches and matplotlib.path, add_patch and add_artist
TEST(PatchCalls, SayWhatTheyCannotTake) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const auto made = [&](const std::string& name, const std::string& args, const std::string& kwargs = "{}") {
        return error(R"({"on": "mpatches", "call": ")" + name + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + R"(, "as": "p"}, {"on": "axs[0]", "call": "add_patch", "args": [{"$ref": "p"}]})");
    };
    EXPECT_EQ(made("Circle", "[[0, 0], 1]"), "");
    EXPECT_EQ(made("Circle", "[[0, 0], 1, 2]"), "mpatches.Circle: takes 2 positional arguments but 3 were given");
    EXPECT_EQ(made("Circle", "[[0, 0], 1]", R"({"radius": 2})"), "mpatches.Circle: got multiple values for argument 'radius'");
    EXPECT_EQ(made("Circle", "[]"), "mpatches.Circle: missing required argument 'xy'");
    EXPECT_EQ(made("Circle", "[[0, 0], \"a\"]"), "mpatches.Circle: radius must be a finite number");
    EXPECT_EQ(made("Circle", "[[0, 0]]", R"({"colour": "r"})"), "mpatches.Circle: unsupported keyword colour");
    EXPECT_EQ(made("Blob", "[]"), "mpatches.Blob is not supported yet");
    EXPECT_EQ(made("Arc", "[[0, 0], 1, 1]", R"({"fill": true})"), "mpatches.Arc: Arc objects cannot be filled");
    EXPECT_EQ(made("Annulus", "[[0, 0], [2, 1], 1.5]"), "mpatches.Annulus: Width of annulus must be less than or equal to semi-minor axis");
    EXPECT_EQ(made("Rectangle", "[[0, 0], 1, 1]", R"({"rotation_point": [0, 1]})"), "mpatches.Rectangle: `rotation_point` must be one of {'xy', 'center', (number, number)}.");
    EXPECT_EQ(made("FancyArrow", "[0, 0, 1, 1]", R"({"shape": "half"})"), "mpatches.FancyArrow: Got unknown shape: 'half'");
    EXPECT_EQ(made("FancyBboxPatch", "[[0, 0], 1, 1, \"box\"]"), "mpatches.FancyBboxPatch: Unknown style: 'box'");
    EXPECT_EQ(made("FancyArrowPatch", "[[0, 0]]"), "mpatches.FancyArrowPatch: Either posA and posB, or path need to provided");
    EXPECT_EQ(made("ConnectionPatch", "[[0, 0], [1, 1], \"page\"]"), "mpatches.ConnectionPatch: 'page' is not a valid coordinate transformation");
    EXPECT_EQ(made("PathPatch", "[[[0, 0], [1, 1]]]"), "mpatches.PathPatch: path must be a path the figure file made (mpath.Path)");
    EXPECT_EQ(made("StepPatch", "[[1, 2], [0, 1, 2]]", R"({"baseline": [0]})"), "mpatches.StepPatch: baseline must be a number or have as many values as there are steps");
    EXPECT_EQ(made("RegularPolygon", "[[0, 0], 0]"), "mpatches.RegularPolygon: numVertices must be a whole number from 1");
    EXPECT_EQ(made("Patch", "[]"), "axs[0].add_patch: Derived must override");
    EXPECT_EQ(made("Shadow", "[{\"$ref\": \"axs[0]\"}, 1, 1]"), "mpatches.Shadow: patch must be a patch the figure file named");
    EXPECT_EQ(error(R"({"on": "mpath", "call": "Path", "args": [[[0, 0], [1, 1]], [2, 2]], "as": "q"})"),
              "mpath.Path: The first element of 'code' must be equal to 'MOVETO' (1).  Your first code is 2");
    EXPECT_EQ(error(R"({"on": "mpath", "call": "Path", "args": [[[0, 0], [1, 1]], [1, 9]], "as": "q"})").find("mpath.Path: codes must be 0 (STOP)"), 0u);
    EXPECT_EQ(error(R"({"on": "mpath.Path", "call": "hatch", "args": ["/"], "as": "q"})"), "mpath.Path.hatch is not supported yet");
    const std::string circle = R"({"on": "mpatches", "call": "Circle", "args": [[0, 0], 1], "as": "p"}, )";
    EXPECT_EQ(error(circle + R"({"on": "fig", "call": "add_artist", "args": [{"$ref": "p"}]}, {"on": "axs[0]", "call": "add_artist", "args": [{"$ref": "p"}]})"),
              "axs[0].add_artist: p is in an Axes already (not supported yet)");
    EXPECT_EQ(error(circle + R"({"on": "p", "call": "set_transform", "args": [{"$ref": "axs[0].transLimits"}]})").find("p.set_transform: transform must be a transform"), 0u);
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "kwargs": {"label": "a"}}, {"on": "axs[0]", "call": "legend", "as": "l"}, {"on": "axs[0]", "call": "add_artist", "args": [{"$ref": "l"}]})"),
              "a legend that add_artist added is drawn twice unless legend() is called again: not supported yet");
}

// What follows another patch (a shadow, an arrow's ends) still can when its name is taken again or its figure replaced
TEST(PatchCalls, WhatFollowsAPatchKeepsIt) {
    const std::string first = R"({"call": "subplots", "as": ["fig", "ax"]}, {"on": "mpatches", "call": "Circle", "args": [[0.5, 0.5], 0.2], "as": "p"}, )";
    const std::string arrow = R"({"on": "mpatches", "call": "FancyArrowPatch", "args": [[0.5, 0.5], [1, 1]], "kwargs": {"patchA": {"$ref": "p"}}, "as": "a"}, )";
    const std::string shadow = R"({"on": "mpatches", "call": "Shadow", "args": [{"$ref": "p"}, 2, 2], "as": "s"}, )";
    const std::string again = R"({"on": "mpatches", "call": "Circle", "args": [[0, 0], 0.1], "as": "p"}, )";
    const std::string add = R"({"on": "ax", "call": "add_patch", "args": [{"$ref": "a"}]}, {"on": "ax", "call": "add_patch", "args": [{"$ref": "s"}]})";
    EXPECT_EQ(draw(first + arrow + shadow + again + add).error, "");
    const std::string into = R"({"on": "ax", "call": "add_patch", "args": [{"$ref": "p"}]}, )";
    EXPECT_EQ(draw(first + arrow + shadow + into + R"({"call": "subplots", "as": ["fig", "ax"]}, )" + add).error, "");
}

// Axes.stem(*args, linefmt, markerfmt, basefmt, bottom, label, orientation): no other keywords
TEST(StemCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "stem", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("[[1, 2]]", "{}"), "");
    EXPECT_EQ(error(R"([[1, 2], [3, 4], "r-"])", R"({"basefmt": "k:", "bottom": 1, "orientation": "horizontal"})"), "");
    EXPECT_EQ(error("[]", "{}"), "axs[0].stem: stem() takes from 1 to 3 positional arguments but 0 were given");
    EXPECT_EQ(error(R"([[1], [2], "r", "b"])", "{}"), "axs[0].stem: stem() takes from 1 to 3 positional arguments but 4 were given");
    EXPECT_EQ(error("[[1, 2]]", R"({"color": "r"})"), "axs[0].stem: got an unexpected keyword argument 'color'");
    EXPECT_EQ(error("[[1, 2]]", R"({"orientation": "up"})"),
              "axs[0].stem: 'up' is not a valid value for orientation; supported values are 'horizontal', 'vertical'");
    EXPECT_EQ(error("[[]]", "{}"), "axs[0].stem: zero-size array to reduction operation minimum which has no identity");
}

// Axes.boxplot: its own parameters only; property dictionaries and bootstrap are not supported yet
TEST(BoxplotCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "boxplot", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string two = "[[[1, 2, 3, 9], [2, 3, 4]]]";
    EXPECT_EQ(error(two, "{}"), "");
    EXPECT_EQ(error(two, R"({"color": "r"})"), "axs[0].boxplot: got an unexpected keyword argument 'color'");
    EXPECT_EQ(error(two, R"({"positions": [1]})"),
              "axs[0].boxplot: List of boxplot statistics and `positions` values must have same the length");
    EXPECT_EQ(error(two, R"({"tick_labels": ["a"]})"), "axs[0].boxplot: The number of labels (1) must match the number of columns (2).");
    EXPECT_EQ(error(two, R"({"whis": "far"})"), "axs[0].boxplot: whis must be a float or list of percentiles");
    EXPECT_EQ(error(two, R"({"bootstrap": 100})"), "axs[0].boxplot: bootstrap (a random estimate) is not supported");
    EXPECT_EQ(error(two, R"({"orientation": "up"})"),
              "axs[0].boxplot: 'up' is not a valid value for orientation; supported values are 'horizontal', 'vertical'");
    EXPECT_EQ(error(two, R"({"usermedians": [1]})"), "axs[0].boxplot: 'usermedians' and 'x' have different lengths");
    EXPECT_EQ(error(two, R"({"conf_intervals": [[1], null]})"), "axs[0].boxplot: each confidence interval must have two values");
    EXPECT_EQ(error(two, R"({"label": ["a"]})"), "axs[0].boxplot: List of boxplot statistics and `label` values must have same the length");
}

// Axes.violinplot: its own parameters only
TEST(ViolinCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "violinplot", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string two = "[[[1, 2, 3, 9], [2, 3, 4]]]";
    EXPECT_EQ(error(two, "{}"), "");
    EXPECT_EQ(error(two, R"({"color": "r"})"), "axs[0].violinplot: got an unexpected keyword argument 'color'");
    EXPECT_EQ(error(two, R"({"side": "left"})"),
              "axs[0].violinplot: 'left' is not a valid value for side; supported values are 'both', 'low', 'high'");
    EXPECT_EQ(error(two, R"({"bw_method": "wide"})"), "axs[0].violinplot: `bw_method` should be 'scott', 'silverman', a scalar or a callable");
    EXPECT_EQ(error(two, R"({"quantiles": [0.5]})"),
              "axs[0].violinplot: List of violinplot statistics and quantiles values must have the same length");
    EXPECT_EQ(error(two, R"({"positions": [1]})"),
              "axs[0].violinplot: List of violinplot statistics and `positions` values must have the same length");
    EXPECT_EQ(error(two, R"({"points": -1})"), "axs[0].violinplot: Number of samples, -1, must be non-negative.");
}

// The direction and the bounds of the axes, and the calls that autoscale them
TEST(LimitCalls, DirectionBoundsAndAutoscaleReadTheirArguments) {
    const auto error = [](const std::string& method, const std::string& args, const std::string& kwargs = "{}") {
        return draw(kSubplots + R"({"on": "axs[0]", "call": ")" + method + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("invert_xaxis", "[]"), "");
    EXPECT_EQ(error("invert_xaxis", "[1]"), "axs[0].invert_xaxis takes no arguments");
    EXPECT_EQ(error("set_xinverted", "[null]"), "");
    EXPECT_EQ(error("set_yinverted", "[]"), "axs[0].set_yinverted: Axis.set_inverted() missing 1 required positional argument: 'inverted'");
    EXPECT_EQ(error("set_xbound", "[]"), "");
    EXPECT_EQ(error("set_xbound", "[3, 1]"), "");
    EXPECT_EQ(error("set_xbound", "[[1, 2, 3]]"), "axs[0].set_xbound: lower must be a number or two of them");
    EXPECT_EQ(error("set_xbound", R"([{"$float": "nan"}, 1])"), "axs[0].set_xbound: limits cannot be NaN or Inf");
    EXPECT_EQ(error("set_ybound", R"(["a", 1])"), "axs[0].set_ybound: limits must be numbers");
    EXPECT_EQ(error("set_autoscale_on", "[]"), "axs[0].set_autoscale_on: missing 1 required positional argument: 'b'");
    EXPECT_EQ(error("set_autoscalex_on", "[null]"), "");
    EXPECT_EQ(error("autoscale", R"([1, "x", null])"), "");
    EXPECT_EQ(error("autoscale", "[]", R"({"axis": "z"})"), "");
    EXPECT_EQ(error("autoscale", "[]", R"({"axis": 1})"), "axs[0].autoscale: axis must be 'x', 'y' or 'both'");
    EXPECT_EQ(error("autoscale", "[]", R"({"enabled": true})"), "axs[0].autoscale: got an unexpected keyword argument 'enabled'");
    EXPECT_EQ(error("autoscale_view", R"(["a"])"), "axs[0].autoscale_view: tight must be True or False");
    EXPECT_EQ(error("relim", "[true, 1]"), "axs[0].relim: too many positional arguments");
}

// The calls that place an Axes, colour it, order its grid, set its cycle and share its axes
TEST(PlacementCalls, ReadTheirArgumentsAsMatplotlibDoes) {
    const auto error = [](const std::string& method, const std::string& args, const std::string& kwargs = "{}", const std::string& before = "") {
        return draw(kSubplots + before + R"({"on": "axs[0]", "call": ")" + method + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("set_box_aspect", "[]"), "");
    EXPECT_EQ(error("set_box_aspect", "[true]"), "");
    EXPECT_EQ(error("set_box_aspect", R"(["x"])"), "axs[0].set_box_aspect: could not convert 'x' to float");
    EXPECT_NE(error("set_box_aspect", "[-1]").find("'box_aspect' and 'fig_aspect' must be positive"), std::string::npos);
    EXPECT_EQ(error("set_box_aspect", R"([{"$float": "nan"}])"), "axs[0].set_box_aspect: an aspect that is not finite is not supported yet");
    for (const char* bad : {R"("X")", "null", "3", R"({"$tuple": [1, 2, 3]})"})
        EXPECT_EQ(error("set_anchor", std::string("[") + bad + "]"), "axs[0].set_anchor: argument must be among C, SW, S, SE, E, NE, N, NW, W");
    EXPECT_EQ(error("set_anchor", "[[0.1, 0.2]]"), "axs[0].set_anchor: an anchor given by two numbers must be a tuple");
    EXPECT_EQ(error("set_anchor", "[]"), "axs[0].set_anchor: missing 1 required positional argument: 'anchor'");
    for (const char* bad : {"[1, 2, 3]", "3", R"(["a", 0, 1, 1])"})
        EXPECT_EQ(error("set_position", std::string("[") + bad + "]"), "axs[0].set_position: pos must be [left, bottom, width, height]");
    EXPECT_EQ(error("set_position", R"([[0, 0, 1, 1], "neither"])"), "");
    EXPECT_EQ(error("reset_position", "[1]"), "axs[0].reset_position takes no arguments");
    EXPECT_EQ(error("set_subplotspec", "[3]"),
              "axs[0].set_subplotspec: subplotspec must be cells of a grid the figure file named ({\"$ref\": \"gs[0, 0]\"})");
    EXPECT_EQ(error("set_facecolor", R"([{"$tuple": ["red", 2]}])"), "axs[0].set_facecolor: 'alpha' must be between 0 and 1, inclusive");
    EXPECT_NE(error("set_facecolor", "[0.5]"), "");
    EXPECT_EQ(error("set_fc", R"([{"$tuple": ["red", null]}])"), "");
    EXPECT_EQ(error("set_axisbelow", R"(["yes"])"), "");
    EXPECT_EQ(error("set_axisbelow", "[2]"), "axs[0].set_axisbelow: 2 cannot be interpreted as True, False, or \"line\"");

    EXPECT_EQ(error("set_prop_cycle", "[null]"), "");
    EXPECT_EQ(error("set_prop_cycle", "[]"), "axs[0].set_prop_cycle: cycler() must have positional OR keyword arguments");
    EXPECT_EQ(error("set_prop_cycle", "[null]", R"({"color": "r"})"),
              "axs[0].set_prop_cycle: Cannot supply both positional and keyword arguments to this method.");
    EXPECT_EQ(error("set_prop_cycle", R"(["color"])"),
              "axs[0].set_prop_cycle: If only one positional argument given, it must be a Cycler instance.");
    EXPECT_EQ(error("set_prop_cycle", R"(["color", ["r"], 1])"), "axs[0].set_prop_cycle: cycler() takes 0-2 positional arguments but 3 were given");
    EXPECT_EQ(error("set_prop_cycle", "[]", R"({"foo": [1]})"), "axs[0].set_prop_cycle: Unknown artist property: foo");
    EXPECT_EQ(error("set_prop_cycle", "[]", R"({"color": ["r", "g"], "lw": [1]})"),
              "axs[0].set_prop_cycle: Can only add equal length cycles, not 2 and 1");
    EXPECT_EQ(error("set_prop_cycle", "[]", R"({"c": ["r"], "color": ["g"]})"), "axs[0].set_prop_cycle: Can not compose overlapping cycles");
    EXPECT_EQ(error("set_prop_cycle", "[]", R"({"color": []})"), "axs[0].set_prop_cycle: this cycle is not supported yet");

    const std::string shared = R"({"on": "axs[0]", "call": "sharex", "args": [{"$ref": "axs[1]"}]}, )";
    const std::string third = R"({"on": "fig", "call": "add_subplot", "as": "c"}, )";
    EXPECT_EQ(error("sharex", R"([{"$ref": "axs[1]"}])", "{}", shared), "");
    EXPECT_EQ(error("sharex", R"([{"$ref": "c"}])", "{}", shared + third), "axs[0].sharex: x-axis is already shared");
    EXPECT_EQ(error("sharey", R"([{"$ref": "c"}])", "{}", shared + third), "");
    EXPECT_EQ(error("sharex", "[3]"), "axs[0].sharex: 'other' must be an Axes of the figure ({\"$ref\": name})");
    EXPECT_EQ(error("sharex", R"([{"$ref": "axs[1]"}])", "{}", R"({"on": "axs[0]", "call": "sharex", "args": [{"$ref": "axs[0]"}]}, )"),
              "axs[0].sharex: x-axis is already shared");
}

// The setters every artist has, on an Axes
TEST(PlacementCalls, ArtistSettersOnAnAxesReadTheirArguments) {
    const auto error = [](const std::string& method, const std::string& args) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": ")" + method + R"(", "args": )" + args + "}").error;
    };
    EXPECT_EQ(error("set_visible", "[]"), "axs[0].set_visible: missing 1 required positional argument: 'b'");
    EXPECT_EQ(error("set_visible", "[null, 1]"), "axs[0].set_visible: too many positional arguments");
    EXPECT_EQ(error("set_alpha", "[null]"), "");
    EXPECT_EQ(error("set_alpha", "[2]"), "axs[0].set_alpha: alpha (2) is outside 0-1 range");
    EXPECT_EQ(error("set_alpha", R"(["a"])"), "axs[0].set_alpha: alpha must be numeric or None, not <class 'str'>");
    EXPECT_EQ(error("set_alpha", "[[0.1]]"), "axs[0].set_alpha: alpha must be numeric or None, not <class 'list'>");
    EXPECT_EQ(error("set_zorder", R"(["a"])"), "axs[0].set_zorder: level must be a number");
    EXPECT_EQ(error("set_gid", "[3]"), "axs[0].set_gid: gid must be a string or None");
    EXPECT_EQ(error("set_sketch_params", "[]"), "");
    EXPECT_EQ(error("set_clip_box", "[3]"), "axs[0].set_clip_box: clipbox other than None is not supported yet");
    EXPECT_EQ(error("set_rasterized", "[false]"), "");
    EXPECT_EQ(error("set_rasterized", "[true]"), "");
    EXPECT_EQ(error("set_rasterization_zorder", "[null]"), "");
    EXPECT_EQ(error("set_rasterization_zorder", R"(["a"])"), "axs[0].set_rasterization_zorder: z must be a finite number or None");
    EXPECT_EQ(error("xaxis_date", R"(["Europe/Madrid"])"), "axs[0].xaxis_date: a time zone is not supported yet");
}

// clear, cla and remove
TEST(PlacementCalls, ClearAndRemoveSayWhatTheyCannotDo) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string remove = R"({"on": "axs[0]", "call": "remove"})";
    EXPECT_EQ(error(remove), "");
    EXPECT_NE(error(remove + ", " + remove).find("the Axes is not in the figure"), std::string::npos);
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "remove", "args": [1]})"), "axs[0].remove takes no arguments");
    // with every Axes gone the next pyplot call makes one
    EXPECT_EQ(error(remove + R"(, {"on": "axs[1]", "call": "remove"}, {"call": "plot", "args": [[1, 2]]})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "clear", "args": [1]})"), "axs[0].clear takes no arguments");
    EXPECT_EQ(error(R"({"call": "subplot", "kwargs": {"projection": "polar"}, "as": "p"}, {"on": "p", "call": "cla"})"),
              "p.cla: clearing a polar, secondary or colorbar Axes is not supported yet");
}

// The calls of a figure that name or change its labels and Axes
TEST(PlacementCalls, FigureCallsSayWhatTheyCannotDo) {
    const auto error = [](const std::string& method, const std::string& args) {
        return draw(kSubplots + R"({"on": "fig", "call": ")" + method + R"(", "args": )" + args + "}").error;
    };
    EXPECT_EQ(error("supxlabel", "[3]"), "fig.supxlabel: the label must be a string");
    EXPECT_EQ(error("align_labels", "[3]"), "fig.align_labels: axs must be Axes of the figure ({\"$ref\": name}) or a list of them");
    EXPECT_EQ(error("align_titles", R"([{"$ref": "axs"}])"), "");
    EXPECT_EQ(error("align_xlabels", "[null, 1]"), "fig.align_xlabels: takes one argument, axs");
    EXPECT_EQ(error("delaxes", "[]"), "fig.delaxes: give one Axes of the figure ({\"$ref\": name})");
    EXPECT_EQ(error("autofmt_xdate", R"([0.2, 30, "right", "all"])"),
              "fig.autofmt_xdate: 'all' is not a valid value for which; supported values are 'major', 'minor', 'both'");
    EXPECT_EQ(error("autofmt_xdate", R"([null, 30, "right", "both"])"), "");
    EXPECT_EQ(error("clear", "[1]"), "fig.clear takes no arguments");
}

// The setters of a figure's own properties
TEST(PlacementCalls, FigurePropertiesSayWhatTheyCannotTake) {
    const auto error = [](const std::string& method, const std::string& rest) {
        return draw(kSubplots + R"({"on": "fig", "call": ")" + method + "\", " + rest + "}").error;
    };
    EXPECT_EQ(error("set_size_inches", R"("args": [-3, 2])"), "fig.set_size_inches: the size must be finite and not negative");
    EXPECT_EQ(error("set_size_inches", R"("args": [3])"), "fig.set_size_inches: give the width and the height, or a pair of them");
    EXPECT_EQ(error("set_size_inches", R"("args": [3, 2], "kwargs": {"forward": false})"), "");
    EXPECT_EQ(error("set_figwidth", R"("args": ["a"])"), "fig.set_figwidth: val must be a finite number");
    EXPECT_EQ(error("set_dpi", R"("args": [0])"), "fig.set_dpi: dpi must be positive");
    EXPECT_EQ(error("set_frameon", R"("args": ["no"])"), "fig.set_frameon: b must be True or False");
    EXPECT_EQ(error("set_tight_layout", R"("args": ["a"])"), "fig.set_tight_layout: tight must be True, False, None or a dict");
    EXPECT_EQ(error("set", R"("kwargs": {"canvas": 1})"), "fig.set: the figure property canvas is not supported yet");
    EXPECT_EQ(error("set", R"("kwargs": {"figwidth": 3, "facecolor": "r"})"), "");
}

// savefig says how the figure is saved, and ends the file
TEST(PlacementCalls, SavefigSaysWhatItCannotDo) {
    const auto error = [](const std::string& rest) { return draw(kSubplots + R"({"on": "fig", "call": "savefig", )" + rest).error; };
    EXPECT_EQ(error(R"("args": ["a.png"]})"), "");
    EXPECT_EQ(error(R"("args": []})"), "fig.savefig: give the name of a file, then keywords");
    EXPECT_EQ(error(R"("args": ["a.png"], "kwargs": {"dpi": 0}})"), "fig.savefig: dpi must be positive, 'figure' or None");
    EXPECT_EQ(error(R"("args": ["a.png"], "kwargs": {"bbox_inches": "standard"}})"),
              "fig.savefig: bbox_inches must be 'tight' or None (a Bbox is not supported yet)");
    EXPECT_EQ(error(R"("args": ["a.png"], "kwargs": {"metadata": null}})"), "fig.savefig: the keyword metadata is not supported yet");
    EXPECT_EQ(error(R"("args": ["a.png"]}, {"call": "plot", "args": [[1, 2]]})"),
              "a call after savefig is not supported yet: savefig must be the last one");
}

// The pyplot helpers of the current Axes and figure
TEST(PlacementCalls, PyplotHelpersSayWhatTheyCannotTake) {
    const auto error = [](const std::string& method, const std::string& args) {
        return draw(kSubplots + R"({"call": ")" + method + R"(", "args": )" + args + "}").error;
    };
    EXPECT_EQ(error("box", "[1]"), "plt.box: on must be True, False or None");
    EXPECT_EQ(error("rgrids", "[[1]]"), "plt.rgrids: rgrids only defined for polar Axes");
    EXPECT_EQ(error("subplot2grid", "[3, [0, 0]]"), "plt.subplot2grid: shape must be a pair of whole numbers");
    EXPECT_EQ(error("subplot2grid", "[[2, 2], [0, 2]]"), "plt.subplot2grid: loc must be a cell of the grid, counted from 0");
    EXPECT_EQ(error("subplot2grid", "[[2, 2], [0, 1], 0]"), "plt.subplot2grid: rowspan must be a positive whole number");
}

// The calls on pyplot's current image
TEST(PlacementCalls, CurrentImageCallsSayWhatTheyCannotTake) {
    const auto error = [](const std::string& before, const std::string& call) { return draw(kSubplots + before + call).error; };
    const std::string image = R"({"call": "imshow", "args": [[[1, 2], [3, 4]]], "as": ["im"]}, )";
    EXPECT_EQ(error("", R"({"call": "clim", "args": [0, 1]})"), "plt.clim: You must first define an image, e.g., with imshow");
    EXPECT_EQ(error("", R"({"call": "gci", "as": ["im"]})"), "plt.gci: there is no current image to name");
    EXPECT_EQ(error("", R"({"call": "gci"})"), "");
    EXPECT_EQ(error("", R"({"call": "viridis", "args": [1]})"), "plt.viridis takes no arguments");
    EXPECT_EQ(error("", R"({"call": "set_cmap", "args": ["virids"]})"), "plt.set_cmap: 'virids' is not a valid value for name");
    EXPECT_EQ(error("", R"({"call": "set_cmap", "args": [null]})"), "");
    EXPECT_EQ(error(image, R"({"call": "clim", "args": ["low"]})"), "plt.clim: vmin must be a finite number");
    EXPECT_EQ(error(image, R"({"call": "clim", "kwargs": {"min": 1}})"), "plt.clim: unsupported keyword min");
    EXPECT_EQ(error(image, R"({"call": "sci", "args": [1]})"),
              "plt.sci: im must be an image or a collection the figure file named ({\"$ref\": name})");
    EXPECT_EQ(error(image, R"({"call": "sca", "args": [{"$ref": "axs[0]"}]}, {"call": "sci", "args": [{"$ref": "im"}]})"),
              "plt.sci: Argument must be an image or collection in this Axes");
}

// plt.imread takes a PNG file that is in the figure file
TEST(PlacementCalls, ImreadSaysWhatItCannotRead) {
    const auto error = [](const std::string& args) { return draw(kSubplots + R"({"call": "imread", "args": [)" + args + R"(], "as": ["a"]})").error; };
    EXPECT_EQ(error(R"("photo.png")"), "plt.imread: fname must be the file itself ({\"$bytes\": base64}): reading files by name is not supported");
    EXPECT_EQ(error(R"({"$bytes": "AAAA"})"), "plt.imread: not a PNG file (bad signature)");
    EXPECT_EQ(error(R"({"$bytes": "AAAA"}, "jpg")"), "plt.imread: formats other than 'png' are not supported yet");
    // base64 that is none: refused when the figure file is read
    std::string why;
    EXPECT_FALSE(calculate_plot::model::parseFigure(R"({"version": 1, "calls": [{"call": "imread", "args": [{"$bytes": "A"}]}]})", &why).has_value());
    EXPECT_NE(why.find("must be base64 text, and nothing else"), std::string::npos) << why;
}

// A property cycle as a value: what it must hold, and rcParams["axes.prop_cycle"]
TEST(PlacementCalls, ACyclerIsAValueOfTheFigureFile) {
    const auto cycle = [](const std::string& value) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "set_prop_cycle", "args": [{"$cycler": )" + value + "}]}").error;
    };
    EXPECT_EQ(cycle(R"({"color": ["r", "g"], "lw": [1, 2]})"), "");
    for (const char* bad : {"{}", "3", R"({"color": "rg"})", R"({"color": []})", R"({"color": ["r"], "lw": [1, 2]})"}) {
        std::string error;
        const std::string file = std::string(R"({"version": 1, "calls": [{"call": "plot", "args": [{"$cycler": )") + bad + "}]}]}";
        EXPECT_FALSE(calculate_plot::model::parseFigure(file, &error)) << bad;
        EXPECT_EQ(error, "plot: {\"$cycler\": ...} must be {property: [values], ...}, the lists of one length, and nothing else") << bad;
    }
}

// The calls that format, label and place the ticks
TEST(TickCalls, FormatsLabelsAndMinorTicksReadTheirArguments) {
    const auto error = [](const std::string& method, const std::string& args, const std::string& kwargs = "{}", const std::string& before = "") {
        return draw(kSubplots + before + R"({"on": "axs[0]", "call": ")" + method + R"(", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string log = R"({"on": "axs[0]", "call": "set_xscale", "args": ["log"]}, )";
    const std::string fixed = R"({"on": "axs[0]", "call": "set_xticks", "args": [[0, 1]]}, )";
    EXPECT_EQ(error("ticklabel_format", "[]"), "");
    EXPECT_EQ(error("ticklabel_format", R"(["x"])"), "axs[0].ticklabel_format: takes its parameters as keywords");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"style": "x"})"),
              "axs[0].ticklabel_format: 'x' is not a valid value for style. Supported values are 'sci', 'scientific', 'plain', '', None");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"style": true})"),
              "axs[0].ticklabel_format: True is not a valid value for style. Supported values are 'sci', 'scientific', 'plain', '', None");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"axis": "z"})"),
              "axs[0].ticklabel_format: 'z' is not a valid value for axis. Supported values are 'x', 'y', 'both'");
    for (const char* bad : {"[1]", "3", R"(["a", 1])", "[0.5, 2.5]"})
        EXPECT_EQ(error("ticklabel_format", "[]", std::string(R"({"scilimits": )") + bad + "}"),
                  "axs[0].ticklabel_format: scilimits must be a sequence of 2 integers");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"useOffset": "a"})"), "axs[0].ticklabel_format: useOffset must be True, False or a finite number");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"useLocale": true, "useMathText": 1, "useOffset": 0})"), "");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"foo": 1})"), "axs[0].ticklabel_format: got an unexpected keyword argument 'foo'");
    EXPECT_EQ(error("ticklabel_format", "[]", R"({"style": "plain"})", log), "axs[0].ticklabel_format: This method only works with the ScalarFormatter");
    EXPECT_EQ(error("ticklabel_format", "[]", "{}", log), "");
    EXPECT_EQ(error("minorticks_on", "[1]"), "axs[0].minorticks_on takes no arguments");
    EXPECT_EQ(error("set_xticklabels", "[]"), "axs[0].set_xticklabels: Axis.set_ticklabels() missing 1 required positional argument: 'labels'");
    EXPECT_EQ(error("set_xticklabels", "[3]"), "axs[0].set_xticklabels: labels must be a list");
    EXPECT_EQ(error("set_xticklabels", R"([["a"]])", "{}", fixed),
              "axs[0].set_xticklabels: The number of FixedLocator locations (2), usually from a call to set_ticks, does not match the number of labels (1).");
    EXPECT_EQ(error("set_xticklabels", "[[]]", "{}", fixed), "");
    EXPECT_EQ(error("set_xticklabels", R"([["a"]])", R"({"minor": 1})"), "axs[0].set_xticklabels: minor must be True or False");
    EXPECT_EQ(error("set_xticklabels", R"([["a"]])", R"({"fontdict": 1})"), "axs[0].set_xticklabels: fontdict must be a dict");
    EXPECT_NE(error("set_xticklabels", R"([["a"]])", R"({"bogus": 1})"), "");
    EXPECT_EQ(error("label_outer", "[true, 1]"), "axs[0].label_outer: too many positional arguments");
    const auto plt = [](const std::string& rest) { return draw(kSubplots + R"({"call": )" + rest + "}").error; };
    EXPECT_EQ(plt(R"("xticks", "kwargs": {"labels": ["a"]})"), "plt.xticks(): Parameter 'labels' can't be set without setting 'ticks'");
    EXPECT_EQ(plt(R"("yticks", "args": [[1], ["a"], 3])"), "plt.yticks() takes from 0 to 2 positional arguments but 3 were given");
    EXPECT_NE(plt(R"("xticks", "args": [[0, 1]], "kwargs": {"bogus": 2})"), "");
    EXPECT_EQ(plt(R"("tick_params", "args": ["z"])"), "plt.tick_params: axis must be 'x', 'y' or 'both'");
}

// Axes.set_xticks / set_yticks (Axis.set_ticks) and set_frame_on
TEST(TickCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& call) { return draw(kSubplots + call).error; };
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_xticks", "args": [[1, 2], ["a", "b"]]})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_xticks", "args": [[1, 2], ["a"]]})"),
              "axs[0].set_xticks: The number of FixedLocator locations (2), usually from a call to set_ticks, does not match the "
              "number of labels (1).");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yticks", "args": [[1, 2]], "kwargs": {"fontsize": 8}})"),
              "axs[0].set_yticks: Incorrect use of keyword argument 'fontsize'. Keyword arguments other than 'minor' modify the text "
              "labels and can only be used if 'labels' are passed as well.");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yticks", "args": [[1, 2]], "kwargs": {"minor": true}})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yticks", "args": [[1, 2], ["a"]], "kwargs": {"minor": true}})"),
              "axs[0].set_yticks: The number of FixedLocator locations (2), usually from a call to set_ticks, does not match the "
              "number of labels (1).");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yticks", "args": [[1, 2], ["a", "b"]], "kwargs": {"foo": 1}})"), "axs[0].set_yticks: unsupported keyword foo");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yticks", "args": [[1, 2], ["a", "b"]], "kwargs": {"ha": "middle"}})"), "axs[0].set_yticks: ha is not an alignment: middle");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yticks", "args": [[1, 2], [["a"], "b"]]})"),
              "axs[0].set_yticks: labels must be strings, numbers, True, False or None (others are not supported yet)");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_yscale", "args": ["symlog"]}, {"on": "axs[0]", "call": "set_yticks", "args": [[1, 2]], "kwargs": {"minor": true}})"), "");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "set_frame_on", "args": [0]})"), "");
}

// Axes.bxp and Axes.violin: statistics given as dictionaries
TEST(BoxplotCalls, BxpReadsItsStatistics) {
    const auto error = [](const std::string& stats, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "bxp", "args": [)" + stats + R"(], "kwargs": )" + kwargs + "}").error;
    };
    const std::string one = R"([{"$dict": {"med": 2, "q1": 1, "q3": 3, "whislo": 0, "whishi": 4}}])";
    EXPECT_EQ(error(one, R"({"showfliers": false})"), "");
    EXPECT_EQ(error(one, R"({"showfliers": false, "showcaps": null, "vert": false})"), "");
    EXPECT_EQ(error(one, "{}"), "axs[0].bxp: the statistics have no 'fliers'");
    EXPECT_EQ(error(one, R"({"showfliers": false, "showmeans": true})"), "axs[0].bxp: the statistics have no 'mean'");
    EXPECT_EQ(error(one, R"({"showfliers": false, "shownotches": true})"), "axs[0].bxp: the statistics have no 'cilo'");
    EXPECT_EQ(error(R"([{"$dict": {"med": 2}}])", "{}"), "axs[0].bxp: the statistics have no 'q1'");
    EXPECT_EQ(error("[1]", "{}"), R"(axs[0].bxp: bxpstats must be a list of dicts ({"$dict": {...}}))");
    EXPECT_EQ(error(one, R"({"showfliers": false, "positions": [1, 2]})"),
              "axs[0].bxp: List of boxplot statistics and `positions` values must have same the length");
    EXPECT_EQ(error("[]", "{}"), "axs[0].bxp: zero-size array to reduction operation maximum which has no identity");
    EXPECT_EQ(error("[]", R"({"widths": 1})"), "axs[0].bxp: min() iterable argument is empty");
    EXPECT_EQ(error(one, R"({"showfliers": false, "boxprops": {"$dict": {"lw": 1, "linewidth": 2}}})"),
              "axs[0].bxp: Got both 'lw' and 'linewidth', which are aliases of one another");
    EXPECT_EQ(error(one, R"({"boxprops": 3})"), R"(axs[0].bxp: boxprops must be a dict ({"$dict": {...}}) or None)");
    EXPECT_EQ(error(one, R"({"color": "r"})"), "axs[0].bxp: got an unexpected keyword argument 'color'");
}

TEST(ViolinCalls, ViolinReadsItsStatistics) {
    const auto error = [](const std::string& stats, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "violin", "args": [)" + stats + R"(], "kwargs": )" + kwargs + "}").error;
    };
    const std::string one = R"([{"$dict": {"coords": [0, 1], "vals": [1, 2], "mean": 1, "median": 1, "min": 0, "max": 1}}])";
    EXPECT_EQ(error(one, "{}"), "");
    EXPECT_EQ(error("[]", "{}"), "");
    EXPECT_EQ(error(R"([{"$dict": {"coords": [1], "vals": [1]}}])", "{}"), "axs[0].violin: the statistics have no 'mean'");
    EXPECT_EQ(error(one, R"({"positions": [1, 2]})"),
              "axs[0].violin: List of violinplot statistics and `positions` values must have the same length");
    EXPECT_EQ(error(one, R"({"side": "left"})"),
              "axs[0].violin: 'left' is not a valid value for side; supported values are 'both', 'low', 'high'");
    EXPECT_EQ(error(one, R"({"points": 5})"), "axs[0].violin: got an unexpected keyword argument 'points'");
}

TEST(BarCalls, GroupedBarReadsItsHeights) {
    const auto error = [](const std::string& heights, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "grouped_bar", "args": [)" + heights + R"(], "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("[[1, 2], [3, 4]]", "{}"), "");
    EXPECT_EQ(error("[[1, 2], [1]]", "{}"),
              "axs[0].grouped_bar: 'heights' contains datasets with different number of elements. dataset 0 has 2 elements but dataset 1 has 1 elements.");
    EXPECT_EQ(error(R"({"$dict": {"a": [1]}})", R"({"labels": ["b"]})"), "axs[0].grouped_bar: 'labels' cannot be used if 'heights' is a mapping");
    EXPECT_EQ(error("[[1, 2, 3]]", R"({"positions": [0, 1, 3]})"), "axs[0].grouped_bar: 'positions' must be equidistant");
    EXPECT_EQ(error("[[1]]", R"({"orientation": "up"})"),
              "axs[0].grouped_bar: 'up' is not a valid value for orientation; supported values are 'vertical', 'horizontal'");
    EXPECT_EQ(error("[[1]]", R"({"width": 2})"), "axs[0].grouped_bar: got multiple values for keyword argument 'width'");
    EXPECT_EQ(error("[[1]]", R"({"hatch": []})"), "axs[0].grouped_bar: hatch must not be an empty sequence");
    EXPECT_EQ(error("[[1], [2]]", R"({"labels": ["a"]})"), "axs[0].grouped_bar: the number of labels (1) must match the number of data sets (2)");
    EXPECT_EQ(error("[1, 2]", "{}"), "axs[0].grouped_bar: heights must be lists of numbers, one per data set");
    EXPECT_EQ(error("[[1, 2]]", R"({"tick_labels": ["a"]})"),
              "axs[0].set_xticks: The number of FixedLocator locations (2), usually from a call to set_ticks, does not match the number of labels (1).");
}

TEST(PieCalls, PieLabelReadsItsLabels) {
    const auto error = [](const std::string& labels, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "pie", "args": [[1, 2]], "as": ["p"]}, {"on": "axs[1]", "call": "pie_label", "args": [{"$ref": "p"}, )" +
                    labels + R"(], "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error(R"("{absval} {frac:.0%}")", "{}"), "");
    EXPECT_EQ(error("[1, null]", R"({"rotate": true})"), "");
    EXPECT_EQ(error(R"(["a"])", "{}"), "axs[1].pie_label: The number of labels (1) must match the number of wedges (2)");
    EXPECT_NE(error(R"("{x}")", "{}"), "");
    EXPECT_EQ(error(R"("a")", R"({"alignment": "in"})"),
              "axs[1].pie_label: 'in' is not a valid value for alignment; supported values are 'center', 'outer', 'auto'");
    EXPECT_EQ(error(R"("a")", R"({"textprops": {"$dict": {"ha": "left", "horizontalalignment": "right"}}})"),
              "axs[1].pie_label: Got both 'ha' and 'horizontalalignment', which are aliases of one another");
}

TEST(HistCalls, Hist2dReadsItsBins) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "hist2d", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string two = "[[1, 2], [1, 2]]";
    EXPECT_EQ(error(two, "{}"), "");
    EXPECT_EQ(error(two, R"({"bins": [2, [0, 1, 3]], "range": [[0, 3], null]})"), "");
    EXPECT_EQ(error("[[1, 2], [1]]", "{}"), "axs[0].hist2d: x and y must have the same length.");
    EXPECT_EQ(error(two, R"({"bins": [3]})"), "axs[0].hist2d: The dimension of bins must be equal to the dimension of the sample x.");
    EXPECT_EQ(error(two, R"({"bins": 0})"), "axs[0].hist2d: `bins[0]` must be positive, when an integer");
    EXPECT_EQ(error(two, R"({"bins": 2.5})"), "axs[0].hist2d: bins must be an integer, a list of edges, or two of them");
    EXPECT_EQ(error(two, R"({"bins": 3000})"), "axs[0].hist2d: more than 4000000 bins are not supported");
    EXPECT_EQ(error(two, R"({"range": [[0, 1]]})"), "axs[0].hist2d: range argument must have one entry per dimension");
}

// Axes.pie: its own parameters only
TEST(PieCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "pie", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error("[[1, 2, 3]]", "{}"), "");
    EXPECT_EQ(error("[[1, -2]]", "{}"), "axs[0].pie: Wedge sizes 'x' must be non negative values");
    EXPECT_EQ(error("[[0, 0]]", "{}"), "axs[0].pie: All wedge sizes are zero");
    EXPECT_EQ(error("[[1, 2]]", R"({"normalize": false})"), "axs[0].pie: Cannot plot an unnormalized pie with sum(x) > 1");
    EXPECT_EQ(error("[[1, 2]]", R"({"labels": ["a"]})"), "axs[0].pie: 'labels' must be of length 'x', not 1");
    EXPECT_EQ(error("[[1, 2]]", R"({"radius": 0})"), "axs[0].pie: 'radius' must be a positive number, not 0.0");
    EXPECT_EQ(error("[[1, 2]]", R"({"color": "r"})"), "axs[0].pie: got an unexpected keyword argument 'color'");
}

TEST(HistCalls, ArgumentsAreReadAsMatplotlibReadsThem) {
    const auto error = [](const std::string& args, const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "hist", "args": )" + args + R"(, "kwargs": )" + kwargs + "}").error;
    };
    const std::string one = "[[1, 2, 2, 3]]", two = "[[[1, 2], [3, 4, 5]]]";
    EXPECT_EQ(error(one, "{}"), "");
    EXPECT_EQ(error("[2.5]", "{}"), "");  // (a number is one value)
    EXPECT_EQ(error(two, R"({"bins": [0, 2, 6], "stacked": true, "density": true, "cumulative": -1})"), "");
    EXPECT_EQ(error(one, R"({"histtype": "step"})"), "");
    EXPECT_EQ(error(two, R"({"histtype": "stepfilled", "stacked": true, "bins": 2, "bottom": [1, 2]})"), "");
    EXPECT_EQ(error(one, R"({"histtype": "step", "bins": 3, "bottom": [1, 2]})"),
              "axs[0].hist: bottom cannot be broadcast to the bins");
    EXPECT_EQ(error(one, R"({"histtype": "steps"})"),
              "axs[0].hist: 'steps' is not a valid value for histtype; supported values are 'bar', 'barstacked', 'step', 'stepfilled'");
    EXPECT_EQ(error(one, R"({"histtype": null})").find("axs[0].hist: that is not a valid value for histtype"), 0u);
    EXPECT_EQ(error(one, R"({"bins": "auto"})"), "");
    EXPECT_EQ(error(two, R"({"bins": "stone"})"), "");
    EXPECT_EQ(error(one, R"({"bins": "bogus"})"), "axs[0].hist: 'bogus' is not a valid estimator for `bins`");
    EXPECT_EQ(error(one, R"({"bins": "fd", "weights": [1, 1, 1, 1]})"),
              "axs[0].hist: Automated estimation of the number of bins is not supported for weighted data");
    EXPECT_EQ(error(one, R"({"bins": 2.5})"), "axs[0].hist: `bins` must be an integer, a string, or an array");
    EXPECT_EQ(error(one, R"({"bins": 0})"), "axs[0].hist: `bins` must be positive, when an integer");
    EXPECT_EQ(error(one, R"({"bins": [3, 1]})"), "axs[0].hist: `bins` must increase monotonically, when an array");
    EXPECT_EQ(error(one, R"({"range": [3, 1]})"), "axs[0].hist: max must be larger than min in range parameter.");
    EXPECT_EQ(error("[[1, {\"$float\": \"inf\"}]]", "{}"), "axs[0].hist: supplied range of [1.0, inf] is not finite");
    EXPECT_EQ(error(one, R"({"weights": [1, 2]})"), "axs[0].hist: weights should have the same shape as x");
    EXPECT_EQ(error(two, R"({"color": ["r", "g", "b"]})"),
              "axs[0].hist: The 'color' keyword argument must have one color per dataset, but 2 datasets and 3 colors were provided");
    EXPECT_EQ(error(two, R"({"hatch": []})"), "axs[0].hist: hatch must not be an empty sequence");
    EXPECT_EQ(error(one, R"({"linestyle": [0, [1, 1]]})"), "axs[0].hist: linestyle given as dashes is not supported yet");
    EXPECT_EQ(error(one, R"({"capstyle": "round"})"), "");
    EXPECT_EQ(error(one, R"({"capstyle": "square"})"), "axs[0].hist: 'square' is not a valid value for capstyle");
    EXPECT_EQ(error(one, R"({"xy": [0, 1]})"), "axs[0].hist: unsupported keyword xy");
    EXPECT_EQ(error(one, R"({"ec": "k", "edgecolor": "r"})").find("axs[0].hist:"), 0u);
}

// markevery is kept as given; what matplotlib raises when the line is drawn stops the drawing with its message.
TEST(ArgumentForms, MarkeveryRaisesWhatMatplotlibRaisesWhenTheLineIsDrawn) {
    const auto plot = [](const std::string& every) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[1, 2, 3], "o"], "kwargs": {"markevery": )" + every + "}}").error;
    };
    EXPECT_EQ(plot("null"), "");
    EXPECT_EQ(plot(R"({"$tuple": [true, 2]})"), "");
    EXPECT_EQ(plot("false"), "slice step cannot be zero");
    EXPECT_EQ(plot("0"), "slice step cannot be zero");
    EXPECT_EQ(plot(R"({"$tuple": [1, 2, 3]})"), "`markevery` is a tuple but its len is not 2; markevery=(1, 2, 3)");
    EXPECT_EQ(plot(R"({"$tuple": [0.5, 2]})"),
              "`markevery` is a tuple with len 2 and second element is an int, but the first element is not an int; markevery=(0.5, 2)");
    EXPECT_EQ(plot(R"({"$tuple": ["a", 0.5]})"),
              "`markevery` is a tuple with len 2 and second element is a float, but the first element is not a float or an int; markevery=('a', 0.5)");
    EXPECT_EQ(plot(R"({"$tuple": [1, -0.1]})"), "'markevery' step must be positive, but got -0.1");
    EXPECT_EQ(plot(R"({"$tuple": [1, 0.0]})"), "'markevery' step must be positive, but got 0.0");
    EXPECT_EQ(plot("[0, 5]"), "markevery=[0, 5] is iterable but not a valid numpy fancy index");
    EXPECT_EQ(plot("[true, false]"), "markevery=[True, False] is iterable but not a valid numpy fancy index");
    EXPECT_EQ(plot("[0.5]"), "markevery=[0.5] is iterable but not a valid numpy fancy index");
    EXPECT_EQ(plot(R"({"$tuple": [1, "b"]})"), "markevery=(1, 'b') is a tuple with len 2, but its second element is not an int or a float");
    EXPECT_EQ(plot(R"("x")"), "markevery='x' is iterable but not a valid numpy fancy index");
}

// An annotation's arrow styles are checked when it is made, as matplotlib checks them; what the arrow
// cannot be drawn with is raised when it is drawn.
TEST(AnnotateCalls, ArrowStylesAreCheckedAsMatplotlibChecksThem) {
    const auto annotate = [](const std::string& props) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "annotate", "args": ["t", [0.5, 0.5], [0.1, 0.1]], "kwargs": {"arrowprops": {"$dict": )" +
                    props + "}}}")
            .error;
    };
    EXPECT_EQ(annotate(R"({"arrowstyle": "->"})"), "");
    EXPECT_EQ(annotate(R"({"arrowstyle": "foo"})"), "axs[0].annotate: Unknown style: 'foo'");
    EXPECT_EQ(annotate(R"({"arrowstyle": "->,bogus"})"), "axs[0].annotate: Incorrect style argument: '->,bogus'");
    EXPECT_EQ(annotate(R"({"arrowstyle": "->,head_length=x"})"), "axs[0].annotate: Incorrect style argument: '->,head_length=x'");
    EXPECT_EQ(annotate(R"({"arrowstyle": "->,foo=1"})"),
              "axs[0].annotate: ArrowStyle._Curve.__init__() got an unexpected keyword argument 'foo'");
    EXPECT_EQ(annotate(R"({"arrowstyle": "-,head_length=1"})"),
              "axs[0].annotate: ArrowStyle.Curve.__init__() got an unexpected keyword argument 'head_length'");
    EXPECT_EQ(annotate(R"({"arrowstyle": "->", "connectionstyle": "arc3,rad=1,x=2"})"),
              "axs[0].annotate: ConnectionStyle.Arc3.__init__() got an unexpected keyword argument 'x'");
    EXPECT_EQ(annotate(R"({"arrowstyle": "->", "connectionstyle": "angle3,angleA=0,angleB=180"})"),
              "Given lines do not intersect. Please verify that the angles are not equal or differ by 180 degrees.");
    EXPECT_EQ(annotate(R"({"arrowstyle": "simple", "connectionstyle": "angle"})"), "'path' is not a valid quadratic Bezier curve");
    EXPECT_NE(annotate(R"({"relpos": {"$tuple": [0, 0]}})"), "");
    EXPECT_NE(annotate(R"({"arrowstyle": "->", "shrink": 0.1})"), "");
    EXPECT_NE(annotate(R"({"patchA": "box"})"), "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "annotate", "args": ["t", [0.5, 0.5]], "kwargs": {"arrowprops": [1]}})").error,
              "axs[0].annotate: arrowprops must be a dict ({\"$dict\": {...}}) or None");
}

// Dates ({"$datetime": ...}) are taken where matplotlib's units reach the data of the calls ported
// with them; anywhere else they are refused, as are lists that mix dates with numbers.
class DateRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(DateRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

// legend's and pie's shadow as a dict, legend's mode
TEST(LegendCalls, ShadowDictAndMode) {
    const auto error = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 1]], "kwargs": {"label": "a"}}, {"on": "axs[0]", "call": "legend", "kwargs": )" +
                    kwargs + "}").error;
    };
    EXPECT_EQ(error(R"({"mode": "expand", "handleheight": 2})"), "");
    EXPECT_EQ(error(R"({"mode": "other"})"), "");  // (as None)
    EXPECT_EQ(error(R"({"handleheight": "2"})"), "axs[0].legend: handleheight must be a number");
    EXPECT_EQ(error(R"({"shadow": {"$dict": {"ox": 1, "color": "r"}}})"), "");
    EXPECT_EQ(error(R"({"shadow": {"$dict": {"ox": "1"}}})"), "axs[0].legend: ox must be a finite number");
    EXPECT_EQ(error(R"({"shadow": {"$dict": {"shade": 2}}})"), "axs[0].legend: shade must be between 0 and 1.");
    EXPECT_NE(error(R"({"shadow": {"$dict": {"nothing": 2}}})"), "");
    EXPECT_NE(draw(kSubplots + R"({"on": "axs[0]", "call": "pie", "args": [[1, 2]], "kwargs": {"shadow": {"$dict": {"shade": -1}}}})").error, "");
}

// plt.figure(num): the figure's own number or name is the current figure again
TEST(PyplotCalls, FigureNumbersAndNames) {
    EXPECT_EQ(draw(R"({"call": "figure", "args": [2]}, {"call": "figure", "kwargs": {"num": 2}}, {"call": "plot", "args": [[1, 2]]})").error, "");
    EXPECT_EQ(draw(R"({"call": "figure"}, {"call": "figure", "args": [1]}, {"call": "plot", "args": [[1, 2]]})").error, "");
    // (subplots' figure and the one plt.plot makes have numbers too)
    const auto kept = draw(R"({"call": "subplots", "as": ["f", "ax"]}, {"call": "figure", "args": [1]}, {"on": "ax", "call": "plot", "args": [[1, 2]]})");
    EXPECT_EQ(kept.error, "");
    EXPECT_EQ(kept.trace, draw(R"({"call": "plot", "args": [[1, 2]]}, {"call": "figure", "args": [1]})").trace);
    EXPECT_EQ(draw(R"({"call": "figure", "args": ["a"]}, {"call": "figure", "args": ["b"]}, {"call": "figure", "args": ["a"]})").error,
              "plt.figure: going back to an earlier figure is not supported yet");
    EXPECT_EQ(draw(R"({"call": "figure", "args": [1]}, {"call": "figure", "args": [1], "kwargs": {"clear": true}})").error, "plt.figure: clear=True is not supported yet");
    EXPECT_EQ(draw(R"({"call": "figure", "args": [[1]]})").error, "plt.figure: num must be a number or a text");
    EXPECT_EQ(draw(R"({"call": "figure", "args": [1, null, null, 4]})").error, "plt.figure: figure() takes from 0 to 3 positional arguments but 4 were given");
    EXPECT_EQ(draw(R"({"call": "twinx", "args": [3]})").error, "plt.twinx: ax must be an Axes that a call gave");
}

// errorbar's limits and errorevery
TEST(ErrorbarCalls, LimitsAndEvery) {
    const auto error = [](const std::string& kwargs) {
        return draw(kSubplots + R"({"on": "axs[0]", "call": "errorbar", "args": [[1, 2, 3], [4, 5, 6], 1], "kwargs": )" + kwargs + "}").error;
    };
    EXPECT_EQ(error(R"({"uplims": [true, false, true]})"), "");
    EXPECT_EQ(error(R"({"uplims": [1], "lolims": 0})"), "");
    EXPECT_EQ(error(R"({"uplims": [true, false]})"), "axs[0].errorbar: uplims must be True, False or one of them for each point");
    EXPECT_EQ(error(R"({"errorevery": {"$tuple": [-2, 1]}})"), "");
    EXPECT_EQ(error(R"({"errorevery": {"$tuple": [2, -1]}})"), "");
    EXPECT_EQ(error(R"({"errorevery": [0, -1]})"), "");
    EXPECT_EQ(error(R"({"errorevery": 0})"), "axs[0].errorbar: slice step cannot be zero");
    EXPECT_EQ(error(R"({"errorevery": {"$tuple": [1, 2, 3]}})"), "axs[0].errorbar: errorevery is a not a tuple of two integers");
    const std::string index = "axs[0].errorbar: errorevery is iterable but not a valid NumPy fancy index to match 'xerr'/'yerr'";
    EXPECT_EQ(error(R"({"errorevery": [true, false]})"), index);
    EXPECT_EQ(error(R"({"errorevery": [0, 3]})"), index);
    EXPECT_EQ(error(R"({"errorevery": [0.5]})"), index);
    EXPECT_EQ(error(R"({"errorevery": "2"})"), "axs[0].errorbar: errorevery is not a recognized value");
    EXPECT_NE(error(R"({"elinestyle": "wavy"})"), "");
}

// data=: names in place of the data
TEST(DataKeyword, WhatItRefuses) {
    const auto with = [](const std::string& method, const std::string& args, const std::string& data) {
        return draw(R"({"call": ")" + method + R"(", "args": )" + args + R"(, "kwargs": {"data": )" + data + "}}").error;
    };
    const std::string t = R"({"$dict": {"a": [1, 2], "b": [3, 4], "r": [5, 6]}})";
    EXPECT_EQ(with("plot", R"(["a", "b"])", t), "");
    EXPECT_EQ(with("plot", R"(["a", "r"])", t), "");  // (a column before a format)
    EXPECT_EQ(with("plot", R"([[1, 2], [3, 4], "r"])", "null"), "");
    EXPECT_EQ(with("scatter", R"([[1, 2], [3, 4]])", "[1]"), "");  // (nothing in it can be named)
    EXPECT_EQ(with("plot", R"(["a", "zz"])", t), "plt.plot: 'zz' is neither a data key nor a valid format string (unrecognized character 'z')");
    EXPECT_EQ(with("plot", R"(["a", [3, 4]])", t),
              "plt.plot: with data, a list as the second of two arguments is neither a data key nor a format string: give an array");
    EXPECT_EQ(with("plot", R"(["a", "b", "a", "b"])", t),
              "plt.plot: Using arbitrary long args with data is not supported due to ambiguity of arguments; use multiple plotting calls instead");
    EXPECT_NE(with("axhline", "[1]", t), "");
}

// The colorbar as an object
TEST(ColorbarObject, WhatItsCallsRefuse) {
    const auto after = [](const std::string& call) {
        return draw(R"({"call": "imshow", "args": [[[1, 2], [3, 4]]], "as": "im"}, {"call": "colorbar", "as": "cb"}, )" + call).error;
    };
    EXPECT_EQ(after(R"({"on": "cb", "call": "set_ticks", "args": [[1, 2]]})"), "");
    EXPECT_EQ(after(R"({"on": "cb.long_axis", "call": "set_ticks", "args": [[1, 2]]})"), "");
    EXPECT_EQ(after(R"({"call": "sca", "args": [{"$ref": "cb.ax"}]})"), "");
    EXPECT_EQ(after(R"({"on": "cb", "call": "update_normal", "args": [{"$ref": "im"}]})"), "");
    EXPECT_EQ(after(R"({"on": "cb", "call": "set_ticks"})"), "cb.set_ticks: Colorbar.set_ticks() missing 1 required positional argument: 'ticks'");
    EXPECT_EQ(after(R"({"on": "cb", "call": "drag_pan"})"), "unsupported call: cb.drag_pan");
    EXPECT_EQ(after(R"({"on": "cb", "call": "add_lines", "args": [[1, 2], "red", 1]})"), "cb.add_lines: colors must be a list of one for each level");
    EXPECT_EQ(after(R"({"on": "cb", "call": "add_lines", "args": [[1, 2], ["r", "g"], [1]]})"),
              "cb.add_lines: linewidths must be a number, or a list of one for each level");
    EXPECT_EQ(after(R"({"on": "cb", "call": "add_lines", "args": [[99], ["r"], [1]]})"), "");  // (drawn at the end of the bar)
    EXPECT_EQ(after(R"({"call": "contourf", "args": [[[1, 2], [3, 4]]], "as": "cs"}, {"on": "cb", "call": "add_lines", "args": [{"$ref": "cs"}]})"),
              "cb.add_lines: If a single artist is passed to add_lines, it must be a ContourSet of lines");
    // once removed, the colorbar and its Axes are gone
    EXPECT_NE(after(R"({"on": "cb", "call": "remove"}, {"on": "cb", "call": "set_label", "args": ["x"]})"), "");
    EXPECT_NE(after(R"({"on": "cb", "call": "remove"}, {"on": "cb.ax", "call": "set_title", "args": ["x"]})"), "");
}

// matplotlib.dates' locators and formatters, made by a figure file
TEST(DateCalls, LocatorsAndFormattersAreReadAsMatplotlibReadsThem) {
    const auto made = [](const std::string& name, const std::string& rest = "", const std::string& before = "") {
        return draw(kSubplots + before + R"({"on": "mdates", "call": ")" + name + "\"" + rest + "}").error;
    };
    EXPECT_EQ(made("MonthLocator"), "");
    EXPECT_EQ(made("MonthLocator", R"(, "kwargs": {"bymonthday": -1, "tz": "UTC"})"), "");
    EXPECT_EQ(made("MonthLocator", R"(, "args": [13])"), "mdates.MonthLocator: bymonth must be whole numbers from 1 to 12");
    EXPECT_EQ(made("DayLocator", R"(, "kwargs": {"interval": 0})"), "mdates.DayLocator: interval must be an integer greater than 0");
    EXPECT_EQ(made("DayLocator", R"(, "args": [[]])"), "mdates.DayLocator: bymonthday must not be empty");
    EXPECT_EQ(made("YearLocator", R"(, "args": [1, 2, 30])"), "mdates.YearLocator: day is out of range for month");
    EXPECT_EQ(made("HourLocator", R"(, "kwargs": {"tz": "Europe/Madrid"})"), "mdates.HourLocator: a time zone other than UTC is not supported yet");
    EXPECT_EQ(made("AutoDateLocator", R"(, "kwargs": {"maxticks": {"$dict": {"1": 3}}})"), "mdates.AutoDateLocator: maxticks must be a whole number (a dict is not supported yet)");
    EXPECT_EQ(made("RRuleLocator"), "mdates.RRuleLocator is not supported yet");
    EXPECT_EQ(made("DateFormatter", R"(, "args": ["%-d %B"])"), "");
    EXPECT_EQ(made("DateFormatter", R"(, "args": ["%Q"])"), "mdates.DateFormatter: the date format %Q is not supported yet");
    EXPECT_EQ(made("ConciseDateFormatter", R"(, "args": [3])"), "mdates.ConciseDateFormatter: locator must be a locator the figure file made");
    const std::string locator = R"({"on": "mdates", "call": "AutoDateLocator", "as": "l"},)";
    EXPECT_EQ(made("ConciseDateFormatter", R"(, "args": [{"$ref": "l"}])", locator), "");
    EXPECT_EQ(made("ConciseDateFormatter", R"(, "args": [{"$ref": "l"}], "kwargs": {"formats": ["%Y"]})", locator),
              "mdates.ConciseDateFormatter: formats argument must be a list of 6 format strings (or None)");
    // seconds over years: matplotlib would go on for minutes
    EXPECT_NE(draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 9000], [0, 1]]}, {"on": "mdates", "call": "SecondLocator", "as": "l"},
                                  {"on": "axs[0].xaxis", "call": "set_major_locator", "args": [{"$ref": "l"}]})").error.find("this many ticks"), std::string::npos);
}

// The date formats, against what Python writes in the C locale
TEST(DateFormats, AreWrittenAsPythonWritesThem) {
    using namespace calculate_plot::axes::dates;
    const std::string all = "%Y|%C|%y|%G|%g|%m|%d|%e|%H|%k|%I|%l|%M|%S|%j|%U|%W|%V|%u|%w|%f|%p|%P|%a|%A|%b|%h|%B|%c|%D|%x|%F|%T|%X|%R|%r|%z|%Z|%-d|%-m|%-H|%-I|%-M|%-j|%-y|%%";
    const auto written = [&](const DateTime& d) {
        std::string out;
        return strftime(d, all, &out) ? out : "refused";
    };
    EXPECT_EQ(written({2021, 1, 3, 0, 5, 9, 120}), "2021|20|21|2020|20|01|03| 3|00| 0|12|12|05|09|003|01|00|53|7|0|000120|AM|am|Sun|Sunday|Jan|Jan|January|Sun Jan  3 00:05:09 2021|"
                                                   "01/03/21|01/03/21|2021-01-03|00:05:09|00:05:09|00:05|12:05:09 AM|+0000|UTC|3|1|0|12|5|3|21|%");
    EXPECT_EQ(written({2024, 12, 30, 13, 45, 0, 0}), "2024|20|24|2025|25|12|30|30|13|13|01| 1|45|00|365|52|53|01|1|1|000000|PM|pm|Mon|Monday|Dec|Dec|December|Mon Dec 30 13:45:00 2024|"
                                                     "12/30/24|12/30/24|2024-12-30|13:45:00|13:45:00|13:45|01:45:00 PM|+0000|UTC|30|12|13|1|45|365|24|%");
    EXPECT_EQ(written({987, 6, 7, 23, 59, 59, 999999}), "0987|09|87|0987|87|06|07| 7|23|23|11|11|59|59|158|22|23|23|4|4|999999|PM|pm|Thu|Thursday|Jun|Jun|June|Thu Jun  7 23:59:59 987|"
                                                        "06/07/87|06/07/87|0987-06-07|23:59:59|23:59:59|23:59|11:59:59 PM|+0000|UTC|7|6|23|11|59|158|87|%");
}


INSTANTIATE_TEST_SUITE_P(
    Engine, DateRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[{"$datetime": "2020-01-01T00:00:00"}], [1]]})",
                "axs[0].hexbin: dates are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "errorbar", "args": [[{"$datetime": "2020-01-01T00:00:00"}], [1]], "kwargs": {"xerr": 1}})",
                "axs[0].errorbar: the errors of dates must be spans of time ({\"$timedelta\": ...} or an array of timedelta64)"},
        Refusal{R"({"on": "axs[0]", "call": "text", "args": [{"$datetime": "2020-01-01T00:00:00"}, 1, "a"]})",
                "axs[0].text: dates on an axis without date units are not supported yet"},
        Refusal{R"({"on": "fig", "call": "text", "args": [{"$datetime": "2020-01-01T00:00:00"}, 1, "a"]})",
                "fig.text: dates are not supported yet"},
        Refusal{R"({"call": "hist2d", "args": [[{"$datetime": "2020-01-01T00:00:00"}], [1]]})",
                "plt.hist2d: dates are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "set", "kwargs": {"xlim": [{"$datetime": "2020-01-01T00:00:00"}, {"$datetime": "2020-01-02T00:00:00"}]}})", ""},
        Refusal{R"({"on": "axs[0]", "call": "set", "kwargs": {"title": {"$datetime": "2020-01-01T00:00:00"}}})",
                "axs[0].set_title: dates are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"linewidth": {"$datetime": "2020-01-01T00:00:00"}}})",
                "axs[0].plot: dates are not supported yet outside the data"},
        Refusal{R"({"on": "axs[0]", "call": "scatter", "args": [[1], [1], [{"$datetime": "2020-01-01T00:00:00"}]]})",
                "axs[0].scatter: dates are not supported yet outside the data"},
        Refusal{R"({"on": "axs[0]", "call": "axvline", "args": [1], "kwargs": {"ymin": {"$datetime": "2020-01-01T00:00:00"}}})",
                "axs[0].axvline: dates are not supported yet outside the data"},
        Refusal{R"({"on": "axs[0]", "call": "axhspan", "args": [0, 1, {"$datetime": "2020-01-01T00:00:00"}]})",
                "axs[0].axhspan: dates are not supported yet outside the data"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[{"$datetime": "2020-01-01T00:00:00"}, 2], [1, 2]]})",
                "axs[0].plot: a list that mixes dates with numbers is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[1, {"$datetime": "2020-01-01T00:00:00"}], [1, 2]]})",
                "axs[0].plot: a list that mixes dates with numbers is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "axvspan", "args": [1, {"$datetime": "2020-01-01T00:00:00"}]})",
                "axs[0].axvspan: a list that mixes dates with numbers is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlim", "args": [{"$datetime": "2020-01-01T00:00:00"}, 18000]})",
                "axs[0].set_xlim: a list that mixes dates with numbers is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "fill_between", "args": [[1, 2], [{"$datetime": "2020-01-01T00:00:00"}, {"$float": "nan"}]]})",
                "axs[0].fill_between: a list that mixes dates with numbers is not supported yet"},
        // num2date of a tick before year 1 (matplotlib raises it when the axis is drawn)
        Refusal{R"({"on": "axs[0]", "call": "plot", "args": [[{"$datetime": "0001-06-01T00:00:00"}, {"$datetime": "0900-01-01T00:00:00"}], [1, 2]]})",
                "Date ordinal -735421.1 converts to a date outside years 0001 to 9999 (using epoch 1970-01-01T00:00:00), "
                "but Matplotlib dates must be between year 0001 and 9999."}));

// The DateConverter's settings that are not ported: the concise converter, another epoch, a time zone.
TEST(DateCalls, RcSettingsNotPortedAreRefused) {
    for (const auto& [rc, error] : std::vector<std::pair<std::string, std::string>>{
             {R"("timezone": "Europe/Madrid")", "rcParams[\"timezone\"] is not supported yet"},
             {R"("date.epoch": "2000-01-01T00:00:00")", "a date is not supported yet"}}) {
        std::string why;
        const auto figure = calculate_plot::model::parseFigure(R"({"version": 1, "rc": {)" + rc + R"(}, "calls": []})", &why);
        if (!figure) {
            EXPECT_NE(why.find(error), std::string::npos) << why;
            continue;
        }
        calculate_plot::engine::DrawOptions options;
        options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const auto drawing = calculate_plot::engine::drawAgg(*figure, options);
        EXPECT_NE(drawing.error.find(error), std::string::npos) << drawing.error;
    }
    // their defaults are taken
    std::string why;
    const auto figure = calculate_plot::model::parseFigure(
        R"({"version": 1, "rc": {"date.converter": "auto", "timezone": "UTC", "date.epoch": "1970-01-01T00:00:00"}, "calls": [)" +
            kSubplots.substr(0, kSubplots.size() - 1) + "]}",
        &why);
    ASSERT_TRUE(figure.has_value()) << why;
    calculate_plot::engine::DrawOptions options;
    options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    EXPECT_EQ(calculate_plot::engine::drawAgg(*figure, options).error, "");
}

// set_xscale('function' / 'functionlog', functions=(forward, inverse)): functions as {"$lambda": ...}
INSTANTIATE_TEST_SUITE_P(
    FunctionScales, DateRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "set_xscale", "args": ["function"]})",
                "axs[0].set_xscale: the function scale needs functions=(forward, inverse)"},
        Refusal{R"({"on": "axs[0]", "call": "set_yscale", "args": ["functionlog"], "kwargs": {"base": 2}})",
                "axs[0].set_yscale: the functionlog scale needs functions=(forward, inverse)"},
        Refusal{R"({"on": "axs[0]", "call": "set_xscale", "args": ["function"], "kwargs": {"functions": [{"$lambda": "x"}]}})",
                "axs[0].set_xscale: functions must be (forward, inverse), two functions"},
        Refusal{R"({"on": "axs[0]", "call": "set_xscale", "args": ["function"], "kwargs": {"functions": [1, 2]}})",
                "axs[0].set_xscale: functions other than {\"$lambda\": ...} are not supported yet"},
        Refusal{R"j({"on": "axs[0]", "call": "set_xscale", "args": ["function"], "kwargs": {"functions": [{"$lambda": "x * (1 / 0)"}, {"$lambda": "x"}]}})j",
                "axs[0].set_xscale: ZeroDivisionError: division by zero"},
        Refusal{R"({"on": "axs[0]", "call": "set_xscale", "args": ["functionlog"], "kwargs": {"functions": [{"$lambda": "x"}, {"$lambda": "x"}], "base": 1}})",
                "axs[0].set_xscale: The log base cannot be <= 0 or == 1"},
        Refusal{R"({"on": "axs[0]", "call": "set_xscale", "args": ["function"], "kwargs": {"functions": [{"$lambda": "x"}, {"$lambda": "x"}], "base": 2}})",
                "axs[0].set_xscale: the function scale's option base is not supported yet"}));

// secondary_xaxis / secondary_yaxis: what matplotlib refuses, and what is not ported
INSTANTIATE_TEST_SUITE_P(
    SecondaryAxes, DateRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["left"]})",
                "axs[0].secondary_xaxis: secondary_xaxis location must be either a float or \"top\"/\"bottom\""},
        Refusal{R"({"on": "axs[0]", "call": "secondary_yaxis", "args": ["top"]})",
                "axs[0].secondary_yaxis: secondary_yaxis location must be either a float or \"left\"/\"right\""},
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["top", [{"$lambda": "x"}, {"$lambda": "x"}]]})",
                "axs[0].secondary_xaxis: functions argument of secondary Axes must be a two-tuple of callable functions with the "
                "first function being the transform and the second being the inverse"},
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["top"], "kwargs": {"functions": {"$tuple": [{"$lambda": "x"}]}}})",
                "axs[0].secondary_xaxis: functions argument of secondary Axes must be a two-tuple of callable functions with the "
                "first function being the transform and the second being the inverse"},
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["top"], "kwargs": {"transform": "ax.transData"}})",
                "axs[0].secondary_xaxis: transform must be a transform the figure file made (mtransforms), transData or transAxes of an Axes, transFigure or "
                "transSubfigure of a figure ({\"$ref\": \"ax.transAxes\"}), or a sum of them ({\"$add\": [a, b]})"},
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["top"], "kwargs": {"facecolor": "r"}})",
                "axs[0].secondary_xaxis: facecolor is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["top"], "as": "s"}, {"on": "s", "call": "plot", "args": [[1, 2]]})",
                "s.plot: plot on a secondary axis is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "secondary_xaxis", "args": ["top"], "as": "s"}, {"on": "s", "call": "set_yticks", "args": [[1, 2]]})",
                "s.set_yticks: Cannot set yticks on a secondary x-axis"},
        Refusal{R"({"on": "axs[0]", "call": "secondary_yaxis", "args": ["left"], "as": "s"}, {"on": "s", "call": "set_alignment", "args": ["top"]})",
                "s.set_alignment: 'top' is not a valid value for align; supported values are 'left', 'right'"},
        // the limits through the function: NaN at the limits with margins (-0.05, 1.05) when the Axes is drawn
        Refusal{R"j({"on": "axs[0]", "call": "plot", "args": [[0, 1], [0, 1]]}, {"on": "axs[0]", "call": "secondary_yaxis", "args": ["right", {"$tuple": [{"$lambda": "np.sqrt(x)"}, {"$lambda": "x ** 2"}]}]})j",
                "Axis limits cannot be NaN or Inf"}));

// Layout engines: what Figure and set_layout_engine refuse, and what is not ported
class LayoutEngineRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(LayoutEngineRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, LayoutEngineRefusals,
    testing::Values(
        Refusal{R"({"call": "subplots", "kwargs": {"layout": "loose"}, "as": ["fig", "ax"]})",
                "plt.subplots: Invalid value for 'layout': 'loose'"},
        Refusal{R"({"call": "figure", "kwargs": {"layout": 3}})", "plt.figure: a layout engine object is not supported yet"},
        Refusal{R"({"call": "subplots", "kwargs": {"constrained_layout": "yes"}, "as": ["fig", "ax"]})",
                "plt.subplots: constrained_layout must be True, False or a dict"},
        Refusal{R"({"call": "subplots", "kwargs": {"constrained_layout": {"$dict": {"pad": 1}}}, "as": ["fig", "ax"]})",
                "plt.subplots: got an unexpected keyword argument 'pad'"},
        Refusal{R"({"call": "subplots", "kwargs": {"tight_layout": {"$dict": {"hspace": 1}}}, "as": ["fig", "ax"]})",
                "plt.subplots: got an unexpected keyword argument 'hspace'"},
        Refusal{R"({"call": "subplots", "kwargs": {"layout": "constrained"}, "as": ["fig", "ax"]}, {"on": "fig", "call": "set_layout_engine", "args": ["constrained"], "kwargs": {"h_pad": "big"}})",
                "fig.set_layout_engine: h_pad must be a finite number"},
        Refusal{R"({"call": "subplots", "args": [1, 2], "kwargs": {"width_ratios": [1, 2, 3]}, "as": ["fig", "axs"]})",
                "plt.subplots: Expected the given number of width ratios to match the number of columns of the grid"},
        Refusal{R"({"call": "subplots", "args": [2, 1], "kwargs": {"height_ratios": [1, -2]}, "as": ["fig", "axs"]})",
                "plt.subplots: height ratios must be positive numbers"}));

// A figure with the constrained layout ignores subplots_adjust; tight_layout() replaces the engine
TEST(LayoutEngineCalls, SubplotsAdjustIsIgnoredUnderTheConstrainedLayout) {
    EXPECT_EQ(draw(R"({"call": "subplots", "kwargs": {"layout": "constrained"}, "as": ["fig", "ax"]},
                     {"on": "fig", "call": "subplots_adjust", "kwargs": {"left": 0.9, "right": 0.1}})")
                  .error,
              "");
    EXPECT_EQ(draw(R"({"call": "subplots", "kwargs": {"layout": "tight"}, "as": ["fig", "ax"]},
                     {"on": "fig", "call": "subplots_adjust", "kwargs": {"left": 0.9, "right": 0.1}})")
                  .error,
              "fig.subplots_adjust: left cannot be >= right");
}

// Twinned Axes take adjustable 'datalim', where an aspect changes the data limits: not ported
// Twins have adjustable 'datalim' (an aspect changes their data limits); matplotlib raises at drawing time where
// adjustable 'box' meets twins, or 'datalim' meets an Axes sharing both axes; a polar Axes cannot take 'datalim'
TEST(TwinCalls, AspectsOfTwinsMeetTheirDataLimits) {
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "set_aspect", "args": [2]}, {"on": "axs[0]", "call": "twinx"})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "twinx"}, {"on": "axs[0]", "call": "pie", "args": [[1, 2]]})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "twinx"}, {"on": "axs[0]", "call": "set_aspect", "args": [2, "box"]})").error,
              "Adjustable 'box' is not allowed in a twinned Axes; use 'datalim' instead");
    EXPECT_EQ(draw(R"({"call": "subplots", "args": [1, 2], "kwargs": {"sharex": true, "sharey": true}, "as": ["fig", "axs"]},
                      {"on": "axs[0]", "call": "set_aspect", "args": [2, "datalim"]})")
                  .error,
              "set_aspect(..., adjustable='datalim') or axis('equal') are not allowed when both axes are shared.  Try set_aspect(..., "
              "adjustable='box').");
    EXPECT_EQ(draw(R"({"call": "subplot", "kwargs": {"projection": "polar"}, "as": ["ax"]}, {"on": "ax", "call": "set_adjustable", "args": ["datalim"]})").error,
              "ax.set_adjustable: Cannot set Axes adjustable to 'datalim' for Axes which override 'get_data_ratio'");
}

// contour raises what matplotlib raises, and refuses what is not ported
class ContourRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(ContourRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, ContourRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]], [2, 1]]})",
                "axs[0].contour: Contour levels must be increasing"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"levels": [1, 1]}})",
                "axs[0].contour: Contour levels must be increasing"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"colors": "k", "cmap": "viridis"}})",
                "axs[0].contour: Either colors or cmap must be None"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"origin": "left"}})",
                "axs[0].contour: 'left' is not a valid value for origin. Supported values are None, 'lower', 'upper', 'image'"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"extent": [0, 1]}})",
                "axs[0].contour: If given, 'extent' must be None or (x0, x1, y0, y1)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"color": "k"}})",
                "axs[0].contour: ContourSet.__init__() got an unexpected keyword argument 'color'"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"algorithm": "foo"}})",
                "axs[0].contour: 'foo' is not a valid value for contour.algorithm; supported values are ['mpl2005', 'mpl2014', 'serial', 'threaded']"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"algorithm": "serial"}})",
                "axs[0].contour: the serial contour algorithm is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[1, 2, 3]]})", "axs[0].contour: Input z must be 2D, not 1D"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[1, 2, 3]]]})",
                "axs[0].contour: Input z must be at least a (2, 2) shaped array, but has shape (1, 3)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[1, 2], [[1, 2], [1, 2]], [[0, 1], [2, 3]]]})",
                "axs[0].contour: Number of dimensions of x (1) and y (2) do not match"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[1, 2, 3], [1, 2], [[0, 1], [2, 3]]]})",
                "axs[0].contour: Length of x (3) must match number of columns in z (2)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[1, 2], [1, 2, 3], [[0, 1], [2, 3]]]})",
                "axs[0].contour: Length of y (3) must match number of rows in z (2)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[1, 2, 3], [1, 2, 3]], [[1, 2], [1, 2]], [[0, 1], [2, 3]]]})",
                "axs[0].contour: Shapes of x (2, 3) and z (2, 2) do not match"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[1, 2], [1, 2]], [[1, 2], [1, 2], [1, 2]], [[0, 1], [2, 3]]]})",
                "axs[0].contour: Shapes of y (3, 2) and z (2, 2) do not match"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]], 3, 4, 5, 6]})",
                "axs[0].contour: contour() takes from 1 to 4 positional arguments but 5 were given"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"nchunk": -1}})",
                "axs[0].contour: chunk_size cannot be negative"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"linewidths": []}})",
                "axs[0].contour: division by zero"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"linestyles": []}})",
                "axs[0].contour: division by zero"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"linestyles": "wavy"}})",
                "axs[0].contour: linestyles other than 'solid', 'dashed', 'dashdot' and 'dotted' are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"locator": 3}})",
                "axs[0].contour: locator must be a locator the figure file made (mticker)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"levels": []}})",
                "axs[0].contour: contours without levels are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"levels": -1}})",
                "axs[0].contour: levels as an integer must be from 0 to 1000 (others are not supported yet)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[{"$float": "nan"}, 1], [2, {"$float": "nan"}]], [[0, 1], [2, 3]], [[0, 1], [2, 3]]]})",
                "axs[0].contour: contours of x and y that are not finite are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[{"$float": "nan"}, {"$float": "nan"}], [{"$float": "nan"}, {"$float": "nan"}]]]})",
                "axs[0].contour: contours of a z without a valid value are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "as": ["a", "b"]})",
                "axs[0].contour: a contour set is one object (\"as\" names one)"},
        Refusal{R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"rasterized": true}})",
                "axs[0].contour: rasterized is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "contourf", "args": [[[0, 1], [2, 3]], [1]]})",
                "axs[0].contourf: Filled contours require at least 2 levels."},
        Refusal{R"({"on": "axs[0]", "call": "contourf", "args": [[[0, 1], [2, 3]]], "kwargs": {"hatches": null}})",
                "axs[0].contourf: 'NoneType' object is not iterable"},
        Refusal{R"({"on": "axs[0]", "call": "contourf", "args": [[[0, 1], [2, 3]]], "kwargs": {"hatches": ["/", 3]}})",
                "axs[0].contourf: 'int' object is not iterable"},
        Refusal{R"({"on": "axs[0]", "call": "contourf", "args": [[[0, 1], [2, 3]], 1, 2, 3, 4]})",
                "axs[0].contourf: contourf() takes from 1 to 4 positional arguments but 5 were given"}));

// clabel raises what matplotlib raises, and refuses what is not ported
class ClabelRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(ClabelRefusals, NameTheCallAndTheReason) {
    const auto drawing = draw(kSubplots + R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "as": "cs"},)" + GetParam().call);
    EXPECT_EQ(drawing.error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, ClabelRefusals,
    testing::Values(
        Refusal{R"({"on": "cs", "call": "clabel", "args": [[5]]})",
                "cs.clabel: Specified levels [5] don't match available levels [0.  0.4 0.8 1.2 1.6 2.  2.4 2.8 3.2]"},
        Refusal{R"({"on": "axs[0]", "call": "clabel", "args": [{"$ref": "cs"}], "kwargs": {"levels": [0.5, 7]}})",
                "axs[0].clabel: Specified levels [0.5, 7] don't match available levels [0.  0.4 0.8 1.2 1.6 2.  2.4 2.8 3.2]"},
        Refusal{R"({"on": "cs", "call": "clabel", "kwargs": {"foo": 1}})",
                "cs.clabel: ContourLabeler.clabel() got an unexpected keyword argument 'foo'"},
        Refusal{R"({"on": "cs", "call": "clabel", "kwargs": {"fontsize": "huge"}})",
                "cs.clabel: Size is invalid. Valid font size are xx-small, x-small, small, medium, large, x-large, xx-large, larger, smaller, None"},
        Refusal{R"({"on": "cs", "call": "clabel", "kwargs": {"use_clabeltext": 1}})", "cs.clabel: use_clabeltext must be True or False"},
        Refusal{R"({"on": "cs", "call": "clabel", "kwargs": {"manual": true}})", "cs.clabel: manual=True asks for the mouse: give the points"},
        Refusal{R"({"on": "cs", "call": "clabel", "kwargs": {"manual": [1, 2]}})", "cs.clabel: manual must be True, False or a list of points"},
        Refusal{R"({"on": "cs", "call": "clabel", "kwargs": {"fmt": {"$dict": {"a": "b"}}}})",
                "cs.clabel: fmt as a formatter, a function or a dict is not supported yet"},
        Refusal{R"({"on": "cs", "call": "clabel", "as": ["a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s", "t"]})",
                "cs.clabel: not enough values to unpack (expected 20, got 7)"},
        Refusal{R"({"on": "axs[0]", "call": "clabel", "args": [[1, 2]]})",
                "axs[0].clabel: the contour set must be one the figure file named ({\"$ref\": name})"},
        Refusal{R"({"on": "cs", "call": "set_array", "args": [[1]]})", "cs.set_array: other values for a contour set are not supported yet"}));

// NumPy's argsort (x86-simd-sort on the reference machine) does not keep the order of equal values, so where equally
// straight blocks of a contour compete for a label the choice is refused
TEST(ClabelCalls, EquallyStraightBlocksAreRefused) {
    std::string z = "[";
    for (int i = 0; i < 3; ++i) {
        z += i ? ", [" : "[";
        for (int j = 0; j < 200; ++j) z += (j ? ", " : "") + std::to_string(i) + ".0";
        z += "]";
    }
    z += "]";
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "contour", "args": [)" + z + R"(, [1]], "as": "cs"},
                     {"on": "cs", "call": "clabel"})").error,
              "cs.clabel: contour labels where blocks of the contour are equally straight are not supported yet");
}

// Each tick is an object: a million of them (minor ticks between majors that are close together) take all the memory
TEST(Engine, MoreTicksThanFitInMemoryAreRefused) {
    const std::string far = kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 1e5], [0, 1]]}, {"on": "axs[0]", "call": "set_xticks", "args": [[1, 2, 3]]})";
    EXPECT_EQ(draw(far + R"(, {"on": "axs[0]", "call": "minorticks_on"})").error, "an axis with more than 20000 ticks is not supported");
    EXPECT_EQ(draw(far).error, "");
}

// A long contour with a part that a logit scale has no place for: its length is not a number, which matplotlib raises on
TEST(Engine, ClabelOfAContourPartlyOutsideItsScale) {
    std::string x = "[", z = "[";
    for (int j = 0; j < 5; ++j) {
        z += j ? ",[" : "[";
        for (int i = 0; i < 300; ++i) {
            if (j == 0) x += (i ? "," : "") + std::to_string(8.0 * i / 299);
            z += (i ? "," : "") + std::to_string(j - 2 + 1.9 * std::sin(i * 0.02));
        }
        z += "]";
    }
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 8], [0.02, 0.97]]}, {"on": "axs[0]", "call": "set_yscale", "args": ["logit"]},
                     {"on": "axs[0]", "call": "contour", "args": [)" + x + "], [-0.2, 0.1, 0.4, 0.7, 1.2], " + z + R"(]], "kwargs": {"levels": [0.2]}, "as": "cs"},
                     {"on": "cs", "call": "clabel"})").error,
              "cs.clabel: cannot convert float NaN to integer");
}

// hexbin raises what matplotlib raises, and refuses what is not ported
class HexbinRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(HexbinRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, HexbinRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[0, 1, 2], [1, 2, 3]], "kwargs": {"xscale": "log"}})",
                "axs[0].hexbin: x contains non-positive values, so cannot be log-scaled"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [-1, 2]], "kwargs": {"yscale": "log"}})",
                "axs[0].hexbin: y contains non-positive values, so cannot be log-scaled"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2]], "kwargs": {"extent": [3, 1, 0, 1]}})",
                "axs[0].hexbin: In extent, xmax must be greater than xmin"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2]], "kwargs": {"extent": [0, 1, 3, 1]}})",
                "axs[0].hexbin: In extent, ymax must be greater than ymin"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2], [1, 2]], "kwargs": {"reduce_C_function": "mean"}})",
                "axs[0].hexbin: reduce_C_function must be a function named with {\"$func\": name}"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2]], "kwargs": {"bins": 3, "mincnt": 5}})",
                "axs[0].hexbin: min() iterable argument is empty"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2, 3]]})",
                "axs[0].hexbin: x and y of different lengths are not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2]], "kwargs": {"gridsize": 2.5}})",
                "axs[0].hexbin: gridsize must be an integer or a pair of integers"}));

// quiver and quiverkey raise what matplotlib raises (some only when drawing), and refuse what is not ported
class QuiverRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(QuiverRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, QuiverRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2], [1, 2]], "kwargs": {"pivot": "top"}})",
                "axs[0].quiver: 'top' is not a valid value for pivot. Supported values are 'tail', 'middle', 'tip'"},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2], [1, 2]], "kwargs": {"units": "km"}})",
                "axs[0].quiver: 'km' is not a valid value for units."},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2], [1, 2]], "kwargs": {"scale_units": "km"}})",
                "axs[0].quiver: 'km' is not a valid value for units."},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2, 3], [1, 2], [1, 2], [1, 2]]})",
                "axs[0].quiver: X and Y must be the same size, but X.size is 3 and Y.size is 2."},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2], [1, 2], [1, 2, 3], [1, 2]]})",
                "axs[0].quiver: Argument U has a size 3 which does not match 2, the number of arrow positions"},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1]]})",
                "axs[0].quiver: quiver() takes from 2 to 5 positional arguments but 1 were given"},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2], [1, 2]], "as": "q"},
                   {"on": "axs[0]", "call": "quiverkey", "args": [{"$ref": "q"}, 0, 0, 1, "a"], "kwargs": {"coordinates": "km"}})",
                "axs[0].quiverkey: 'km' is not a valid value for coordinates. Supported values are 'data', 'axes', 'figure', 'inches'"},
        Refusal{R"({"on": "axs[0]", "call": "quiver", "args": [[1, 2], [1, 2]], "as": "q"},
                   {"on": "axs[0]", "call": "quiverkey", "args": [{"$ref": "q"}, 0, 0, 1, "a"], "kwargs": {"labelpos": "X"}})",
                "axs[0].quiverkey: 'X'"},
        Refusal{R"({"on": "axs[0]", "call": "quiverkey", "args": [[1, 2], 0, 0, 1, "a"]})",
                "axs[0].quiverkey: Q must be a quiver the figure file named ({\"$ref\": name})"},
        Refusal{R"({"on": "axs[0]", "call": "barbs", "args": [[1, 2], [1, 2]], "kwargs": {"pivot": "Top"}})", "axs[0].barbs: 'top'"},
        Refusal{R"({"on": "axs[0]", "call": "barbs", "args": [[1, 2], [1, 2]], "kwargs": {"flip_barb": [true, false, true]}})",
                "axs[0].barbs: The shapes of the passed in arrays do not match"},
        Refusal{R"({"on": "axs[0]", "call": "barbs", "args": [[1]]})",
                "axs[0].barbs: barbs() takes from 2 to 5 positional arguments but 1 were given"}));

// streamplot raises what matplotlib raises, and refuses what is not ported
class StreamplotRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(StreamplotRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

#define UV33 R"({"$array": {"dtype": "float64", "data": [[1, 1, 1], [1, 1, 1], [1, 1, 1]]}})"
INSTANTIATE_TEST_SUITE_P(
    Engine, StreamplotRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 2, 1], [0, 1, 2], )" UV33 ", " UV33 "]}",
                "axs[0].streamplot: 'x' must be strictly increasing"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 3], [0, 1, 2], )" UV33 ", " UV33 "]}",
                "axs[0].streamplot: 'x' values must be equally spaced"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [0, 1, 2], {"$array": {"dtype": "float64", "data": [[1, 1, 1], [1, 1, 1]]}}, )" UV33 "]}",
                "axs[0].streamplot: 'u' and 'v' must match the shape of the (x, y) grid"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [0, 1, 2], [[1, 1, 1], [1, 1, 1], [1, 1, 1]], [[1, 1, 1], [1, 1, 1], [1, 1, 1]]]})",
                "axs[0].streamplot: 'list' object has no attribute 'shape'"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [0, 1, 2], )" UV33 ", " UV33 R"(], "kwargs": {"integration_direction": "up"}})",
                "axs[0].streamplot: 'up' is not a valid value for integration_direction. Supported values are 'both', 'forward', 'backward'"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [0, 1, 2], )" UV33 ", " UV33 R"(], "kwargs": {"integration_max_step_scale": 0}})",
                "axs[0].streamplot: The value of integration_max_step_scale must be > 0, got 0"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [0, 1, 2], )" UV33 ", " UV33 R"(], "kwargs": {"num_arrows": -1}})",
                "axs[0].streamplot: The value of num_arrows must be >= 0, got num_arrows=-1"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [0, 1, 2], )" UV33 ", " UV33 R"(], "kwargs": {"start_points": [[10, 2]]}})",
                "axs[0].streamplot: Starting point (10.0, 2.0) outside of data boundaries"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[], [0, 1, 2], )" UV33 ", " UV33 "]}", "axs[0].streamplot: list index out of range"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [], )" UV33 ", " UV33 "]}", "axs[0].streamplot: list index out of range"},
        Refusal{R"({"on": "axs[0]", "call": "streamplot", "args": [[0, 1, 2], [[], []], )" UV33 ", " UV33 "]}",
                "axs[0].streamplot: index 0 is out of bounds for axis 0 with size 0"}));
#undef UV33

// Data without values, and hexbin's as an array, which says its own type
TEST(EmptyData, IsRefusedAsMatplotlibRefusesIt) {
    for (const char* call : {"pcolor", "pcolormesh"})
        EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": ")" + call + R"(", "args": [[[], []], [[], []], [[], []]]})").error,
                  std::string("axs[0].") + call + ": For X (0) and Y (3) with flat shading, A should have shape (2, -1, 3) or (2, -1, 4) or (2, -1) or (-2,), not (2, 0)");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "broken_barh", "args": [[[0, 1]], {"$array": {"dtype": "float64", "data": [1, 2]}}]})").error, "");
    const std::string none = R"({"$array": {"dtype": "float64", "data": []}})";
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "hexbin", "args": [)" + none + ", " + none + ", " + none + "]}").error, "");
    for (const char* dtype : {"float64", "int64"})
        EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2, 3], [3, 1, 2], {"$array": {"dtype": ")" + dtype + R"(", "data": [1, 2, 3]}}]})").error, "");
}

// Data near the largest number: the ticks are made or matplotlib's error is said, and nothing breaks
TEST(HugeData, IsDrawnOrRefusedAsMatplotlibDoes) {
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[0, 1e308], [0, 1]]})").error, "");
    for (const char* x : {"[0, 1.6e308]", "[-8e307, 9e307]", "[1e308, 1.1e308]"})
        EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [)" + x + ", [0, 1]]}").error, "arange: cannot compute length") << x;
}

// contour lines never look at hatches, whatever they are
TEST(ContourCalls, LinesIgnoreHatches) {
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"hatches": null}})").error, "");
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "kwargs": {"hatches": 5}})").error, "");
}

#define THREE R"({"call": "subplots", "kwargs": {"subplot_kw": {"$dict": {"projection": "3d"}}}, "as": ["fig", "ax"]}, )"
class ThreeRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(ThreeRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(std::string(THREE) + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, ThreeRefusals,
    testing::Values(
        Refusal{R"({"on":"art3d","call":"Poly3DCollection","args":[[[[0,0,1],[2,0,2],[1,2,0]],[[0,0,2],[2,1,2],[1,2,1]]]],"kwargs":{"facecolors":["r","g","b"],"shade":true},"as":["p"]})",
                "art3d.Poly3DCollection: operands could not be broadcast together"},
        Refusal{R"({"on": "ax", "call": "view_init", "args": ["up"]})", "ax.view_init: elev must be a finite number"},
        Refusal{R"({"on": "ax", "call": "view_init", "kwargs": {"vertical_axis": "w"}})",
                "ax.view_init: 'w' is not a valid value for vertical_axis; supported values are 'x', 'y', 'z'"},
        Refusal{R"({"on": "ax", "call": "set_proj_type", "args": ["flat"]})",
                "ax.set_proj_type: 'flat' is not a valid value for proj_type; supported values are 'persp', 'ortho'"},
        Refusal{R"({"on": "ax", "call": "set_proj_type", "args": ["persp", 0]})", "ax.set_proj_type: focal_length = 0 must be greater than 0"},
        Refusal{R"({"on": "ax", "call": "set_proj_type", "args": ["ortho", 2]})", "ax.set_proj_type: focal_length = 2 must be None for proj_type = ortho"},
        Refusal{R"({"on": "ax", "call": "set_box_aspect", "args": [[1, 2]]})", "ax.set_box_aspect: aspect must be three finite numbers"},
        Refusal{R"({"on": "ax", "call": "set_box_aspect", "args": [[0, 0, 0]]})", "ax.set_box_aspect: aspect must not be three zeros"},
        Refusal{R"({"on": "ax", "call": "set_box_aspect", "args": [null], "kwargs": {"zoom": 0}})", "ax.set_box_aspect: Argument zoom = 0 must be > 0"},
        Refusal{R"({"on": "ax", "call": "set_box_aspect", "args": [[1, 0, 1]]})", "Singular matrix"},
        Refusal{R"({"on": "ax", "call": "set_aspect", "args": [2]})",
                "ax.set_aspect: 2 is not a valid value for aspect; supported values are 'auto', 'equal', 'equalxy', 'equalyz', 'equalxz'"},
        Refusal{R"({"on": "ax", "call": "margins", "args": [0.1, 0.2]})",
                "ax.margins: Must pass a single positional argument for all margins, or one for each margin (x, y, z)."},
        Refusal{R"({"on": "ax", "call": "margins", "kwargs": {"z": -0.5}})", "ax.margins: margin must be greater than -0.5"},
        Refusal{R"({"on": "ax", "call": "axis", "args": [[0, 1, 0, 1]]})",
                "ax.axis: The first argument to axis() must be an iterable of the form [xmin, xmax, ymin, ymax, zmin, zmax]"},
        Refusal{R"({"on": "ax", "call": "tick_params", "kwargs": {"axis": "w"}})",
                "ax.tick_params: 'w' is not a valid value for axis; supported values are 'x', 'y', 'z', 'both'"},
        Refusal{R"({"on": "ax", "call": "set_zscale", "args": ["cubic"]})", "ax.set_zscale: the cubic scale is not supported yet"},
        Refusal{R"({"on": "ax", "call": "sharez", "args": [{"$ref": "fig"}]})", "ax.sharez: 'other' must be 3D axes of the figure ({\"$ref\": name})"},
        Refusal{R"({"on": "ax.zaxis", "call": "set_ticks_position", "args": ["top"]})",
                "ax.zaxis.set_ticks_position: 'top' is not a valid value for position; supported values are 'lower', 'upper', 'both', 'default', 'none'"},
        Refusal{R"({"on": "ax.xaxis", "call": "set_pane_color", "args": ["no colour"]})", "ax.xaxis.set_pane_color: color must be a colour"},
        Refusal{R"({"on": "ax", "call": "plot", "args": [[1, 2], [1, 2], [1, 2, 3]]})", "ax.plot: shape mismatch: objects cannot be broadcast to a single shape"},
        Refusal{R"({"on": "ax", "call": "plot", "args": [[1, 2], [1, 2], 3], "kwargs": {"zs": 1}})", "ax.plot: plot() for multiple values for argument 'zs'"},
        Refusal{R"({"on": "ax", "call": "plot", "args": [[1, 2], [1, 2]], "kwargs": {"zdir": "w"}})", "ax.plot: zdir must be 'x', 'y', 'z', '-x', '-y' or '-z'"},
        Refusal{R"({"on": "ax", "call": "scatter", "args": [["a"], [1], [1]]})", "ax.scatter: x, y and z must be numbers or lists of numbers"},
        Refusal{R"({"on": "ax", "call": "text", "args": [0, 0, 0, "a", "up"]})", "ax.text: 'x', 'y', 'z', None or vector of length 3 expected"},
        Refusal{R"({"on": "ax", "call": "quiver", "args": [0, 0, 0, 1, 1]})", "ax.quiver: missing a required argument: 'W'"},
        Refusal{R"({"on": "ax", "call": "quiver", "args": [0, 0, 0, 1, 1, 1], "kwargs": {"pivot": "head"}})", "ax.quiver: 'head' is not a valid value for pivot; supported values are 'tail', 'middle', 'tip'"},
        Refusal{R"({"on": "ax", "call": "stem", "args": [[1], [1], [1]], "kwargs": {"orientation": "w"}})", "ax.stem: 'w' is not a valid value for orientation; supported values are 'x', 'y', 'z'"},
        Refusal{R"({"on": "ax", "call": "errorbar", "args": [[1, 2], [1, 2], [1, 2]]})", "ax.errorbar: too many indices for array: array is 1-dimensional, but 4 were indexed"},
        Refusal{R"({"on": "ax", "call": "errorbar", "args": [[1, 2], [1, 2], [1]], "kwargs": {"zerr": 1}})", "ax.errorbar: 'x', 'y', and 'z' must have the same size"},
        Refusal{R"({"on": "ax", "call": "errorbar", "args": [[1, 2], [1, 2], [1, 9]], "kwargs": {"zerr": 1, "capsize": 3, "axlim_clip": true}}, {"on": "ax", "call": "set_zlim", "args": [0, 5]})", "'list' object has no attribute 'shape'"},
        Refusal{R"({"on": "ax", "call": "fill_between", "args": [[1, 2], [1, 2], 1, 2, 2, 2], "kwargs": {"where": [true]}})", "ax.fill_between: where size (1) does not match size (2)"},
        Refusal{R"({"on": "ax", "call": "fill_between", "args": [[1, 2], [1, 2], 1, 2, 2, 2], "kwargs": {"mode": "line"}})", "ax.fill_between: 'line' is not a valid value for mode; supported values are 'auto', 'quad', 'polygon'"},
        Refusal{R"({"on": "ax", "call": "plot_surface", "args": [[0, 1], [0, 1], [[0, 1], [1, 2]]]})", "ax.plot_surface: 'list' object has no attribute 'ndim'"},
        Refusal{R"({"on": "ax", "call": "plot_wireframe", "args": [[0, 1], [0, 1], {"$array": {"dtype": "float64", "data": [[0, 1], [1, 2]]}}], "kwargs": {"rstride": 0, "cstride": 0}})", "ax.plot_wireframe: Either rstride or cstride must be non zero"},
        Refusal{R"({"on": "ax", "call": "plot_surface", "args": [[0, 1], [0, 1], {"$array": {"dtype": "float64", "data": [[0, 1], [1, 2]]}}], "kwargs": {"rstride": 1, "rcount": 1}})", "ax.plot_surface: Cannot specify both stride and count arguments"},
        Refusal{R"({"on": "ax", "call": "add_collection3d", "args": [3]})", "ax.add_collection3d: the collection must be one the figure file made (a {\"$ref\": name})"},
        Refusal{R"({"on": "art3d", "call": "Poly3DCollection", "args": [[[[0, 0, 0], [1, 0, 0], [1, 1, 1]]]], "kwargs": {"shade": true}})", "art3d.Poly3DCollection: You must provide facecolors, edgecolors, or both for shade to work."},
        Refusal{R"({"on": "art3d", "call": "Poly3DCollection", "args": [[[0, 0, 0], [1, 0, 0], [1, 1, 1]]]})", "art3d.Poly3DCollection: verts must be a list of (N, 3) array-like"},
        Refusal{R"({"on": "art3d", "call": "Poly3DCollection", "args": [[[[0, 0, 0], [1, 0, 0], [1, 1, 1]]]], "kwargs": {"edgecolors": "face"}})", "art3d.Poly3DCollection: 'NoneType' object has no attribute 'get_proj'"},
        Refusal{R"({"on": "ax", "call": "plot", "args": [[0, 1e308], [0, -1e308], [0, 1]]})", "arange: cannot compute length"},
        Refusal{R"({"on": "ax", "call": "set_xlim", "args": [-1e308, 1e308]})", "Axis limits cannot be NaN or Inf"},
        Refusal{R"({"on": "ax", "call": "contour", "args": [[0, 1], [0, 1], {"$array": {"dtype": "float64", "data": [[0, 1], [1, 2]]}}, [1]], "kwargs": {"extend3d": true}})", "ax.contour: index 1 is out of bounds for axis 0 with size 1"},
        Refusal{R"({"on": "ax", "call": "contour", "args": [[0, 1], [0, 1], {"$array": {"dtype": "float64", "data": [[0, 1], [1, 2]]}}, [50, 60]], "kwargs": {"extend3d": true}})", "ax.contour: tuple index out of range"},
        Refusal{R"({"on": "ax", "call": "contour", "args": [[0, 1], [0, 1], {"$array": {"dtype": "float64", "data": [[0, 1], [1, 2]]}}], "kwargs": {"extend3d": true, "stride": 0}})", "ax.contour: stride must be above 0"},
        Refusal{R"({"on": "ax", "call": "contourf", "args": [[0, 1], [0, 1], {"$array": {"dtype": "float64", "data": [[0, 1], [1, 2]]}}], "kwargs": {"zdir": "w"}})", "ax.contourf: zdir must be 'x', 'y', 'z', '-x', '-y' or '-z'"},
        Refusal{R"({"on": "ax", "call": "bar", "args": [0, 1]})", "ax.bar: object of type 'int' has no len()"},
        Refusal{R"({"on": "ax", "call": "bar", "args": [[0, 1], [1, 2]], "kwargs": {"zs": [1, 2, 3]}})", "ax.bar: zs must be one height, or one for each bar"},
        Refusal{R"({"on": "ax", "call": "bar", "args": [[0, 1], [1, 2]], "kwargs": {"axlim_clip": true}}, {"on": "ax", "call": "set_xlim", "args": [0, 1]})", "float() argument must be a string or a real number, not 'zip'"},
        Refusal{R"({"on": "ax", "call": "bar3d", "args": [0, 0, 0, 1, 1]})", "ax.bar3d: missing a required argument: 'dz'"},
        Refusal{R"({"on": "ax", "call": "bar3d", "args": [[], [], [], 1, 1, 1]})", "ax.bar3d: zero-size array to reduction operation minimum which has no identity"},
        Refusal{R"({"on": "ax", "call": "voxels", "args": [[[[true]]]]})", "ax.voxels: 'list' object has no attribute 'ndim'"},
        Refusal{R"({"on": "ax", "call": "voxels", "args": [{"$array": {"dtype": "bool", "data": [[true, false]]}}]})", "ax.voxels: Argument filled must be 3-dimensional"},
        Refusal{R"({"on": "ax", "call": "voxels", "args": [{"$array": {"dtype": "bool", "data": [[[]]]}}]})", "ax.voxels: index 0 is out of bounds for axis 2 with size 0"},
        Refusal{R"({"on": "art3d", "call": "pathpatch_2d_to_3d", "args": [3]})", "art3d.pathpatch_2d_to_3d: the patch must be one the figure file made, and no arrow of the FancyArrowPatch kind"},
        Refusal{R"({"on": "ax", "call": "twinx"})", "ax.twinx: twinx on 3D axes is not supported yet"},
        Refusal{R"({"on": "ax", "call": "hist", "args": [[1, 2]]})", "ax.hist: hist on 3D axes is not supported yet"}));
#undef THREE

class PolarRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(PolarRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(GetParam().call).error, GetParam().error);
}

#define FIG R"({"call": "figure", "as": "fig"}, )"
#define POLAR R"({"call": "subplots", "kwargs": {"subplot_kw": {"$dict": {"projection": "polar"}}}, "as": ["fig", "ax"]}, )"
INSTANTIATE_TEST_SUITE_P(
    Engine, PolarRefusals,
    testing::Values(
        Refusal{FIG R"({"on": "fig", "call": "add_subplot", "kwargs": {"projection": "cubic"}})",
                "fig.add_subplot: Unknown projection 'cubic'"},
        Refusal{FIG R"({"on": "fig", "call": "add_subplot", "kwargs": {"projection": "rectilinear", "polar": true}})",
                "fig.add_subplot: polar=True, yet projection='rectilinear'. Only one of these arguments should be supplied."},
        Refusal{FIG R"({"on": "fig", "call": "add_axes", "args": [[0.1, 0.1, 0.8, 0.8]], "kwargs": {"projection": "mollweide"}})",
                "fig.add_axes: the projection 'mollweide' is not supported yet"},
        Refusal{R"({"call": "subplots", "kwargs": {"subplot_kw": {"$dict": {"projection": "aitoff"}}}})",
                "plt.subplots: the projection 'aitoff' is not supported yet"},
        Refusal{R"({"call": "subplots", "kwargs": {"subplot_kw": {"$dict": {"wobble": "red"}}}})",
                "plt.subplots: unsupported keyword wobble"},
        Refusal{R"({"call": "subplot", "args": [111], "kwargs": {"polar": "yes"}})", "plt.subplot: polar must be True or False"},
        Refusal{POLAR R"({"on": "ax", "call": "set_xscale", "args": ["log"]})",
                "ax.set_xscale: The xscale cannot be set on a polar plot"},
        Refusal{R"({"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": "set_theta_offset", "args": [1]})",
                "ax.set_theta_offset: 'Axes' object has no attribute 'set_theta_offset'"},
        Refusal{POLAR R"({"on": "ax", "call": "set_theta_direction", "args": ["up"]})",
                "ax.set_theta_direction: 'up' is not a valid value for direction; supported values are -1, 1, 'clockwise', "
                "'counterclockwise', 'anticlockwise'"},
        Refusal{POLAR R"({"on": "ax", "call": "set_theta_direction", "args": [2]})",
                "ax.set_theta_direction: 2 is not a valid value for direction; supported values are -1, 1, 'clockwise', "
                "'counterclockwise', 'anticlockwise'"},
        Refusal{POLAR R"({"on": "ax", "call": "set_theta_zero_location", "args": ["NNE"]})", "ax.set_theta_zero_location: 'NNE'"},
        Refusal{POLAR R"({"on": "ax", "call": "set_thetalim", "args": [0, 7]})",
                "ax.set_thetalim: The angle range must be less than a full circle"},
        Refusal{POLAR R"({"on": "ax", "call": "set_rlim", "args": [0], "kwargs": {"rmin": 1}})",
                "ax.set_rlim: Cannot supply both positional \"bottom\"argument and kwarg \"rmin\""},
        Refusal{POLAR R"({"on": "ax", "call": "set_rlim", "kwargs": {"top": 2, "rmax": 1}})",
                "ax.set_rlim: Cannot supply both positional \"top\"argument and kwarg \"rmax\""},
        Refusal{POLAR R"({"on": "ax", "call": "set_rgrids", "args": [[1, 2]], "kwargs": {"labels": ["a"]}})",
                "ax.set_rgrids: The number of FixedLocator locations (2), usually from a call to set_ticks, does not match the "
                "number of labels (1)."},
        Refusal{POLAR R"({"on": "ax", "call": "set_thetagrids", "args": [[0, 90]], "kwargs": {"colour": "red"}})",
                "ax.set_thetagrids: unsupported keyword colour"}));
#undef FIG
#undef POLAR

class TriRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(TriRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, TriRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "triplot", "args": [[0, 1, 2], [0, 1]]})",
                "axs[0].triplot: x and y must be equal-length 1D arrays, but found shapes (3,) and (2,)"},
        Refusal{R"({"on": "axs[0]", "call": "triplot", "args": [[0, 1], [0, 1]]})",
                "axs[0].triplot: x and y arrays must have a length of at least 3"},
        Refusal{R"({"on": "axs[0]", "call": "triplot", "args": [[0, 1, 2, 3], [0, 1, 2, 3]]})",
                "axs[0].triplot: Error in qhull Delaunay triangulation calculation: singular input data (exitcode=2); use python "
                "verbose option (-v) to see original qhull error."},
        Refusal{R"({"on": "axs[0]", "call": "triplot", "args": [[0, 1, 0], [0, 0, 1], [[0, 1, 3]]]})",
                "axs[0].triplot: triangles are indices into the points and must be in the range 0 <= i < 3 but found value 3"},
        Refusal{R"({"on": "axs[0]", "call": "triplot", "args": [[0, 1, 0], [0, 0, 1], [[0, 1, 2]]], "kwargs": {"mask": [true, false]}})",
                "axs[0].triplot: mask array must have same length as triangles array"},
        Refusal{R"({"on": "mtri", "call": "Delaunay", "args": []})", "mtri.Delaunay is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "tripcolor", "args": [[0, 1, 0], [0, 0, 1]]})",
                "axs[0].tripcolor: tripcolor() missing 1 required positional argument: 'c'; or 1 required keyword-only argument: 'facecolors'"},
        Refusal{R"({"on": "axs[0]", "call": "tripcolor", "args": [[0, 1, 0], [0, 0, 1], [1, 2]]})",
                "axs[0].tripcolor: The length of c must match either the number of points or the number of triangles"},
        Refusal{R"({"on": "axs[0]", "call": "tripcolor", "args": [[0, 1, 0], [0, 0, 1]], "kwargs": {"facecolors": [1, 2]}})",
                "axs[0].tripcolor: The length of facecolors must match the number of triangles"},
        Refusal{R"({"on": "axs[0]", "call": "tripcolor", "args": [[0, 1, 0], [0, 0, 1], [1, 2, 3]], "kwargs": {"shading": "smooth"}})",
                "axs[0].tripcolor: 'smooth' is not a valid value for shading; supported values are 'flat', 'gouraud'"},
        Refusal{R"({"on": "axs[0]", "call": "tripcolor", "args": [[0, 1, 0], [0, 0, 1]], "kwargs": {"facecolors": [1], "shading": "gouraud"}})",
                "axs[0].tripcolor: shading='gouraud' can only be used when the colors are specified at the points, not at the faces."},
        Refusal{R"({"on": "axs[0]", "call": "tricontour", "args": [[0, 1, 0, 1], [0, 0, 1, 1], [1, 2, 3]]})",
                "axs[0].tricontour: z array must have same length as triangulation x and y arrays"},
        Refusal{R"({"on": "axs[0]", "call": "tricontourf", "args": [[0, 1, 0, 1], [0, 0, 1, 1], [1, 2, {"$float": "nan"}, 3]]})",
                "axs[0].tricontourf: z array must not contain non-finite values within the triangulation"},
        Refusal{R"({"on": "axs[0]", "call": "tricontour", "args": [[0, 1, 0, 1], [0, 0, 1, 1], [1, 2, 3, 4]], "kwargs": {"corner_mask": true}})",
                "axs[0].tricontour: TriContourSet.set() got an unexpected keyword argument 'corner_mask'"}));

// fig.add_gridspec, gs[...] and subgridspec: matplotlib's errors
class GridSpecRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(GridSpecRefusals, NameTheCallAndTheReason) {
    const std::string grid = R"({"call": "figure", "as": "fig"}, {"on": "fig", "call": "add_gridspec", "args": [2, 3], "as": "gs"},)";
    EXPECT_EQ(draw(grid + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, GridSpecRefusals,
    testing::Values(
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [0]})", "fig.add_gridspec: Number of rows must be a positive integer, not 0"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [1.5]})", "fig.add_gridspec: Number of rows must be a positive integer, not 1.5"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [2, 0]})", "fig.add_gridspec: Number of columns must be a positive integer, not 0"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [2, 2], "kwargs": {"foo": 1}})",
                "fig.add_gridspec: GridSpec.__init__() got an unexpected keyword argument 'foo'"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [2, 2], "kwargs": {"width_ratios": [1]}})",
                "fig.add_gridspec: Expected the given number of width ratios to match the number of columns of the grid"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [2, 2], "kwargs": {"height_ratios": [1, 2, 3]}})",
                "fig.add_gridspec: Expected the given number of height ratios to match the number of rows of the grid"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [2, 2, 3]})",
                "fig.add_gridspec: FigureBase.add_gridspec() takes from 1 to 3 positional arguments but 4 were given"},
        Refusal{R"({"on": "fig", "call": "add_gridspec", "args": [2, 2], "kwargs": {"left": 0.9, "right": 0.1}, "as": "g2"},
                   {"on": "fig", "call": "add_subplot", "args": [{"$ref": "g2[0]"}]})", "fig.add_subplot: left cannot be >= right"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[6]"}]})",
                "fig.add_subplot: index 6 is out of bounds for GridSpec with size 6"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[-7]"}]})",
                "fig.add_subplot: index -7 is out of bounds for GridSpec with size 6"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[0, 3]"}]})",
                "fig.add_subplot: index 3 is out of bounds for axis 1 with size 3"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[-3, 0]"}]})",
                "fig.add_subplot: index -3 is out of bounds for axis 0 with size 2"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[1:1, 0]"}]})",
                "fig.add_subplot: GridSpec slice would result in no space allocated for subplot"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[::-1]"}]})",
                "fig.add_subplot: GridSpec slice would result in no space allocated for subplot"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[0, 5:]"}]})",
                "fig.add_subplot: GridSpec slice would result in no space allocated for subplot"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[0, 0, 0]"}]})", "fig.add_subplot: Unrecognized subplot spec"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[0,]"}]})", "fig.add_subplot: Unrecognized subplot spec"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[::0]"}]})", "fig.add_subplot: slice step cannot be zero"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[01]"}]})",
                "fig.add_subplot: the subscript [01] is not one of integers and slices that is supported yet"},
        Refusal{R"({"on": "fig", "call": "add_subplot", "args": [{"$ref": "gs[1 2]"}]})",
                "fig.add_subplot: the subscript [1 2] is not one of integers and slices that is supported yet"},
        Refusal{R"({"call": "subplot", "args": [{"$ref": "gs[2, 0]"}]})", "plt.subplot: index 2 is out of bounds for axis 0 with size 2"},
        Refusal{R"({"on": "gs[0]", "call": "subgridspec"})",
                "gs[0].subgridspec: SubplotSpec.subgridspec() missing 2 required positional arguments: 'nrows' and 'ncols'"},
        Refusal{R"({"on": "gs[0]", "call": "subgridspec", "args": [2]})",
                "gs[0].subgridspec: SubplotSpec.subgridspec() missing 1 required positional argument: 'ncols'"},
        Refusal{R"({"on": "gs[0]", "call": "subgridspec", "args": [2, 2], "kwargs": {"left": 0.1}})",
                "gs[0].subgridspec: GridSpecFromSubplotSpec.__init__() got an unexpected keyword argument 'left'"},
        Refusal{R"({"on": "gs[0]", "call": "subgridspec", "args": [0, 2]})", "gs[0].subgridspec: Number of rows must be a positive integer, not 0"},
        Refusal{R"({"on": "gs[0]", "call": "subgridspec", "args": [2, 2, 0.1]})",
                "gs[0].subgridspec: SubplotSpec.subgridspec() takes 3 positional arguments but 4 were given"},
        Refusal{R"({"on": "gs[0]", "call": "subgridspec", "args": [2, 2], "kwargs": {"width_ratios": [1, 2, 3]}})",
                "gs[0].subgridspec: Expected the given number of width ratios to match the number of columns of the grid"},
        Refusal{R"({"on": "gs[9]", "call": "subgridspec", "args": [2, 2]})", "gs[9].subgridspec: index 9 is out of bounds for GridSpec with size 6"},
        Refusal{R"({"on": "gs[0, 0]", "call": "get_position"})", "unsupported call: gs[0, 0].get_position"},
        Refusal{R"({"on": "gs", "call": "subplots"})", "unsupported call: gs.subplots"}));

// fig.subfigures, fig.subplots and the calls on subfigures: matplotlib's errors, and what is not supported yet
class SubfigureRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(SubfigureRefusals, NameTheCallAndTheReason) {
    const std::string two = R"({"call": "figure", "as": "fig"}, {"on": "fig", "call": "subfigures", "args": [1, 2], "as": "sf"},)";
    EXPECT_EQ(draw(two + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, SubfigureRefusals,
    testing::Values(
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [0]})", "fig.subfigures: Number of rows must be a positive integer, not 0"},
        Refusal{R"({"on": "sf[0]", "call": "subfigures", "args": [1, 0]})", "sf[0].subfigures: Number of columns must be a positive integer, not 0"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 2], "kwargs": {"width_ratios": [1]}})",
                "fig.subfigures: Expected the given number of width ratios to match the number of columns of the grid"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [2, 1], "kwargs": {"height_ratios": [1, 2, 3]}})",
                "fig.subfigures: Expected the given number of height ratios to match the number of rows of the grid"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 2], "kwargs": {"squeeze": 1}})", "fig.subfigures: squeeze must be True or False"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 2], "kwargs": {"foo": 1}})",
                "fig.subfigures: the subfigure property foo is not supported yet"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 2], "kwargs": {"facecolor": "nocolour"}})",
                "fig.subfigures: bad facecolor 'nocolour'"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 2], "kwargs": {"frameon": 1}})", "fig.subfigures: frameon must be True or False"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 2], "kwargs": {"wspace": 0.1}, "as": ["a", "b", "c"]})",
                "fig.subfigures: not enough values to unpack (expected 3, got 2)"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [1, 3], "as": ["a", "b"]})", "fig.subfigures: too many values to unpack (expected 2)"},
        Refusal{R"({"on": "fig", "call": "subfigures", "args": [2, 2], "as": ["a", "b", "c", "d"]})",
                "fig.subfigures: only a 1-d array of subfigures can be unpacked into names"},
        Refusal{R"({"on": "sf[1]", "call": "subplots", "args": [1, 2], "kwargs": {"figsize": [3, 3]}})",
                "sf[1].subplots: FigureBase.subplots() got an unexpected keyword argument 'figsize'"},
        Refusal{R"({"on": "sf[1]", "call": "subplots", "args": [1, 2, 3]})",
                "sf[1].subplots: too many positional arguments"},
        Refusal{R"({"call": "subplots", "args": [1, 2, 3]})", "plt.subplots: too many positional arguments"},
        Refusal{R"({"on": "sf[0]", "call": "subplots_adjust", "kwargs": {"left": 0.2}})", "unsupported call on a subfigure: sf[0].subplots_adjust"},
        Refusal{R"({"on": "sf[0]", "call": "colorbar"})", "sf[0].colorbar: missing 1 required positional argument: 'mappable'"},
        Refusal{R"({"on": "sf[2]", "call": "suptitle", "args": ["x"]})", "unsupported call: sf[2].suptitle"},
        Refusal{R"({"on": "sf[0]", "call": "add_subplot"}, {"on": "fig", "call": "set_layout_engine", "args": ["tight"]})",
                "the tight layout of subfigures is not supported yet"},
        Refusal{R"({"on": "fig", "call": "set_layout_engine", "args": ["tight"]}, {"on": "fig", "call": "subfigures", "args": [2]})",
                "fig.subfigures: subfigures with the tight layout are not supported yet"},
        Refusal{R"({"on": "sf[0]", "call": "add_subplot"}, {"on": "fig", "call": "tight_layout"})",
                "fig.tight_layout: the tight layout of subfigures is not supported yet"}));

// subplot_mosaic: matplotlib's errors (the layouts shown as NumPy shows object arrays)
class MosaicRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(MosaicRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, MosaicRefusals,
    testing::Values(
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB;BA"], "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: While trying to layout\narray([['A', 'B'],\n       ['B', 'A']], dtype=object)\n"
                "we found that the label 'B' specifies a non-rectangular or non-contiguous area."},
        Refusal{R"({"call": "subplot_mosaic", "args": [[[1, 2], [2, 1]]], "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: While trying to layout\narray([[1, 2],\n       [2, 1]], dtype=object)\n"
                "we found that the label 2 specifies a non-rectangular or non-contiguous area."},
        Refusal{R"({"call": "subplot_mosaic", "args": [[["A", "B"], ["C"]]], "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: All of the rows must be the same length, however the first row (['A', 'B']) has length 2 and row 1 "
                "(['C']) has length 1."},
        Refusal{R"({"call": "subplot_mosaic", "args": [["AB", "CD"]], "as": ["fig", "axd"]})", "plt.subplot_mosaic: List mosaic specification must be 2D"},
        Refusal{R"({"call": "subplot_mosaic", "args": [[["A"], 3]], "as": ["fig", "axd"]})", "plt.subplot_mosaic: object of type 'int' has no len()"},
        Refusal{R"({"call": "subplot_mosaic", "args": [5], "as": ["fig", "axd"]})", "plt.subplot_mosaic: cannot unpack non-iterable int object"},
        Refusal{R"({"call": "subplot_mosaic", "args": [[["A", [["B", "A"]]]]], "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: There are duplicate keys {'A'} between the outer layout\narray([['A', list([['B', 'A']])]], dtype=object)\n"
                "and the nested layout\n[['B' 'A']]"},
        Refusal{R"({"call": "subplot_mosaic", "args": [[[[["B", "C"]], "B"]]], "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: There are duplicate keys B in the layout\narray([[list([['B', 'C']]), 'B']], dtype=object)"},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"per_subplot_kw": {"$dict": {"Z": {"$dict": {}}}}}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: The keys {'Z'} are in *per_subplot_kw* but not in the mosaic."},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"per_subplot_kw": {"$dict": {"AB": {"$dict": {}}, "A": {"$dict": {}}}}}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: The key 'A' appears multiple times."},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"sharex": "yes"}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: 'sharex' must be an instance of bool, not a str"},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"sharey": null}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: 'sharey' must be an instance of bool, not a None"},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"width_ratios": [1], "gridspec_kw": {"$dict": {"width_ratios": [1, 2]}}}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: 'width_ratios' must not be defined both as parameter and as key in 'gridspec_kw'"},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"height_ratios": [1, 2]}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: Expected the given number of height ratios to match the number of rows of the grid"},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"gridspec_kw": {"$dict": {"foo": 1}}}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: GridSpec.__init__() got an unexpected keyword argument 'foo'"},
        Refusal{R"({"call": "subplot_mosaic", "args": ["AB"], "kwargs": {"gridspec_kw": {"$dict": {"left": 0.9, "right": 0.2}}}, "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: left cannot be >= right"},
        Refusal{R"({"call": "figure", "as": ["fig"]}, {"on": "fig", "call": "subplot_mosaic", "args": ["AB"], "kwargs": {"figsize": [2, 2]}, "as": ["axd"]})",
                "fig.subplot_mosaic: FigureBase.subplot_mosaic() got an unexpected keyword argument 'figsize'"},
        Refusal{R"({"call": "subplot_mosaic", "args": [[[1.5]]], "as": ["fig", "axd"]})",
                "plt.subplot_mosaic: labels other than strings and integers are not supported yet"}));

// axis(...): matplotlib's errors
class AxisOptionRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(AxisOptionRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, AxisOptionRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "axis", "args": ["Bogus"]})", "axs[0].axis: Unrecognized string 'bogus' to axis; try 'on' or 'off'"},
        Refusal{R"({"on": "axs[0]", "call": "axis", "args": [[0, 1, 2]]})",
                "axs[0].axis: The first argument to axis() must be an iterable of the form [xmin, xmax, ymin, ymax]"},
        Refusal{R"({"on": "axs[0]", "call": "axis", "args": [3]})", "axs[0].axis: object of type 'int' has no len()"},
        Refusal{R"({"on": "axs[0]", "call": "axis", "kwargs": {"xmin": 0, "zmin": 1}})", "axs[0].axis: axis() got an unexpected keyword argument 'zmin'"},
        Refusal{R"({"on": "axs[0]", "call": "axis", "args": ["on"], "kwargs": {"xmin": 1}})",
                "axs[0].axis: axis() got an unexpected keyword argument 'xmin'"},
        Refusal{R"({"call": "subplot", "kwargs": {"projection": "polar"}, "as": ["ax"]}, {"on": "ax", "call": "axis", "args": ["equal"]})",
                "ax.axis: Cannot set Axes adjustable to 'datalim' for Axes which override 'get_data_ratio'"},
        Refusal{R"({"on": "axs[0]", "call": "set_xlim", "args": [0, 1], "kwargs": {"auto": "yes"}})",
                "axs[0].set_xlim: auto must be True, False or None"}));

// margins, set_xmargin / set_ymargin and locator_params: matplotlib's errors
class MarginRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(MarginRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, MarginRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "margins", "args": [0.1], "kwargs": {"x": 0.2}})",
                "axs[0].margins: Cannot pass both positional and keyword arguments for x and/or y."},
        Refusal{R"({"on": "axs[0]", "call": "margins", "args": [0.1, 0.2, 0.3]})",
                "axs[0].margins: Must pass a single positional argument for all margins, or one for each margin (x, y)."},
        Refusal{R"({"on": "axs[0]", "call": "margins", "kwargs": {"y": -1}})", "axs[0].margins: margin must be greater than -0.5"},
        Refusal{R"({"on": "axs[0]", "call": "margins", "kwargs": {"z": 1}})",
                "axs[0].margins: _AxesBase.margins() got an unexpected keyword argument 'z'"},
        Refusal{R"({"on": "axs[0]", "call": "set_xmargin", "args": [-0.5]})", "axs[0].set_xmargin: margin must be greater than -0.5"},
        Refusal{R"({"on": "axs[0]", "call": "locator_params", "kwargs": {"axis": "z"}})",
                "axs[0].locator_params: 'z' is not a valid value for axis. Supported values are 'x', 'y', 'both'"},
        Refusal{R"({"on": "axs[0]", "call": "locator_params", "kwargs": {"foo": 1}})",
                "axs[0].locator_params: set_params() got an unexpected keyword argument 'foo'"},
        Refusal{R"({"on": "axs[0]", "call": "locator_params", "kwargs": {"prune": "middle"}})",
                "axs[0].locator_params: 'middle' is not a valid value for prune. Supported values are 'upper', 'lower', 'both', None"},
        Refusal{R"({"on": "axs[0]", "call": "locator_params", "kwargs": {"steps": [2, 1]}})",
                "axs[0].locator_params: steps argument must be an increasing sequence of numbers between 1 and 10 inclusive"},
        Refusal{R"({"on": "axs[0]", "call": "locator_params", "kwargs": {"steps": [0.5, 2]}})",
                "axs[0].locator_params: steps argument must be an increasing sequence of numbers between 1 and 10 inclusive"},
        Refusal{R"({"on": "axs[0]", "call": "set_xticks", "args": [[1, 2, 3]]}, {"on": "axs[0]", "call": "locator_params", "kwargs": {"axis": "x", "steps": [1, 2]}})",
                "axs[0].locator_params: FixedLocator.set_params() got an unexpected keyword argument 'steps'"},
        Refusal{R"({"on": "axs[0]", "call": "set_yscale", "args": ["log"]}, {"on": "axs[0]", "call": "locator_params", "kwargs": {"axis": "y", "nbins": 4}})",
                "axs[0].locator_params: set_params() got an unexpected keyword argument 'nbins'"}));

// psd, csd, cohere, the single spectra and specgram: matplotlib's errors, and what is not done yet
class SpectralRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(SpectralRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, SpectralRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 16, "noverlap": 16}})",
                "axs[0].psd: noverlap must be less than NFFT"},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 0}})", "axs[0].psd: noverlap must be less than NFFT"},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 16, "pad_to": 0}})",
                "axs[0].psd: Invalid number of FFT data points (0) specified."},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 2, "window": [1, 1]}})",
                "axs[0].psd: 'list' object has no attribute 'reshape'"},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 4, "window": {"$array": {"dtype": "float64", "data": [1, 1]}}}})",
                "axs[0].psd: The window length must match the data's first dimension"},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"window": {"$func": "np.mean"}}})",
                "axs[0].psd: window must be mlab.window_hanning, mlab.window_none or an array of numbers ({\"$array\": ...})"},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "kwargs": {"sides": "both"}})",
                "axs[0].psd: 'both' is not a valid value for sides. Supported values are 'default', 'onesided', 'twosided'"},
        Refusal{R"({"on": "axs[0]", "call": "csd", "args": [[1, 2, 3, 4], [1, 2, 3, 4]], "kwargs": {"detrend": "quadratic"}})",
                "axs[0].csd: detrend must be mlab.detrend_none, mlab.detrend_mean, mlab.detrend_linear or a name of one"},
        Refusal{R"({"on": "axs[0]", "call": "acorr", "args": [[1, 2, 3, 4]], "kwargs": {"detrend": "mean"}})",
                "axs[0].acorr: detrend must be mlab.detrend_none, mlab.detrend_mean or mlab.detrend_linear ({\"$func\": ...})"},
        Refusal{R"({"on": "axs[0]", "call": "csd", "args": [[1, 2, 3, 4]]})", "axs[0].csd: missing 1 required positional argument: 'y'"},
        Refusal{R"({"on": "axs[0]", "call": "cohere", "args": [[1, 2, 3, 4], [1, 2, 3, 4]], "kwargs": {"NFFT": 4}})",
                "axs[0].cohere: Coherence is calculated by averaging over *NFFT* length segments.  Your signal is too short for your choice of *NFFT*."},
        Refusal{R"({"on": "axs[0]", "call": "magnitude_spectrum", "args": [[1, 2, 3, 4]], "kwargs": {"scale": "log"}})",
                "axs[0].magnitude_spectrum: 'log' is not a valid value for scale. Supported values are None, 'default', 'linear', 'dB'"},
        Refusal{R"({"on": "axs[0]", "call": "specgram", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 4, "noverlap": 2, "mode": "complex"}})",
                "axs[0].specgram: Cannot plot a complex specgram"},
        Refusal{R"({"on": "axs[0]", "call": "specgram", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 4, "noverlap": 2, "mode": "angle", "scale": "dB"}})",
                "axs[0].specgram: Cannot use dB scale with angle or phase mode"},
        Refusal{R"({"on": "axs[0]", "call": "specgram", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 4, "noverlap": 2, "scale": "log"}})",
                "axs[0].specgram: Unknown scale 'log'"},
        Refusal{R"({"on": "axs[0]", "call": "specgram", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 4, "noverlap": 2, "mode": "bogus"}})",
                "axs[0].specgram: 'bogus' is not a valid value for mode."},
        Refusal{R"({"on": "axs[0]", "call": "specgram", "args": [[1, 2, 3, 4]], "kwargs": {"NFFT": 4, "noverlap": 2, "origin": "lower"}})",
                "axs[0].specgram: specgram() got an unexpected keyword argument 'origin'"},
        Refusal{R"({"on": "axs[0]", "call": "psd", "args": [[1, 2, 3, 4]], "as": ["p"]})", "axs[0].psd: naming the result is not supported yet"},
        Refusal{R"({"on": "axs[0]", "call": "hexbin", "args": [[1, 2], [1, 2]], "kwargs": {"C": [1, 2], "reduce_C_function": {"$func": "mlab.window_none"}}})",
                "axs[0].hexbin: reduce_C_function must be np.mean, np.sum, np.max, np.min, np.median or len"}));

class BrokenBarhRefusals : public testing::TestWithParam<Refusal> {};

TEST_P(BrokenBarhRefusals, NameTheCallAndTheReason) {
    EXPECT_EQ(draw(kSubplots + GetParam().call).error, GetParam().error);
}

INSTANTIATE_TEST_SUITE_P(
    Engine, BrokenBarhRefusals,
    testing::Values(
        Refusal{R"({"on": "axs[0]", "call": "broken_barh", "args": [[[1, 2]], [0, 1]], "kwargs": {"align": "middle"}})",
                "axs[0].broken_barh: 'middle' is not a valid value for align; supported values are 'bottom', 'center', 'top'"},
        Refusal{R"({"on": "axs[0]", "call": "broken_barh", "args": [[[1, 2, 3]], [0, 1]]})",
                "axs[0].broken_barh: each range in xrange must be a sequence with two elements (i.e. xrange must be an (N, 2) array)"},
        Refusal{R"({"on": "axs[0]", "call": "axline", "args": [[0, 0]]})", "axs[0].axline: Exactly one of 'xy2' and 'slope' must be given"},
        Refusal{R"({"on": "axs[0]", "call": "axline", "args": [[0, 0], [1, 1]], "kwargs": {"slope": 2}})",
                "axs[0].axline: Exactly one of 'xy2' and 'slope' must be given"},
        Refusal{R"({"on": "axs[0]", "call": "set_yscale", "args": ["log"]}, {"on": "axs[0]", "call": "axline", "args": [[1, 1]], "kwargs": {"slope": 2}})",
                "axs[0].axline: 'slope' cannot be used with non-linear scales"},
        Refusal{R"({"on": "axs[0]", "call": "axline", "args": [[1, 2], [1, 2]]})",
                "Cannot draw a line through two identical points (x=(np.float64(1.0), np.float64(1.0)), y=(np.float64(2.0), np.float64(2.0)))"},
        Refusal{R"({"on": "axs[0]", "call": "eventplot", "args": [[[1, 2], [3]]], "kwargs": {"lineoffsets": [1, 2, 3]}})",
                "axs[0].eventplot: lineoffsets and positions are unequal sized sequences"},
        Refusal{R"({"on": "axs[0]", "call": "eventplot", "args": [[1, 2]], "kwargs": {"linelengths": []}})",
                "axs[0].eventplot: linelengths cannot be empty"},
        Refusal{R"({"on": "axs[0]", "call": "eventplot", "args": [[1, 2]], "kwargs": {"orientation": "diagonal"}})",
                "axs[0].eventplot: 'diagonal' is not a valid value for orientation; supported values are 'horizontal', 'vertical'"},
        Refusal{R"({"on": "axs[0]", "call": "table", "kwargs": {"loc": "bottom"}})",
                "axs[0].table: At least one argument from \"cellColours\" or \"cellText\" must be provided to create a table."},
        Refusal{R"({"on": "axs[0]", "call": "table", "kwargs": {"cellText": [["a", "b"], ["c"]]}})",
                "axs[0].table: Each row in 'cellText' must have 2 columns"},
        Refusal{R"({"on": "axs[0]", "call": "table", "kwargs": {"cellText": [["a"]], "rowLabels": ["x", "y"]}})",
                "axs[0].table: 'rowLabels' must be of length 1"},
        Refusal{R"({"on": "axs[0]", "call": "table", "kwargs": {"cellText": [["a"]], "loc": "middle"}})",
                "axs[0].table: Unrecognized location 'middle'. Valid locations are\n\tbest\n\tupper right\n\tupper left\n\tlower left\n\t"
                "lower right\n\tcenter left\n\tcenter right\n\tlower center\n\tupper center\n\tcenter\n\ttop right\n\ttop left\n\t"
                "bottom left\n\tbottom right\n\tright\n\tleft\n\ttop\n\tbottom"}));

// The rcParams changed between calls: what these calls refuse, with matplotlib's words where it has them
TEST(PlacementCalls, RcCallsSayWhatTheyCannotTake) {
    const auto error = [](const std::string& call) { return draw(kSubplots + call).error; };
    EXPECT_EQ(error(R"({"call": "rc", "args": ["lines"], "kwargs": {"width": 2}})"),
              "plt.rc: Unrecognized key \"lines.width\" for group \"lines\" and name \"width\"");
    EXPECT_EQ(error(R"({"call": "rc", "kwargs": {"lw": 2}})"), "plt.rc: group must be a name or several");
    EXPECT_EQ(error(R"({"call": "rc", "args": [["lines", 1]], "kwargs": {"lw": 2}})"), "plt.rc: group must be a name or several");
    EXPECT_NE(error(R"({"call": "rc", "args": ["lines"], "kwargs": {"lw": "wide"}})").find("plt.rc: "), std::string::npos);
    EXPECT_NE(error(R"({"call": "rcdefaults", "args": [1]})"), "");
    EXPECT_EQ(error(R"({"on": "plt.rcParams", "call": "update", "args": [3]})"), "plt.rcParams.update: rc must be a dict of rcParams");
    EXPECT_EQ(error(R"({"on": "plt.rcParams", "call": "clear"})"), "unsupported call: plt.rcParams.clear");
    EXPECT_EQ(error(R"({"on": "plt.style", "call": "reload_library"})"), "unsupported call: plt.style.reload_library");
    EXPECT_EQ(error(R"({"on": "plt.style", "call": "use"})"), "plt.style.use: takes a style");
    EXPECT_EQ(error(R"({"on": "plt.style", "call": "context", "args": ["ggplot", 1], "calls": []})"),
              "plt.style.context: after_reset must be True or False");
    EXPECT_NE(error(R"({"on": "plt.style", "call": "use", "args": ["no such style"]})").find("plt.style.use: "), std::string::npos);
    EXPECT_EQ(error(R"({"call": "rc_context", "kwargs": {"fname": "a"}, "calls": []})"),
              "plt.rc_context: takes one argument, rc (files are not read)");
    // a marker no line can take, set for the lines to come
    EXPECT_NE(error(R"({"call": "rc", "args": ["lines"], "kwargs": {"marker": "nothing"}})").find("lines.marker"), std::string::npos);
    // an error within a block is that call's
    EXPECT_EQ(error(R"({"call": "rc_context", "calls": [{"call": "clim", "args": [0, 1]}]})"),
              "plt.clim: You must first define an image, e.g., with imshow");
}

// Calls on the artists that calls return: what cannot be named, found or set says why.
TEST(ArtistCalls, SayWhatTheyCannotDo) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string line = R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "as": "l"},)";
    EXPECT_EQ(error(line + R"({"on": "l[1]", "call": "set_color", "args": ["r"]})"), "l[1]: list index out of range");
    EXPECT_EQ(error(line + R"({"on": "l", "call": "set_color", "args": ["r"]})"), "unsupported call: l.set_color");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set_colour", "args": ["r"]})"), "l[0].set_colour: unsupported keyword colour");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set_color", "args": [null]})"), "l[0].set_color: color cannot be None");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set_color", "kwargs": {"color": "r"}})"), "l[0].set_color: give it one value, by position");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set", "kwargs": {"lw": 1, "linewidth": 2}})"),
              "l[0].set: linewidth is given twice (it is an alias of linewidth)");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set_xdata", "args": [[1, 2, 3]]})"),
              "the x and y values set on a line must have as many points (3 and 2 do not match)");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "remove"}, {"on": "l[0]", "call": "remove"})"),
              "l[0].remove: cannot remove artist (it is no longer in the figure, or is part of an Axes)");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "as": ["a", "b"]})"),
              "axs[0].plot: not enough values to unpack (expected 2, got 1)");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "axhline", "args": [1], "as": ["a", "b"]})"), "axs[0].axhline returns one object: name it once");
    EXPECT_EQ(error(R"({"on": "axs[0].title", "call": "remove"})"),
              "axs[0].title.remove: cannot remove artist (it is no longer in the figure, or is part of an Axes)");
    EXPECT_EQ(error(R"({"on": "axs[0].spines", "call": "set_visible", "args": [false]})"), "unsupported call: axs[0].spines.set_visible");
}

// plt.setp takes pairs, keywords, or both; the values of an image follow the colorbar it already has.
TEST(ArtistCalls, SetpAndColorbars) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string line = R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "as": "l"},)";
    EXPECT_EQ(error(line + R"({"call": "setp", "args": [{"$ref": "l"}, "color"]})"),
              "plt.setp: listing the properties is not supported: give a name and a value");
    EXPECT_EQ(error(line + R"({"call": "setp", "args": [{"$ref": "l"}, "color", "r", "lw"]})"), "plt.setp: The set args must be string, value pairs");
    EXPECT_EQ(error(line + R"({"call": "setp", "args": [3], "kwargs": {"color": "r"}})"),
              "plt.setp: give an artist of the figure file ({\"$ref\": name}) or a list of them");
    const std::string image = R"({"on": "axs[0]", "call": "imshow", "args": [[[1, 2]]], "as": "im"}, {"on": "fig", "call": "colorbar", "args": [{"$ref": "im"}]},)";
    EXPECT_EQ(error(image + R"({"on": "im", "call": "set_norm", "args": ["log"]})"),
              "im.set_norm: another norm for what has a colorbar is not supported yet");
    EXPECT_EQ(error(image + R"({"on": "im", "call": "set_clim", "args": [0, 3]})"), "");
}

// Names outlive what they name: cleared Axes, replaced legends and figures leave no name of an artist that is gone.
TEST(ArtistCalls, NamesOutliveTheirArtists) {
    const std::string line = R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "as": "l"},)";
    EXPECT_EQ(draw(kSubplots + line + R"({"on": "axs[0]", "call": "cla"}, {"on": "l[0]", "call": "set_color", "args": ["r"]})").error, "");
    EXPECT_EQ(draw(kSubplots + line + R"({"on": "fig", "call": "clear"}, {"on": "l[0]", "call": "set_color", "args": ["r"]})").error, "");
    EXPECT_EQ(draw(kSubplots + line + R"({"call": "figure"}, {"on": "l[0]", "call": "set_color", "args": ["r"]})").error, "unsupported call: l[0].set_color");
}

// Clip paths, gaps between dashes, rotations of tick labels, shared aspects and flags of barbs: what is not one says why.
TEST(ArtistCalls, ClipPathsAndGaps) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string line = R"({"on": "axs[0]", "call": "plot", "args": [[1, 2], "--"], "as": "l"},)";
    const std::string path = R"({"on": "mpath", "call": "Path", "args": [[[0, 0], [1, 0], [1, 1]]], "as": "p"},)";
    EXPECT_EQ(error(line + path + R"({"on": "l[0]", "call": "set_clip_path", "args": [{"$ref": "p"}]})"), "l[0].set_clip_path: a path needs its transform");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set_clip_path", "args": [3]})"),
              "l[0].set_clip_path: Invalid arguments to set_clip_path: give it a patch, or a path and its transform");
    EXPECT_EQ(error(line + path + R"({"on": "l[0]", "call": "set_clip_path", "kwargs": {"path": {"$ref": "p"}, "transform": {"$ref": "axs[0].transAxes"}}})"), "");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "set_gapcolor", "args": ["no colour"]})"), "l[0].set_gapcolor: bad gapcolor");
    EXPECT_EQ(error(R"({"on": "mpatches", "call": "Circle", "args": [[0, 0]], "kwargs": {"edgegapcolor": "no colour"}, "as": "c"})"),
              "mpatches.Circle: edgegapcolor is not a colour");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "vlines", "args": [1, 0, 1], "kwargs": {"gapcolor": 3}})"), "axs[0].vlines: bad gapcolor");
    EXPECT_EQ(error(line + R"({"on": "l[0]", "call": "changed"})"), "unsupported call: l[0].changed");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "tick_params", "kwargs": {"labelrotation": "round"}})"),
              "axs[0].tick_params: 'round' is not a valid value for labelrotation. Supported values are 'auto', 'default'");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "tick_params", "kwargs": {"labelrotation": [1, 2, 3]}})"),
              "axs[0].tick_params: labelrotation must be an angle, a mode, or (mode, angle)");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "barbs", "args": [[1, 2], [3, 4]], "kwargs": {"flip_barb": [[true, 1]]}})"),
              "axs[0].barbs: flip_barb must be True, False or a list of them");
}

// An animated artist of the figure itself is left out of a save; one of an Axes is drawn.
TEST(ArtistCalls, AnimatedArtistsOfTheFigure) {
    const std::string text = R"({"on": "fig", "call": "text", "args": [0.5, 0.5, "moving"], "kwargs": {"animated": )";
    const auto without = draw(kSubplots.substr(0, kSubplots.size() - 1));
    ASSERT_EQ(without.error, "");
    EXPECT_EQ(draw(kSubplots + text + "true}}").trace, without.trace);
    EXPECT_NE(draw(kSubplots + text + "false}}").trace, without.trace);
}

// Calls on a named table, markers given as points, and dash sequences of contours: what is not one says why.
TEST(ArtistCalls, TablesPointMarkersAndContourDashes) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string table = R"({"on": "axs[0]", "call": "table", "args": [[["1", "2"]]], "as": "t"},)";
    EXPECT_EQ(error(table + R"({"on": "t", "call": "auto_set_font_size", "args": [false]})"), "");
    EXPECT_EQ(error(table + R"({"on": "t", "call": "set_fontsize", "args": ["huge"]})"), "t.set_fontsize: size must be a font size");
    EXPECT_EQ(error(table + R"({"on": "t", "call": "auto_set_column_width", "args": [0.5]})"), "t.auto_set_column_width: col must be an int or sequence of ints.");
    EXPECT_EQ(error(table + R"({"on": "t", "call": "auto_set_column_width", "args": [[]]})"), "t.auto_set_column_width: col must be an int or sequence of ints.");
    EXPECT_EQ(error(table + R"({"on": "t", "call": "scale", "args": [1]})"), "t.scale: give it xscale and yscale, two numbers");
    const std::string marker = R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "kwargs": {"marker": )";
    EXPECT_EQ(error(marker + "[[0, 0], [1, 1]]}}"), "");
    EXPECT_EQ(error(marker + "[[0, 0], [1]]}}"), "axs[0].plot: marker must be a string, a number from 0 to 11, (sides, style, angle) or a list of points");
    EXPECT_EQ(error(marker + "\"points: 0 0 1 1\"}}"), "axs[0].plot: Unrecognized marker style 'points: 0 0 1 1'");
    const std::string contour = R"({"on": "axs[0]", "call": "contour", "args": [[[1, 2], [3, 4]]], "kwargs": {)";
    EXPECT_EQ(error(contour + R"("linestyles": [[0, [1, 2]]]}})"), "");
    EXPECT_EQ(error(contour + R"("linestyles": [0, [1, 2]]}})"), "axs[0].contour: a line style must be a name or (offset, on-off sequence)");
    EXPECT_EQ(error(contour + R"("linestyles": 3}})"), "axs[0].contour: Unrecognized type for linestyles kwarg");
}

// add_subfigure, the columns plot draws, slices for markevery and rows given to scatter: what is not one says why.
TEST(ArtistCalls, SubfiguresOfCellsAndColumns) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string grid = R"({"call": "figure", "as": "f"}, {"on": "f", "call": "add_gridspec", "args": [2, 2], "as": "gs"},)";
    EXPECT_EQ(error(grid + R"({"on": "f", "call": "add_subfigure", "args": [{"$ref": "gs[0, :]"}]})"), "");
    EXPECT_EQ(error(grid + R"({"on": "f", "call": "add_subfigure", "args": [221]})"), "f.add_subfigure: give it cells of a named grid ({\"$ref\": \"gs[0, 1]\"})");
    EXPECT_EQ(error(grid + R"({"on": "f", "call": "add_subfigure", "args": [{"$ref": "gs[2, 0]"}]})"), "f.add_subfigure: index 2 is out of bounds for axis 0 with size 2");
    EXPECT_EQ(error(grid + R"({"on": "f", "call": "add_subfigure", "args": [{"$ref": "gs[0]"}], "kwargs": {"dpi": 3}})"),
              "f.add_subfigure: the subfigure property dpi is not supported yet");
    const std::string plot = R"({"on": "axs[0]", "call": "plot", "args": )";
    EXPECT_EQ(error(plot + "[[1, 2], [[1, 2], [3]]]}"), "axs[0].plot: x and y must be lists of numbers");
    EXPECT_EQ(error(plot + "[[[1, 2], [3, 4]], [[1, 2, 3], [4, 5, 6]]]}"), "axs[0].plot: x has 2 columns but y has 3 columns");
    EXPECT_EQ(error(plot + R"([[[1, 2], [3, 4]]], "kwargs": {"label": ["a"]}})"),
              "axs[0].plot: label must be scalar or have the same length as the input data, but found 1 for 2 datasets.");
    EXPECT_EQ(error(plot + R"([[1, 2]], "kwargs": {"markevery": {"$slice": [0, 2, 0]}, "marker": "o"}})"), "slice step cannot be zero");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "scatter", "args": [[[1, 2], [3, 4]], [1, 2, 3]]})"), "axs[0].scatter: x and y must be the same size");
}

// A name goes into the exported script: a word of Python cannot be one.
TEST(FigureFile, NamesAreNotPythonKeywords) {
    std::string why;
    EXPECT_FALSE(calculate_plot::model::parseFigure(R"({"version": 1, "calls": [{"call": "gca", "as": "in"}]})", &why));
    EXPECT_EQ(why, "\"as\" needs plain names, not in");
    EXPECT_TRUE(calculate_plot::model::parseFigure(R"({"version": 1, "calls": [{"call": "gca", "as": "inner"}]})", &why)) << why;
}

// contour of another set, and add_label_near: what they cannot take says why.
TEST(ArtistCalls, ContoursOfASetAndLabelsNearAPoint) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string set = R"({"on": "axs[0]", "call": "contourf", "args": [[[0, 1], [2, 3]]], "as": "cs"},)";
    const std::string of = set + R"({"on": "axs[0]", "call": "contour", "args": [{"$ref": "cs"})";
    EXPECT_EQ(error(of + "]}"), "");
    EXPECT_EQ(error(of + ", [1]]}"), "axs[0].contour: a contour set and nothing else, but levels= and the other keywords");
    EXPECT_EQ(error(of + R"(], "kwargs": {"levels": 4}})"), "axs[0].contour: levels must be a sequence of numbers with a contour set");
    EXPECT_EQ(error(of + R"(], "kwargs": {"norm": {"$new": "LogNorm"}}})").substr(0, 14), "axs[0].contour");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "tricontour", "args": [[0, 1, 0], [0, 0, 1], [1, 2, 3]], "as": "t"}, {"on": "axs[0]", "call": "contour", "args": [{"$ref": "t"}]})"),
              "axs[0].contour: contours of a set of a triangulation are not supported yet");
    const std::string lines = R"({"on": "axs[0]", "call": "contour", "args": [[[0, 1], [2, 3]]], "as": "cs"},)";
    EXPECT_EQ(error(lines + R"({"on": "cs", "call": "add_label_near", "args": [0, 0]})"), "cs.add_label_near: label the contour set first (clabel)");
    const std::string labelled = lines + R"({"on": "cs", "call": "clabel", "kwargs": {"manual": [[0.5, 0.5]]}}, {"on": "cs", "call": "add_label_near", "args": )";
    EXPECT_EQ(error(labelled + "[0.2, 0.3]}"), "");
    EXPECT_EQ(error(labelled + "[0.2]}"), "cs.add_label_near: x and y must be numbers");
    EXPECT_EQ(error(labelled + "[0.2, 0.3, true, 5, true]}"), "cs.add_label_near: transform must be None or False (others are not supported yet)");
}

// mpl.cm.ScalarMappable and locator= of contours: what they cannot take says why.
TEST(ArtistCalls, ScalarMappablesAndLevelLocators) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const std::string sm = R"({"on": "mpl.cm", "call": "ScalarMappable", "as": "sm"},)";
    EXPECT_EQ(error(sm + R"({"on": "fig", "call": "colorbar", "args": [{"$ref": "sm"}]})").substr(0, 71),
              "fig.colorbar: Unable to determine Axes to steal space for Colorbar. Eit");
    EXPECT_EQ(error(sm + R"({"on": "fig", "call": "colorbar", "args": [{"$ref": "sm"}], "kwargs": {"ax": {"$ref": "axs[0]"}}})"), "");
    EXPECT_EQ(error(sm + R"({"on": "sm", "call": "autoscale"})"), "sm.autoscale: You must first set_array for mappable");
    EXPECT_EQ(error(sm + R"({"on": "sm", "call": "set_alpha", "args": [1]})"), "unsupported call: sm.set_alpha");
    EXPECT_EQ(error(sm + R"({"on": "sm", "call": "set_norm", "args": ["log"]})"), "");
    EXPECT_EQ(error(R"({"on": "mpl.cm", "call": "ScalarMappable", "kwargs": {"norm": 3}})"), "mpl.cm.ScalarMappable: norm must be a norm the figure file made, or a scale name");
    const auto located = [&](const std::string& locator) {
        return error(R"({"on": "mticker", "call": ")" + locator + R"(", "as": "l"}, {"on": "axs[0]", "call": "contourf", "args": [[[1, 2], [3, 4]]], "kwargs": {"locator": {"$ref": "l"}}})");
    };
    EXPECT_EQ(located("LogLocator"), "");
    EXPECT_EQ(located("AutoLocator"), "");
    EXPECT_EQ(located("AutoMinorLocator"), "axs[0].contourf: this locator is not supported yet for the levels");
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "contourf", "args": [[[1, 2], [3, 4]]], "kwargs": {"locator": 3}})"),
              "axs[0].contourf: locator must be a locator the figure file made (mticker)");
}

// mpl.colorbar.Colorbar: what it cannot take says why.
TEST(ArtistCalls, ColorbarsMadeByTheirClass) {
    const auto error = [](const std::string& rest) { return draw(kSubplots + R"({"on": "mpl.colorbar", "call": "Colorbar", )" + rest + "}").error; };
    EXPECT_EQ(error(R"("args": [{"$ref": "axs[0]"}])"), "");
    EXPECT_EQ(error(R"("args": [])"), "mpl.colorbar.Colorbar: ax must be an Axes of the figure ({\"$ref\": name})");
    EXPECT_EQ(error(R"("args": [{"$ref": "axs[0]"}], "kwargs": {"shrink": 1})"), "mpl.colorbar.Colorbar: Colorbar.__init__() got an unexpected keyword argument 'shrink'");
    EXPECT_EQ(error(R"("args": [{"$ref": "axs[0]"}], "kwargs": {"norm": 3})"), "mpl.colorbar.Colorbar: norm must be a norm the figure file made, or a scale name");
    EXPECT_EQ(error(R"("args": [{"$ref": "axs[0]"}, {"$ref": "axs[1]"}])").substr(0, 58), "mpl.colorbar.Colorbar: the mappable must be an image or a ");
}

// mlines.Line2D and Axes.add_line: what they cannot take says why.
TEST(ArtistCalls, LinesMadeByTheirConstructor) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const auto made = [&](const std::string& rest) { return error(R"({"on": "mlines", "call": "Line2D", "as": "l", )" + rest + "}"); };
    EXPECT_EQ(made(R"("args": [[0], [1]])"), "");
    EXPECT_EQ(made(R"("args": [0, 1])"), "mlines.Line2D: xdata must be a sequence");
    EXPECT_EQ(made(R"("args": [[0]])"), "mlines.Line2D: missing required argument 'ydata'");
    EXPECT_EQ(made(R"("args": [[0], [1]], "kwargs": {"colour": "r"})"), "mlines.Line2D: unsupported keyword colour");
    EXPECT_EQ(error(R"({"on": "mlines", "call": "VertexSelector"})"), "mlines.VertexSelector is not supported yet");
    const std::string line = R"({"on": "mlines", "call": "Line2D", "args": [[0, 1], [1, 2]], "as": "l"}, {"on": "axs[0]", "call": "add_line", "args": [{"$ref": "l"}]})";
    EXPECT_EQ(error(line), "");
    EXPECT_EQ(error(line + R"(, {"on": "axs[1]", "call": "add_line", "args": [{"$ref": "l"}]})"), "axs[1].add_line: l is in an Axes already (not supported yet)");
    const std::string alone = R"({"on": "mlines", "call": "Line2D", "args": [[0, 1], [0, 1]], "kwargs": {"marker": "o", "markevery": 0.1}, "as": "l"}, {"on": "fig", "call": "add_artist", "args": [{"$ref": "l"}]})";
    EXPECT_NE(error(alone).find("markevery is specified relative to the Axes size, but the line does not have an Axes as parent"), std::string::npos);
    EXPECT_EQ(error(R"({"on": "axs[0]", "call": "add_line", "args": [3]})"), "axs[0].add_line: the line must be one the figure file made (a {\"$ref\": name})");
}

// mtext.Text, and markers from tuples and paths: what they cannot take says why.
TEST(ArtistCalls, TextsMadeByTheirConstructorAndMarkerTuples) {
    const auto error = [](const std::string& calls) { return draw(kSubplots + calls).error; };
    const auto made = [&](const std::string& rest) { return error(R"({"on": "mtext", "call": "Text", "as": "t")" + rest + "}"); };
    EXPECT_EQ(made(""), "");
    EXPECT_EQ(made(R"(, "args": ["a"])"), "mtext.Text: x and y must be numbers");
    EXPECT_EQ(made(R"(, "args": [0, 0, "a", "b"])"), "mtext.Text: takes 3 positional arguments but 4 were given");
    EXPECT_EQ(made(R"(, "kwargs": {"colour": "r"})"), "mtext.Text: unsupported keyword colour");
    EXPECT_EQ(error(R"({"on": "mtext", "call": "Annotation"})"), "mtext.Annotation is not supported yet");
    const auto marker = [&](const std::string& m) { return error(R"({"on": "axs[0]", "call": "plot", "args": [[1, 2]], "kwargs": {"marker": )" + m + "}}"); };
    EXPECT_EQ(marker("[5, 1]"), "");
    const std::string kinds = "axs[0].plot: marker must be a string, a number from 0 to 11, (sides, style, angle) or a list of points";
    EXPECT_EQ(marker("[5, 3]"), kinds);
    EXPECT_EQ(marker("[0, 1]"), kinds);
    EXPECT_EQ(marker("[5.5, 1]"), kinds);
    EXPECT_EQ(marker(R"([5, 1, "a"])"), kinds);
    EXPECT_NE(marker(R"("tuple:5 1 0")").find("Unrecognized marker style"), std::string::npos);
    EXPECT_EQ(marker(R"({"$ref": "axs[1]"})"), kinds);
}

// ticker.IndexLocator goes by the data: without any, matplotlib's np.arange fails.
TEST(Tickers, IndexLocatorNeedsData) {
    const std::string locator = R"({"on": "mticker", "call": "IndexLocator", "args": [1, 0.5], "as": "l"}, {"on": "axs[0].yaxis", "call": "set_major_locator", "args": [{"$ref": "l"}]})";
    EXPECT_NE(draw(kSubplots + locator).error.find("Maximum allowed size exceeded"), std::string::npos);
    EXPECT_EQ(draw(kSubplots + R"({"on": "axs[0]", "call": "plot", "args": [[1, 5]]}, )" + locator).error, "");
}
