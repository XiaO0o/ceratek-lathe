// See Session.h.
#include "Session.h"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <limits>

namespace lathe {

    std::string format(const char* fmt, ...) {
        char    buf[256];
        va_list args;
        va_start(args, fmt);
        std::vsnprintf(buf, sizeof(buf), fmt, args);
        va_end(args);
        return buf;
    }

    std::string describe(Refusal why, double value) {
        switch (why) {
            case Refusal::TooSmall:
                return "Enter a distance of at least 0.01 mm.";
            case Refusal::MoreThanOneCut:
                return format("At most %.2f mm in one cut.", value);
            case Refusal::NoRoom:
                return format("Too deep: the blade can go only %.2f mm further toward the tube.", value);
            case Refusal::Missing:
                return "Enter both diameters, each more than 0.";
            case Refusal::TargetNotSmaller:
                return "The target is larger than the diameter now.";
            case Refusal::LengthTooShort:
                return "Move the blade along the tube to its far end first.";
            case Refusal::DiameterTooLarge:
                return format("Enter a diameter of at most %.3f mm.", value);
        }
        return "";
    }

    namespace {
        constexpr double TAP_Y_MM         = 0.1;  // a tap on up / down
        constexpr double TAP_Z_MM         = 1.0;  // a tap on left / right
        constexpr double LOOK_S           = 0.05;
        constexpr int    FAST_AFTER_LOOKS = 30;   // held 1.5 s: faster (never toward the tube)
        constexpr double HOMING_S         = 180.0;
        constexpr double MIN_LENGTH_MM    = 1.0;

        JobView step_view(JobView::Step step, int number = 0) {
            JobView v;
            v.step   = step;
            v.number = number;
            return v;
        }

        // Where an axis may go, in machine coordinates: from the origin (0) to its travel, on
        // the side the config sets (Y toward the tube, Z toward switch A).
        struct Range {
            double lo, hi;
        };
        Range range(const CutSettings& s, char axis) {
            double z_far = s.z_travel_mm;
            if (s.a_mm > 0) {
                z_far = std::min(z_far, s.a_mm - s.switch_a_margin_mm);  // just short of switch A
            }
            double far = axis == 'Y' ? s.y_toward_tube * s.y_travel_mm : s.z_cut_direction * z_far;
            return { std::min(0.0, far), std::max(0.0, far) };
        }
        int sign_of(const CutSettings& s, char axis) { return axis == 'Y' ? s.y_toward_tube : s.z_cut_direction; }

        double position(Machine& m, char axis) {
            Status s = m.status();
            if (!s.has_mpos || s.mpos.size() < 3) {
                throw MachineError("The controller did not report its position.");
            }
            return s.mpos[axis == 'Y' ? 1 : 2];
        }
    }  // namespace

