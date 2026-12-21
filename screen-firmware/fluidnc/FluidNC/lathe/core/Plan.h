// Ceratek lathe screen: the settings of a job and the moves of one cut.
//
// Kou's design (2026-11-30, see Session.h): after calibration the blade is at the origin (the
// corner of switches B and C). The operator moves it close to the start end of the tube (Step
// 1) and along the tube to its far end (Step 2); each cut then goes in from that Step 1 position
// toward the tube (axis Y), travels the length (axis Z) while the tube turns (axis X), and comes
// back out and to the start end, ready for the caliper and the next cut.
#pragma once

#include <string>
#include <vector>

namespace lathe {

    // FluidNC does its motion maths in 32-bit floats, so one move must not be too long. Seen on
    // the board 2026-11-27: X: ON sent one move of 100000 turns (320 million steps). The tube
    // crawled at about 0.7 rev/min instead of 200, and neither Pause nor a jog cancel stopped
    // it, only a reset. Near 100000 a float cannot tell apart less than 0.008 turn (25 steps),
    // more than FluidNC moves in one 10 ms piece while speeding up. Up to 16.7 million steps
    // (5242 turns at 3200 steps per turn) every step counts. So no move turns the tube more
    // than this; a longer run is sent as several moves, which FluidNC joins without a stop.
    constexpr double MAX_TURNS_PER_MOVE = 1000.0;

    // Between cuts the blade waits this far back from the Step 1 position (never past switch B's
    // side of the travel, 0).
    constexpr double CLEAR_MM = 2.0;

    struct CutSettings {
        double max_pass_mm;           // the most one cut may go deeper than the one before
        double cut_feed_mm_per_min;   // the gantry speed: along the tube while cutting, and in to the depth
        int    y_toward_tube;         // +1 or -1
        int    z_cut_direction;       // +1 or -1: from switch C toward switch A
        double jog_feed_mm_per_min;   // the arrows: a tap, and a hold at first
        double fast_feed_mm_per_min;  // the arrows once held a while (never toward the tube), and Back to zero
        double y_travel_mm;           // how far Y may go from the origin toward the tube
        double z_travel_mm;           // how far Z may go from the origin toward switch A
        double tube_rpm;              // the spindle speed: the tube turns during each cut
        bool   rotate = true;         // the tube (X) turns during the cut
        // The other moves, each at its own speed in mm/min (2026-12-03). The travel speed: before
        // and after each cut (out from the tube, to the start end, back), back to the origin when
        // the job ends, and back into place after switch A ends Step 2. The calibration: along
        // the tube to switch A, then from A back to the origin.
        double travel_feed_mm_per_min             = 480.0;
        double switch_a_feed_mm_per_min           = 360.0;
        double calibration_return_feed_mm_per_min = 960.0;
        // A length that ends at switch A stops this much short of where A was touched.
        double switch_a_margin_mm = 1.0;
        // Switch C to switch A as the calibration measured it (0: not yet). The arrows and the cut
        // stop switch_a_margin_mm short of it; z_travel_mm is still how far the search for A goes.
        double a_mm = 0;

        // What one cut may go deeper than the one before, as typed in Step 3.
        static constexpr double MIN_PASS_MM = 0.01;
        static constexpr double MAX_PASS_MM = 10.0;

        // Empty when the settings make sense, else the reason.
        std::string problem() const;
    };

    // One cut (machine coordinates): out to y_clear, to the start end z_start, in to y_cut, along
    // to z_end while the tube turns, then out to y_clear and back to z_start. A cut of more than
    // MAX_TURNS_PER_MOVE turns is sent as several equal moves that add up to it exactly.
    std::vector<std::string> pass_gcode(double y_clear, double y_cut, double z_start, double z_end, const CutSettings& settings);

    // Back to the origin: out to Y 0, then along to Z 0.
    std::vector<std::string> return_gcode(const CutSettings& settings);

    // f"{value:.Nf}"
    std::string fixed(double value, int decimals);

}  // namespace lathe
