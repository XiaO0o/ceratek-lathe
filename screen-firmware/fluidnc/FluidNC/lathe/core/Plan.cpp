// See Plan.h.
#include "Plan.h"

#include <cmath>
#include <cstdio>

namespace lathe {

    std::string fixed(double value, int decimals) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "%.*f", decimals, value);
        std::string s = buf;
        if (s == "-0" || s.rfind("-0.", 0) == 0) {
            // "-0.000" -> "0.000": a value that rounds to zero has no sign
            bool all_zero = true;
            for (char c : s.substr(1)) {
                if (c != '0' && c != '.') {
                    all_zero = false;
                }
            }
            if (all_zero) {
                s = s.substr(1);
            }
        }
        return s;
    }

    std::string CutSettings::problem() const {
        if (!(max_pass_mm >= MIN_PASS_MM) || max_pass_mm > MAX_PASS_MM) {
            return "max_pass_mm must be from 0.01 to 10 mm";
        }
        if (!(switch_a_margin_mm >= 0) || switch_a_margin_mm > 10.0) {
            return "switch_a_margin_mm must be from 0 to 10 mm";
        }
        if (!(cut_feed_mm_per_min > 0)) {
            return "cut_feed_mm_per_min must be greater than zero";
        }
        if (!(jog_feed_mm_per_min > 0) || !(fast_feed_mm_per_min > 0)) {
            return "jog_feed_mm_per_min must be greater than zero";
        }
        if (!(travel_feed_mm_per_min > 0)) {
            return "travel_feed_mm_per_min must be greater than zero";
        }
        if (!(switch_a_feed_mm_per_min > 0)) {
            return "switch_a_feed_mm_per_min must be greater than zero";
        }
        if (!(calibration_return_feed_mm_per_min > 0)) {
            return "calibration_return_feed_mm_per_min must be greater than zero";
        }
        if (!(tube_rpm > 0)) {
            return "tube_rpm must be greater than zero";
        }
        if (y_toward_tube != 1 && y_toward_tube != -1) {
            return "y_toward_tube must be 1 or -1";
        }
        if (z_cut_direction != 1 && z_cut_direction != -1) {
            return "z_cut_direction must be 1 or -1";
        }
        if (!(y_travel_mm > 0) || !(z_travel_mm > 0)) {
            return "the Y and Z axes need a max_travel_mm greater than zero";
        }
        return "";
    }

    std::vector<std::string> pass_gcode(double y_clear, double y_cut, double z_start, double z_end, const CutSettings& s) {
        const std::string cut    = fixed(s.cut_feed_mm_per_min, 1);
        const std::string travel = fixed(s.travel_feed_mm_per_min, 1);
        // Along the length at the cut feed while the tube turns at tube_rpm. X (turns) and Z
        // (mm) move together in one line, so the feed is for the combined length.
        const double length  = std::fabs(z_end - z_start);
        const double minutes = length / s.cut_feed_mm_per_min;
        const double turns   = s.rotate ? s.tube_rpm * minutes : 0.0;
        const double feed    = minutes > 0 ? std::sqrt(length * length + turns * turns) / minutes : s.cut_feed_mm_per_min;
        std::vector<std::string> g = {
            "G21 G90",
            "G1 Y" + fixed(y_clear, 3) + " F" + travel,  // clear of the tube
            "G1 Z" + fixed(z_start, 3) + " F" + travel,  // to the start end
            "G1 Y" + fixed(y_cut, 3) + " F" + cut,       // in to the depth
            "G91",                                       // the turning axis has no fixed zero
        };
        const double z     = z_end - z_start;
        const int    moves = s.rotate ? int(std::ceil(turns / MAX_TURNS_PER_MOVE)) : 1;
        if (!s.rotate || moves <= 1) {
            g.push_back(s.rotate ? "G1 X" + fixed(turns, 3) + " Z" + fixed(z, 3) + " F" + fixed(feed, 1)
                                 : "G1 Z" + fixed(z, 3) + " F" + cut);
        } else {
            // Too many turns for one move (see Plan.h): equal moves in thousandths, so that
            // they add up to the whole cut exactly.
            long long t_all = std::llround(turns * 1000), z_all = std::llround(z * 1000);
            long long t_done = 0, z_done = 0;
            for (int i = 1; i <= moves; i++) {
                long long t_to = std::llround(double(t_all) * i / moves);
                long long z_to = std::llround(double(z_all) * i / moves);
                g.push_back("G1 X" + fixed((t_to - t_done) / 1000.0, 3) + " Z" + fixed((z_to - z_done) / 1000.0, 3) + " F" +
                            fixed(feed, 1));
                t_done = t_to;
                z_done = z_to;
            }
        }
        g.push_back("G90");
        g.push_back("G1 Y" + fixed(y_clear, 3) + " F" + travel);  // out of the tube
        g.push_back("G1 Z" + fixed(z_start, 3) + " F" + travel);  // back to the start end
        return g;
    }

    std::vector<std::string> return_gcode(const CutSettings& s) {
        std::string travel = fixed(s.travel_feed_mm_per_min, 1);
        return { "G21 G90", "G1 Y0.000 F" + travel, "G1 Z0.000 F" + travel };
    }

}  // namespace lathe