    void arrows(Machine& m, const CutSettings& s, Ui& ui, const std::string& axes, bool origin_button) {
        bool holding = false;  // a jog runs: an arrow held, or the way back to the origin
        char axis    = 0;
        int  dir     = 0;
        int  looks   = 0;  // since the jog started
        bool fast    = false;
        auto start   = [&](double feed) {
            Range r = range(s, axis);
            m.jog_start(axis, dir * sign_of(s, axis) > 0 ? r.hi : r.lo, feed);
            looks = 0;
        };
        // Back to zero (the manual page): Y out from the tube to 0, then Z along to 0, each a jog
        // that a jog cancel stops where it is. `back`: the axes still to go.
        bool        going_back = false;
        std::string back;
        auto        back_on = [&]() {
            while (!back.empty()) {
                axis = back[0];
                back.erase(0, 1);
                if (std::fabs(position(m, axis)) > 0.0005) {
                    m.jog_start(axis, 0.0, s.fast_feed_mm_per_min);  // away from the tube, or along it: fast
                    holding = true;
                    fast    = true;
                    looks   = 0;
                    return;
                }
            }
            holding    = false;
            going_back = false;
            ui.view(JobView {});
            ui.say("Back to zero: the blade is at the origin.");
        };
        while (true) {
            if (ui.aborted()) {
                if (holding) {
                    try {
                        m.jog_cancel();
                    } catch (const std::exception&) {
                    }
                }
                throw Quit {};
            }
            JogEvent   e       = ui.next_jog();
            const bool allowed = !going_back && e.axis != 0 && axes.find(e.axis) != std::string::npos && (e.dir == 1 || e.dir == -1);
            switch (e.kind) {
                case JogEvent::Kind::Next:
                    if (holding) {
                        m.jog_cancel();
                    }
                    return;
                case JogEvent::Kind::Tap:
                    if (!holding && allowed) {
                        Range  r    = range(s, e.axis);
                        double from = position(m, e.axis);
                        double to   = from + e.dir * sign_of(s, e.axis) * (e.axis == 'Y' ? TAP_Y_MM : TAP_Z_MM);
                        to          = std::max(r.lo, std::min(r.hi, to));
                        if (std::fabs(to - from) > 0.0005) {
                            m.jog(e.axis, to - from, s.jog_feed_mm_per_min);
                        }
                    }
                    break;
                case JogEvent::Kind::Hold:
                    if (!holding && allowed) {
                        axis    = e.axis;
                        dir     = e.dir;
                        holding = true;
                        fast    = false;
                        start(s.jog_feed_mm_per_min);
                    }
                    break;
                case JogEvent::Kind::Release:
                    if (holding && !going_back) {
                        m.jog_cancel();
                        holding = false;
                    }
                    break;
                case JogEvent::Kind::Origin:
                    if (!origin_button) {
                        break;
                    }
                    if (going_back) {  // pressed again: the blade stops where it is
                        m.jog_cancel();
                        back.clear();
                        holding    = false;
                        going_back = false;
                        ui.view(JobView {});
                        ui.say("Back to zero: stopped.");
                    } else if (!holding) {
                        JobView v;
                        v.step = JobView::Step::Back;
                        ui.view(v);
                        ui.say("Back to zero: Y out to the origin, then Z.");
                        going_back = true;
                        back       = "YZ";
                        back_on();
                    }
                    break;
                default:
                    break;
            }
            if (holding) {
                Status st = m.status();
                if (st.alarmed()) {
                    m.needs_homing = true;
                    throw Stopped("A move was stopped: " + m.stop_reason(st) + "." + switch_note(st));
                }
                looks++;
                if (st.state == "Idle" && looks > 3) {
                    holding = false;  // at the end of the axis, or of this part of the way back
                    if (going_back) {
                        back_on();
                    }
                } else if (!fast && looks >= FAST_AFTER_LOOKS && !(axis == 'Y' && dir > 0)) {
                    m.jog_cancel();
                    fast = true;
                    start(s.fast_feed_mm_per_min);
                }
            }
            m.pause(LOOK_S);
        }
    }

    double calibrate(Machine& machine, const CutSettings& settings, Ui& ui) {
        JobView v = step_view(JobView::Step::Calibrating);
        ui.view(v);
        if (machine.stop_switch_pressed()) {
            throw MachineError("The stop switch is pressed. Release it, then calibrate again.");
        }
        if (machine.status().alarmed() || is_busy_state(machine.status().state)) {
            machine.recover();  // after a stop, and the start-up lock
        }
        // The screen ticks each switch as it is found: Y (B), Z1 (C), Z2 (A). X, the tube, has
        // no switch and nothing to find.
        ui.say("Calibrating: Y back to switch B.");
        machine.home(HOMING_S, "Y");
        v.switches_found = 1;
        ui.view(v);
        ui.say("Calibrating: Z along the tube to switch C.");
        machine.home(HOMING_S, "Z");
        machine.needs_homing = false;  // both axes with a switch are homed (X has none)
        v.switches_found     = 2;
        ui.view(v);

        // Switch A: along the tube until it is touched. A probing move (G38.2) stops there without
        // an alarm. Meanwhile the blade stays a little toward the tube, clear of switch B.
        ui.say("Calibrating: along the tube to switch A.");
        const std::string to_a = fixed(settings.switch_a_feed_mm_per_min, 1);
        const std::string back = fixed(settings.calibration_return_feed_mm_per_min, 1);
        const double      far  = settings.z_cut_direction * settings.z_travel_mm;
        const size_t      mark = machine.link.unsolicited.size();
        machine.run({ "G21 G90", "G1 Y" + fixed(settings.y_toward_tube * 5.0, 3) + " F" + to_a, "G38.2 Z" + fixed(far, 3) + " F" + to_a });
        Status s = machine.status();
        if (!s.has_mpos || s.mpos.size() < 3) {
            throw MachineError("The controller did not report its position at switch A.");
        }
        // A is where the probe report says the switch closed. The blade stops a little past it,
        // the more the faster it went (seen 2026-12-03 at 360 mm/min: closed at Z 155.64, stopped
        // at 156.70), and the arrows and the cut must stop short of the switch itself.
        double a_z = s.mpos[2];
        for (const auto& line : machine.link.unsolicited.since(mark)) {
            std::vector<double> where;
            bool                touched = false;
            if (parse_probe(line, where, touched) && touched && where.size() >= 3) {
                a_z = where[2];
            }
        }
        const double length = std::fabs(a_z);
        ui.say(format("Switch A is %.1f mm from switch C.", length));
        v.switches_found = 3;
        ui.view(v);

        // Back to the origin: Z to 0, then Y to 0. Reaching 0 ends it. 0 is 2 mm short of
        // switches B and C (their pull-off), so a switch touched on the way means lost steps.
        ui.say("Calibrating: back to the origin.");
        try {
            machine.run({ "G1 Z0.000 F" + back, "G1 Y0.000 F" + back });
        } catch (const Stopped& e) {
            if (ui.stopped_on_purpose()) {
                throw;  // the operator's stop: the caller says so
            }
            ui.warn(std::string("Calibration, on the way back to the origin: ") + e.what() + switch_note(machine.status()) +
                    " Switch A was found; calibrate again before a job.");
            machine.recover();
            return length;
        }
        v.at_origin = true;
        v.length_mm = length;
        ui.view(v);
        ui.say("Calibrated: the blade is at the origin.");
        return length;
    }

