// The schema of the calls a figure file can make (calculate_plot::schema): matplotlib's parameters and
// properties, each with whether calculate-plot takes it.
#include "calculate-plot/calculate-plot.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <map>
#include <set>

using calculate_plot::support::Json;

namespace {

const std::string kFonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

const Json& schemaJson() {
    static const Json doc = *calculate_plot::support::parseJson(calculate_plot::schema(kFonts), nullptr);
    return doc;
}

// on.call.keyword -> supported (true, false or null)
std::map<std::string, Json> flags() {
    std::map<std::string, Json> out;
    for (const Json& call : schemaJson().find("calls")->items()) {
        for (const char* part : {"parameters", "properties"}) {
            const Json* list = call.find(part);
            if (!list) continue;
            for (const Json& e : list->items())
                out[call.find("on")->asString() + "." + call.find("call")->asString() + "." + e.find("name")->asString()] =
                    *e.find("supported");
        }
    }
    return out;
}

}  // namespace

TEST(Schema, EveryCallIsOneTheEngineMakes) {
    const auto& calls = schemaJson().find("calls")->items();
    EXPECT_EQ(calls.size(), 158u);
    for (const Json& call : calls)
        for (const Json& p : call.find("parameters")->items()) {
            if (p.find("required")) {
                EXPECT_TRUE(p.find("supported")->isBool() && p.find("supported")->asBool()) << call.find("call")->asString();
            }
        }
}

TEST(Schema, PropertiesSayWhetherTheyAreTaken) {
    const auto f = flags();
    const auto is = [&](const std::string& key, bool value) {
        const auto it = f.find(key);
        ASSERT_NE(it, f.end()) << key;
        EXPECT_TRUE(it->second.isBool() && it->second.asBool() == value) << key;
    };
    is("axes.plot.color", true);
    is("axes.plot.drawstyle", true);
    is("axes.hist.bins", true);
    is("axes.hist.weights", true);
    is("axes.hist.joinstyle", true);
    is("axes.plot.marker", true);
    is("axes.fill_between.hatch", true);
    is("axes.axhspan.hatch", true);
    is("axes.legend.shadow", true);
    is("axes.legend.ncols", true);
    is("axes.legend.mode", true);
    is("axes.legend.handleheight", true);
    is("axes.plot.gapcolor", true);
    is("axes.scatter.hatch", true);
    is("axes.scatter.plotnonfinite", false);
    is("axes.fill_between.linestyle", true);
    is("axes.fill.closed", true);
    is("axes.fill.hatch", true);
    is("axes.fill.capstyle", true);
    is("axes.annotate.textcoords", true);
    is("axes.annotate.annotation_clip", true);
    is("axes.bar_label.fmt", true);
    is("axes.bar_label.padding", true);
    is("axes.step.where", true);
    is("axes.stairs.baseline", true);
    is("axes.errorbar.lolims", true);
    is("axes.errorbar.uplims", true);
    is("axes.errorbar.xlolims", true);
    is("axes.errorbar.xuplims", true);
    is("axes.errorbar.errorevery", true);
    is("axes.errorbar.elinestyle", true);
    is("figure.colorbar.label", true);
    is("figure.colorbar.location", true);
    is("axes.clabel.fontsize", true);
    is("axes.table.cellText", true);
    is("axes.quiverkey.labelpos", true);
    is("polar.set_rmax.rmax", true);
    // of 3D axes, also where 2D ones have a call of the same name
    is("3d.plot_surface.rcount", true);
    is("3d.plot_surface.cmap", true);
    is("3d.scatter.depthshade", true);
    is("3d.contour.levels", true);
    is("3d.view_init.elev", true);
    is("3d.view_init.vertical_axis", true);
    is("3d.voxels.shade", true);
    is("3d.set_zlim.view_margin", false);
}

