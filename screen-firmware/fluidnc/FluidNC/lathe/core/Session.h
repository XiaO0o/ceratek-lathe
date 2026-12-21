// Ceratek lathe screen: the operator's job for one tube, as Kou designed it (2026-11-30: the
// interactive mock-up Ceratek-DEMO.html and the group's discussion of it).
//
//   Calibration (at power-on, from the main menu, and before a job or a manual move when the
//   position is not known): the tube's axis X has no switch; Y goes back to switch B, then Z
//   along the tube to switch C (that corner is the origin), then along the tube to switch A to
//   find how far apart C and A are (the group's order, B, C, A; 2026-11-30), and back to the
//   origin. The screen shows the three switches as Y, Z1 and Z2 (2026-12-01). From then on the
//   arrows and the cut stop just short of A.
//   New Job:
//     Step 1  the operator moves the blade (up / down: Y) to the start end of the tube, close to it.
//     Step 2  then along the tube (left / right: Z) to its far end: that is the length.
//     Step 3  how much further toward the tube the next cut goes (the first one: from the Step 1
//             position). The cut: the blade goes in, the tube turns while the blade travels the
//             length, then the blade comes back out and to the start end.
//     Step 4  does the blade touch the tube? No: Step 3 again. Yes: Step 5.
//     Step 5  the outer diameter now (measured with a caliper) and the one wanted. The blade goes
//             in by half the difference, in cuts no deeper than max_pass_mm each. The same
//             diameter twice: no cut, and the question of Step 6 at once (2026-12-01).
//     Step 6  at the target? No: Step 5 again. Yes: back to the origin, and the job is done.
//   Abort, at any time in the job: the screen holds the machine and asks; yes ends the job.
//   The arrows (Steps 1 and 2, the manual page): a tap moves a small step; holding moves on,
//   faster after a while (never faster toward the tube), until let go or the end of the axis.
//
// Everything the operator sees and answers goes through a small Ui object: on the controller
// the touchscreen (TouchUi), in the PC tests a scripted list.
#pragma once

#include <string>
#include <vector>

#include "Machine.h"
#include "Plan.h"

namespace lathe {

    // The job was ended (Abort, or leaving the page).
    struct Quit {};

    // What the operator did with the arrows since the screen was last asked. Origin: the manual
    // page's Back to zero (pressed again while the blade goes back: stop there).
    struct JogEvent {
        enum class Kind { None, Tap, Hold, Release, Next, Origin };
        Kind kind = Kind::None;
        char axis = 0;  // 'Y' or 'Z'
        int  dir  = 0;  // +1 toward the tube (Y) or toward the far end, switch A (Z); -1 back
    };

    // A value the operator typed that cannot be used; the question comes again. `value`: the
    // limit that was passed (mm), where there is one.
    enum class Refusal {
        TooSmall,         // Step 3: less than 0.01 mm
        MoreThanOneCut,   // Step 3: more than max_pass_mm
        NoRoom,           // Steps 3 and 5: the blade cannot go that far toward the tube
        Missing,          // Step 5: a diameter is empty or not above 0
        TargetNotSmaller, // Step 5: the target is larger than the diameter now (the same: Step 6 at once)
        LengthTooShort,   // Step 2: the blade was hardly moved along the tube
        DiameterTooLarge, // Step 5: a diameter above MAX_DIAMETER_MM
    };

    // Step 5's diameters are typed in whole µm (2026-12-03), from 1 µm to 99999 µm: five digits,
    // about 100 mm, more than any tube the lathe holds.
    constexpr double MIN_DIAMETER_MM = 0.001;
    constexpr double MAX_DIAMETER_MM = 99.999;
    std::string describe(Refusal why, double value);  // in English, for the log and the tests

    // What the job is doing now, with its numbers, for the screen's pages. Fields not named for
    // a step are left at 0.
    struct JobView {
        enum class Step { None, Calibrating, Position, Length, Depth, Cutting, Contact, Diameters, Result, Back };
        Step   step      = Step::None;
        int    number    = 0;  // the step's number on the screen (1 to 6); 0 outside the six
        // Calibrating: the switches found so far, in the screen's three boxes (2026-12-01): 1 Y
        // (switch B), 2 and Z1 (switch C), 3 and Z2 (switch A). X, the tube, has no switch.
        int    switches_found = 0;
        bool   at_origin = false;  // Calibrating: back at the origin, the calibration is complete
        double depth_mm  = 0;  // the depth of the last cut (Cutting: of this one), from the Step 1 position
        double pass_mm   = 0;  // Cutting: how much deeper this cut goes than the one before
        int    pass      = 0;  // Cutting: this cut, of
        int    passes    = 0;  //          this many in a row (Step 5 may need several)
        double z_start   = 0;  // Length, Cutting: machine Z of the start end
        double z_end     = 0;  // Cutting: machine Z of the far end
        double length_mm = 0;  // Cutting; Calibrating (done): switch C to switch A
        double current_od = 0; // Result: the diameter measured before the cut
        double target_od  = 0; // Result: the diameter wanted
        double tube_rpm  = 0;  // Cutting
        double feed      = 0;  // Cutting: mm/min along the tube
    };