    void manual_moves(Machine& machine, const CutSettings& settings, Ui& ui) {
        if (machine.stop_switch_pressed()) {
            throw MachineError("The stop switch is pressed. Release it first.");
        }
        CutSettings s = settings;
        if (machine.needs_homing || machine.status().alarmed()) {
            s.a_mm = calibrate(machine, settings, ui);
            ui.view(JobView {});  // calibrated: the page goes back to the arrows
        }
        arrows(machine, s, ui, "YZ", true);
    }

    CutResult Session::run() {
        result = CutResult {};
        _depth = 0;
        make_ready();
        position_blade();
        measure_length();

        // Steps 3 and 4: a little deeper each time until the blade touches the tube.
        while (true) {
            double more = ask_pass();
            _depth += more;
            cut(_depth, 3, 1, 1, more);
            JobView v  = step_view(JobView::Step::Contact, 4);
            v.depth_mm = _depth;
            ui.view(v);
            if (ui.confirm("Please make sure the blade is touching the tube")) {
                break;
            }
        }

        // Steps 5 and 6: by the diameters until the tube is at the target.
        double current = std::numeric_limits<double>::quiet_NaN(), target = current;
        while (true) {
            JobView v5  = step_view(JobView::Step::Diameters, 5);
            v5.depth_mm = _depth;
            ui.view(v5);
            ui.ask_diameters(current, target);
            if (!(current > 0) || !(target > 0)) {
                ui.refuse(Refusal::Missing, 0);
                continue;
            }
            if (current > MAX_DIAMETER_MM + 1e-9 || target > MAX_DIAMETER_MM + 1e-9) {
                ui.refuse(Refusal::DiameterTooLarge, MAX_DIAMETER_MM);  // the screen cannot type more
                continue;
            }
            if (target == current) {
                // Already at the target (2026-12-01): no cut, the question of Step 6 at once. Yes
                // ends the job as there; no is Step 5 again.
                result.target_od = target;
                JobView v6       = step_view(JobView::Step::Result, 6);
                v6.depth_mm      = _depth;
                v6.current_od    = current;
                v6.target_od     = target;
                ui.view(v6);
                if (ui.confirm("Is the outer diameter at your target?")) {
                    break;
                }
                continue;
            }
            if (target > current) {
                ui.refuse(Refusal::TargetNotSmaller, 0);
                continue;
            }
            double more = (current - target) / 2;  // on the radius
            if (_depth + more > room() + 1e-9) {
                ui.refuse(Refusal::NoRoom, std::max(0.0, room() - _depth));
                continue;
            }
            int passes = std::max(1, int(std::ceil(more / settings.max_pass_mm - 1e-9)));
            ui.say(format("Diameter %.3f to %.3f mm: %.3f mm deeper, in %d cut%s.", current, target, more, passes, passes == 1 ? "" : "s"));
            for (int i = 1; i <= passes; i++) {
                _depth += more / passes;
                cut(_depth, 5, i, passes, more / passes);
            }
            result.target_od = target;
            JobView v6       = step_view(JobView::Step::Result, 6);
            v6.depth_mm      = _depth;
            v6.current_od    = current;
            v6.target_od     = target;
            ui.view(v6);
            if (ui.confirm("Is the outer diameter at your target?")) {
                break;
            }
            // No: measure again. Both values are shown as they were; the one now is retyped.
        }
        result.done = true;
        go_back();
        ui.say(format("Job done: %d cut%s, %.3f mm deep, length %.1f mm.", result.cuts, result.cuts == 1 ? "" : "s", result.depth_mm,
                      result.length_mm));
        return result;
    }