TEST(Schema, WhatCannotBeToldIsCounted) {
    // the counts move as calculate-plot grows: then look at the list and set them again
    int taken = 0, refused = 0, unknown = 0;
    std::string unknowns, takens, refuseds;
    for (const auto& [key, value] : flags()) {
        if (value.isNull()) ++unknown, unknowns += key + "\n";
        else if (value.asBool()) ++taken, takens += key + "\n";
        else ++refused, refuseds += key + "\n";
    }
    std::printf("schema: %d taken, %d not supported yet, %d not told\n", taken, refused, unknown);
    EXPECT_EQ(taken + refused + unknown, 2615);
    EXPECT_EQ(taken, 2256) << takens;
    EXPECT_EQ(refused, 134) << refuseds;
    EXPECT_EQ(unknown, 225) << unknowns;  // objects and dicts a figure file does not hold (data, fontdict, prop...)
}

// Each call says whether its data take dates ({"$datetime": ...}), as the engine answers a probe
TEST(Schema, CallsSayWhetherTheirDataTakeDates) {
    std::set<std::string> withDates;
    for (const Json& call : schemaJson().find("calls")->items()) {
        const Json* dates = call.find("dates");
        ASSERT_TRUE(dates && dates->isBool()) << call.find("call")->asString();
        if (dates->asBool()) withDates.insert(call.find("on")->asString() + "." + call.find("call")->asString());
    }
    EXPECT_EQ(withDates, (std::set<std::string>{
        "axes.axhline", "axes.axhspan", "axes.axvline", "axes.axvspan", "axes.bar", "axes.barh", "axes.errorbar", "axes.eventplot", "axes.fill",
        "axes.fill_between", "axes.fill_betweenx", "axes.hist", "axes.hlines", "axes.loglog", "axes.plot", "axes.scatter",
        "axes.semilogx", "axes.semilogy", "axes.set_xlim", "axes.set_ylim", "axes.stairs", "axes.step", "axes.vlines",
        "3d.set_zlim"}));
}

// What an editor fills with a column, an expression or typed values: the roles of each call that draws data, with the
// types of column the engine takes for each.
TEST(Schema, CallsSayTheRolesOfTheirData) {
    std::string without, roleless, untaken, all;
    for (const Json& call : schemaJson().find("calls")->items()) {
        const std::string on = call.find("on")->asString();
        if (on != "axes" && on != "3d") continue;
        const std::string name = (on == "3d" ? "3d." : "") + call.find("call")->asString();
        const Json* roles = call.find("roles");
        for (const Json& p : call.find("parameters")->items())
            if (p.find("name")->asString() == "data" && !roles) without += name + "\n";
        if (!roles) continue;
        if (roles->items().empty()) roleless += name + "\n";
        all += name + ":";
        for (const Json& r : roles->items()) {
            std::string takes;
            for (const Json& t : r.find("takes")->items()) takes += t.asString()[0];  // n(umber), t(ext or time), b(oolean)
            const std::string role = r.find("name")->asString();
            if (takes.empty() || (takes[0] != 'n' && role != "where" && role != "labels" && role != "tick_labels")) untaken += name + "." + role + " (" + takes + ")\n";
            EXPECT_TRUE(r.find("position") || r.find("keyword")) << name << "." << role;
            all += " " + role;
        }
        all += "\n";
    }
    EXPECT_EQ(without, "");
    EXPECT_EQ(roleless, "");
    EXPECT_EQ(untaken, "");
    EXPECT_NE(all.find("scatter: x y s c\n"), std::string::npos) << all;
    EXPECT_NE(all.find("contour: X Y Z\n"), std::string::npos) << all;
    EXPECT_NE(all.find("3d.scatter: xs ys zs s c\n"), std::string::npos) << all;
    EXPECT_NE(all.find("3d.quiver: X Y Z U V W\n"), std::string::npos) << all;
    EXPECT_NE(all.find("3d.plot_surface: X Y Z\n"), std::string::npos) << all;
}