    class Ui {
    public:
        virtual ~Ui() = default;
        virtual void   say(const std::string& text) = 0;  // a message for the log
        virtual void   refuse(Refusal why, double value) { say(describe(why, value)); }
        // Step 3: a number on the keypad. Throws Quit when the job is aborted.
        virtual double ask_number(const std::string& prompt) = 0;
        // Steps 4 and 6: yes or no. Throws Quit when the job is aborted.
        virtual bool   confirm(const std::string& prompt) = 0;
        // Step 5: both diameters on one page, shown first with the values passed in (NaN:
        // empty). Throws Quit when the job is aborted.
        virtual void   ask_diameters(double& current, double& target) = 0;
        // The arrows: the next thing the operator did with them (None: nothing new).
        virtual JogEvent next_jog() = 0;
        // Abort was confirmed: the job must end without doing more.
        virtual bool   aborted() { return false; }
        // A stop nobody planned: a switch touched where none should be (a cut, the way back, a
        // manual move), a failed calibration. On the touchscreen a warning page and three beeps.
        virtual void   warn(const std::string& text) { say("WARNING: " + text); }
        // The operator stopped the machine (Abort, Stop): the stop that follows is no warning.
        virtual bool   stopped_on_purpose() { return aborted(); }
        // Does the tube (X) turn during the cut? The screen always says yes; a test may not.
        virtual bool   rotation_on() { return true; }
        // The job's step and its numbers, whenever they change.
        virtual void   view(const JobView& v) { (void)v; }
    };

    struct CutResult {
        int    cuts      = 0;      // cuts made
        double depth_mm  = 0;      // the deepest cut, from the Step 1 position toward the tube
        double length_mm = 0;      // along the tube
        double target_od = 0;      // the diameter of the last Step 5 (0 if never reached)
        bool   done      = false;  // Step 6 was answered yes
    };

    class Session {
    public:
        Session(Machine& machine, const CutSettings& settings, Ui& ui) : machine(machine), settings(settings), ui(ui) {}

        CutResult run();

        Machine&    machine;
        CutSettings settings;
        Ui&         ui;
        CutResult   result;

    private:
        void   make_ready();
        void   position_blade();  // Step 1
        void   measure_length();  // Step 2
        double ask_pass();        // Step 3
        void   cut(double depth, int number, int pass, int passes, double pass_mm);
        void   go_back();
        double room();            // how much deeper than the Step 1 position the blade may go
        double _y_ref = 0, _z_start = 0, _z_end = 0;  // Steps 1 and 2, machine coordinates
        double _depth = 0;                            // the deepest cut so far
    };

    // Calibration (see the top). Returns the C-to-A distance (mm). A switch touched on the way
    // back to the origin is a warning: the distance is returned, and the machine needs calibrating
    // again. Throws Stopped or MachineError.
    double calibrate(Machine& machine, const CutSettings& settings, Ui& ui);

    // The manual page: the arrows move Y (up / down) and Z (left / right) as in Steps 1 and 2
    // until the operator leaves the page (JogEvent Next). Calibrates first when needed. Back to
    // zero (JogEvent Origin, 2026-12-01) takes the blade to the origin the last calibration set:
    // Y out from the tube to 0 first, then Z along to 0, fast. The machine keeps that zero until
    // a stop loses the position, and then it calibrates again before any move.
    void manual_moves(Machine& machine, const CutSettings& settings, Ui& ui);

    // The arrows until Next, for the axes in `axes` ("Y", "Z" or "YZ"). With `origin_button`,
    // JogEvent Origin goes back to the origin as on the manual page (the screen is told with a
    // JobView Back, and an empty JobView once the blade is there or stopped); without it, Origin
    // is ignored. Throws Quit when the job is aborted, and Stopped on a stop (switch A in Step 2
    // is the caller's to judge).
    void arrows(Machine& machine, const CutSettings& settings, Ui& ui, const std::string& axes, bool origin_button = false);

    // The X-motor test (Manual Control; Kou's sketch, 2026-12-01): the tube's motor alone turns
    // at `rpm` for `seconds`, forward (`direction` +1: +X, the way the tube turns in a cut) or
    // backward (-1). One jog of rpm x seconds / 60 turns, which ends by itself or at a jog cancel
    // (Stop on the screen) and keeps the position. In the start-up alarm the controller is
    // unlocked first (Y and Z still need calibrating). Returns the turns the controller counted.
    // Throws MachineError for a time or speed out of range (nothing moves) or X still moving,
    // and Stopped on a stop. The screen keeps the speed under X's max_rate.
    constexpr double XTEST_MIN_S   = 5;
    constexpr double XTEST_MAX_S   = 60;
    constexpr double XTEST_MIN_RPM = 1;
    double           x_test(Machine& machine, double rpm, double seconds, int direction, Ui& ui);

    // " Pressed now: switch C." from a status report's Pn field (Y = B, Z = C, P = A), or "".
    std::string switch_note(const Status& s);

    // A stop, shown as a warning unless the operator made it (Ui::stopped_on_purpose).
    void report_stop(Ui& ui, const std::string& text);

    // printf into a std::string
    std::string format(const char* fmt, ...);

}  // namespace lathe