    void Session::make_ready() {
        if (machine.stop_switch_pressed()) {
            throw MachineError("The stop switch is pressed. Release it, then start the job again.");
        }
        if (machine.needs_homing || machine.status().alarmed()) {
            settings.a_mm = calibrate(machine, settings, ui);  // Kou's design: it calibrates by itself
        }
    }

    // Step 1: up / down until the blade is close to the start end of the tube.
    void Session::position_blade() {
        ui.view(step_view(JobView::Step::Position, 1));
        arrows(machine, settings, ui, "Y");
        Status s = machine.status();
        if (!s.has_mpos || s.mpos.size() < 3) {
            throw MachineError("The controller did not report its position.");
        }
        _y_ref   = s.mpos[1];
        _z_start = s.mpos[2];
        ui.say(format("Step 1: the blade is at Y %.3f, the start end at Z %.3f.", _y_ref, _z_start));
    }

    // Step 2: left / right to the far end of the tube. The arrows stop just short of switch A
    // (found by the calibration). Should A be touched all the same (lost steps), the length ends
    // there: the stop lost the position, so the machine calibrates again and the blade comes back
    // to where it was, close to the tube just before A.
    void Session::measure_length() {
        while (true) {
            JobView v = step_view(JobView::Step::Length, 2);
            v.z_start = _z_start;
            ui.view(v);
            size_t mark = machine.link.unsolicited.size();
            try {
                arrows(machine, settings, ui, "Z");
                _z_end = position(machine, 'Z');
            } catch (const Stopped&) {
                if (ui.aborted()) {
                    throw Quit {};
                }
                // FluidNC sets the alarm state a moment before it sends the ALARM line.
                Status s    = machine.status();
                int    code = machine.last_alarm(mark);
                for (int i = 0; code < 0 && i < 10; i++) {
                    machine.pause(0.05);
                    s    = machine.status();
                    code = machine.last_alarm(mark);
                }
                // Alarm 18: switch A outside a probing move (probe_hard_limit). Without a number,
                // A still pressed (Pn:P) and neither B nor C tells the same.
                bool switch_a = code == 18 || (code < 0 && s.has_pin('P') && !s.has_pin('Y') && !s.has_pin('Z'));
                if (!switch_a || !s.has_mpos || s.mpos.size() < 3) {
                    throw;
                }
                const double a_z = s.mpos[2];
                _z_end           = a_z - settings.z_cut_direction * std::min(settings.switch_a_margin_mm, std::fabs(a_z - _z_start));
                ui.say(format("Switch A at Z %.1f: the length ends %.1f mm before it.", a_z, settings.switch_a_margin_mm));
                settings.a_mm      = calibrate(machine, settings, ui);
                std::string travel = fixed(settings.travel_feed_mm_per_min, 1);
                machine.run({ "G21 G90", "G1 Z" + fixed(_z_end, 3) + " F" + travel, "G1 Y" + fixed(_y_ref, 3) + " F" + travel });
            }
            result.length_mm = std::fabs(_z_end - _z_start);
            if (result.length_mm >= MIN_LENGTH_MM) {
                ui.say(format("Step 2: the length is %.1f mm.", result.length_mm));
                return;
            }
            ui.refuse(Refusal::LengthTooShort, 0);
        }
    }

    double Session::room() {
        // In the direction toward the tube, Y may go up to its travel.
        return settings.y_travel_mm - settings.y_toward_tube * _y_ref;
    }

    // Step 3: how much deeper the next cut goes.
    double Session::ask_pass() {
        while (true) {
            JobView v  = step_view(JobView::Step::Depth, 3);
            v.depth_mm = _depth;
            ui.view(v);
            double more = ui.ask_number("Type in the distance you want the blade to move towards the tube.");
            if (!(more >= CutSettings::MIN_PASS_MM)) {
                ui.refuse(Refusal::TooSmall, CutSettings::MIN_PASS_MM);
            } else if (more > settings.max_pass_mm + 1e-9) {
                ui.refuse(Refusal::MoreThanOneCut, settings.max_pass_mm);
            } else if (_depth + more > room() + 1e-9) {
                ui.refuse(Refusal::NoRoom, std::max(0.0, room() - _depth));
            } else {
                return more;
            }
        }
    }

    // One cut at `depth` from the Step 1 position (see pass_gcode).
    void Session::cut(double depth, int number, int pass, int passes, double pass_mm) {
        const int    toward  = settings.y_toward_tube;
        const double y_cut   = _y_ref + toward * depth;
        const double y_clear = toward * std::max(0.0, toward * _y_ref - CLEAR_MM);
        CutSettings  chosen  = settings;
        chosen.rotate        = ui.rotation_on();
        JobView v            = step_view(JobView::Step::Cutting, number);
        v.depth_mm           = depth;
        v.pass_mm            = pass_mm;
        v.pass               = pass;
        v.passes             = passes;
        v.z_start            = _z_start;
        v.z_end              = _z_end;
        v.length_mm          = result.length_mm;
        v.tube_rpm           = chosen.rotate ? chosen.tube_rpm : 0;
        v.feed               = chosen.cut_feed_mm_per_min;
        ui.view(v);
        ui.say(format("Cut %d: %.3f mm deep (%.3f mm deeper), %.1f mm long.", result.cuts + 1, depth, pass_mm, result.length_mm));
        machine.run(pass_gcode(y_clear, y_cut, _z_start, _z_end, chosen));
        result.cuts++;
        result.depth_mm = depth;
    }

    // Back to the origin. Reaching 0 ends it. 0 is 2 mm short of switches B and C (their
    // pull-off), so a switch touched on the way means lost steps: a warning. The tube is done
    // all the same; the next job calibrates first.
    void Session::go_back() {
        ui.view(step_view(JobView::Step::Back));
        try {
            machine.run(return_gcode(settings));
        } catch (const Stopped& e) {
            if (ui.aborted()) {
                throw Quit {};
            }
            report_stop(ui, std::string("On the way back to the origin: ") + e.what() + switch_note(machine.status()) +
                                " The tube was finished; the next job calibrates first.");
        }
    }

    double x_test(Machine& m, double rpm, double seconds, int direction, Ui& ui) {
        if (!(seconds >= XTEST_MIN_S && seconds <= XTEST_MAX_S)) {
            throw MachineError(format("The test lasts %.0f to %.0f s.", XTEST_MIN_S, XTEST_MAX_S));
        }
        if (!(rpm >= XTEST_MIN_RPM)) {
            throw MachineError(format("The speed must be at least %.0f rev/min.", XTEST_MIN_RPM));
        }
        const double turns = rpm * seconds / 60.0;
        if (turns > MAX_TURNS_PER_MOVE) {
            throw MachineError(format("%.0f turns is more than one move may turn (%.0f).", turns, MAX_TURNS_PER_MOVE));
        }
        if (m.status().alarmed()) {
            m.recover();
            ui.say("X test: controller unlocked (Y and Z still need calibrating).");
        }
        Status before = m.status();
        if (before.state != "Idle") {
            throw MachineError("X is still moving (" + before.state + "). Press Stop first.");
        }
        const double x0 = before.has_mpos && !before.mpos.empty() ? before.mpos[0] : 0;
        ui.say(format("X test: %s at %.0f rev/min for %.0f s (%.2f turns).", direction < 0 ? "backward" : "forward", rpm, seconds, turns));
        m.jog('X', (direction < 0 ? -1 : 1) * turns, rpm);
        Status       after = m.status();
        const double x1    = after.has_mpos && !after.mpos.empty() ? after.mpos[0] : x0;
        ui.say(format("X test: the controller counted %+.2f turns.", x1 - x0));
        return std::fabs(x1 - x0);
    }

    std::string switch_note(const Status& s) {
        std::string names;
        auto        add = [&](char pin, const char* name) {
            if (s.has_pin(pin)) {
                names += names.empty() ? name : std::string(" and ") + name;
            }
        };
        add('Y', "B");
        add('Z', "C");
        add('P', "A");
        if (names.empty()) {
            return "";
        }
        return std::string(" Pressed now: switch ") + names + ".";
    }

    void report_stop(Ui& ui, const std::string& text) {
        if (ui.stopped_on_purpose()) {
            ui.say(text);
        } else {
            ui.warn(text);
        }
    }

}  // namespace lathe
