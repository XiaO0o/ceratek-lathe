// PC tests for the lathe screen's core logic: the controller link and machine rules (ports of
// the ceratek-lathe repository's tests), and the group's pass plan (2026-11-24).
//
//     ./run.sh          (builds with g++ and runs everything)

#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "SimGrbl.h"
#include "core/Entry.h"
#include "core/Grbl.h"
#include "core/Link.h"
#include "core/Machine.h"
#include "core/Plan.h"
#include "core/Session.h"

using namespace lathe;
using namespace lathe_test;

// ---------------------------------------------------------------- tiny test framework

struct TestCase {
    const char*           name;
    std::function<void()> fn;
};
static std::vector<TestCase>& tests() {
    static std::vector<TestCase> t;
    return t;
}
struct Register {
    Register(const char* n, std::function<void()> f) { tests().push_back({ n, f }); }
};
#define TEST(name)                                     \
    static void         name();                        \
    static Register     reg_##name(#name, name);       \
    static void         name()

struct Failure {
    std::string what;
};
#define CHECK(cond)                                                                                  \
    do {                                                                                             \
        if (!(cond)) {                                                                               \
            throw Failure { std::string(__FILE__ ":") + std::to_string(__LINE__) + ": " #cond };     \
        }                                                                                            \
    } while (0)
#define CHECK_EQ(a, b)                                                                                             \
    do {                                                                                                           \
        auto _a = (a);                                                                                             \
        auto _b = (b);                                                                                             \
        if (!(_a == _b)) {                                                                                         \
            std::ostringstream _m;                                                                                 \
            _m << __FILE__ << ":" << __LINE__ << ": " #a " == " #b "\n      got: " << _a << "\n expected: " << _b; \
            throw Failure { _m.str() };                                                                            \
        }                                                                                                          \
    } while (0)
#define CHECK_NEAR(a, b, tol) CHECK(std::fabs((a) - (b)) <= (tol))

template <typename E, typename F>
static std::string expect_throw(F f) {
    try {
        f();
    } catch (const E& e) {
        return e.what();
    }
    throw Failure { "expected an exception that was not thrown" };
}
static bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

// A clock where every look at it takes a little time, as on a real computer.
class TestClock : public Clock {
public:
    double now() override { return _t += 0.0001; }
    void   sleep(double s) override { _t += s > 0 ? s : 0; }

private:
    double _t = 1000.0;
};

// ---------------------------------------------------------------- test_grbl.py

TEST(test_idle_report_from_a_three_axis_grbl_board) {
    Status s;
    CHECK(parse_status("<Idle|MPos:0.000,-1.250,10.000|FS:0,0|Pn:XZ|WCO:0.000,0.000,0.000>", s));
    CHECK_EQ(s.state, std::string("Idle"));
    CHECK_EQ(s.substate, -1);
    CHECK(s.has_mpos && s.mpos.size() == 3 && s.mpos[1] == -1.25 && s.mpos[2] == 10.0);
    CHECK(s.has_feed && s.feed == 0.0);
    CHECK_EQ(s.pins, std::string("XZ"));
    CHECK(!s.alarmed());
}

TEST(test_report_without_pin_field_means_no_input_is_active) {
    Status s;
    CHECK(parse_status("<Run|MPos:1.000,2.000,3.000|FS:300,0>", s));
    CHECK(s.pins.empty());
}

TEST(test_hold_substate_and_work_position) {
    Status s;
    CHECK(parse_status("<Hold:0|WPos:5.000,0.000,0.000|Bf:15,128|F:120>\r\n", s));
    CHECK_EQ(s.state, std::string("Hold"));
    CHECK_EQ(s.substate, 0);
    CHECK_EQ(s.feed, 120.0);
}

TEST(test_alarm_report_with_the_fluidnc_estop_pin) {
    Status s;
    CHECK(parse_status("<Alarm|MPos:0.000,0.000,0.000|FS:0,0|Pn:E>", s));
    CHECK(s.alarmed());
    CHECK(s.has_pin('E'));
}

TEST(test_lines_that_are_not_a_valid_report_are_rejected) {
    const char* lines[] = { "ok", "", "<>", "<Idle|MPos:0.000,abc,0.000>", "<Hold:x|MPos:0.000,0.000,0.000>",
                            "<12|MPos:0.000,0.000,0.000>", "Idle|MPos:0.000,0.000,0.000>" };
    for (const char* l : lines) {
        Status s;
        CHECK(!parse_status(l, s));
    }
}

TEST(test_codes_are_described_and_unknown_ones_fall_back_to_the_number) {
    CHECK(contains(describe_alarm(1), "hard limit"));
    CHECK(contains(describe_alarm(9), "switch not found"));
    CHECK(contains(describe_alarm(13), "e-stop"));       // FluidNC's own numbers (src/Alarm.h)
    CHECK(contains(describe_alarm(18), "switch A"));
    CHECK_EQ(describe_alarm(99), std::string("firmware-specific alarm 99"));
    CHECK(contains(describe_error(9), "alarm or jog"));
    CHECK_EQ(describe_error(152), std::string("firmware-specific error 152"));
    CHECK_EQ(describe_pin('Y'), std::string("Y limit input"));
    CHECK_EQ(describe_pin('7'), std::string("input '7'"));
}

TEST(test_every_status_line_in_the_bench_records_parses) {
    const char* lines[] = {
        "<Idle|MPos:0.000,0.000,0.000|FS:0,0|Pn:P|WCO:0.000,0.000,0.000>",
        "<Alarm|MPos:0.000,0.000,0.000|FS:0,0>",
        "<Home|MPos:53.222,31.725,0.000|FS:300,0>",
        "<Alarm|MPos:53.222,0.000,0.000|FS:0,0|Pn:Y|Ov:100,100,100>",
        "<Alarm|MPos:21.720,31.795,0.000|FS:0,0|Pn:E>",
        "<Run|MPos:2.288,0.060,0.000|FS:61,0|Ov:100,100,100>",
        "<Run|MPos:0.000,0.000,0.000|FS:14,0|WCO:0.000,0.000,0.000>",
    };
    for (const char* l : lines) {
        Status s;
        CHECK(parse_status(l, s));
    }
}

// ---------------------------------------------------------------- test_link.py (the parts the machine uses)

struct Booted {
    TestClock     clock;
    SimulatedGrbl board;
    GrblLink      link;
    Booted(std::string pins = "", bool lock = false, int polls = 0) : board(pins, lock, polls), link(board, clock) {
        link.drain(0.02, 0.5, 0.05);
    }
};

TEST(test_command_returns_the_lines_before_ok) {
    Booted b;
    Reply  r = b.link.command("$I", 0.5);
    CHECK(r.ok);
    CHECK(r.lines.at(0).rfind("[VER:", 0) == 0);
    CHECK(b.board.received == std::vector<std::string> { "$I" });
}

TEST(test_error_reply_carries_the_code_and_a_description) {
    Booted b;
    Reply  r = b.link.command("$NOPE", 0.5);
    CHECK(!r.ok);
    CHECK_EQ(r.error_code(), 3);
    CHECK_EQ(r.describe_error(), "error:3 (" + describe_error(3) + ")");
}

TEST(test_status_shows_pressed_inputs_and_follows_release) {
    Booted b;
    CHECK(b.link.status(0.5).pins.empty());
    b.board.press('Y');
    b.board.press('P');
    CHECK_EQ(b.link.status(0.5).pins, std::string("PY"));
    b.board.release('Y');
    CHECK_EQ(b.link.status(0.5).pins, std::string("P"));
}

TEST(test_gcode_is_locked_out_while_in_alarm_until_unlock) {
    Booted b;
    b.board.alarm(1);
    CHECK_EQ(b.link.command("G0 X1", 0.5).error_code(), 9);
    CHECK(b.link.status(0.5).alarmed());
    CHECK(b.link.command("$X", 0.5).ok);
    CHECK(b.link.command("G0 X1", 0.5).ok);
    CHECK(b.link.unsolicited.contains_since(0, "ALARM:1"));
}

TEST(test_silent_board_raises_a_timeout_instead_of_hanging) {
    Booted b;
    b.board.silent = true;
    expect_throw<GrblTimeout>([&] { b.link.command("$I", 0.05); });
    expect_throw<GrblTimeout>([&] { b.link.status(0.05); });
}

TEST(test_late_answer_to_a_timed_out_command_is_not_taken_for_the_next_reply) {
    Booted b;
    b.board.silent = true;
    expect_throw<GrblTimeout>([&] { b.link.command("$$", 0.05); });
    b.board.silent = false;
    b.board.say("$0=10");
    b.board.say("ok");
    Reply r = b.link.command("$I", 0.5);
    CHECK(r.lines.at(0).rfind("[VER:", 0) == 0);
    CHECK(b.link.unsolicited.contains_since(0, "$0=10"));
}

// ---------------------------------------------------------------- test_machine.py

static const std::vector<std::string> PASS = { "G91", "G93", "G1 X2.000 F30.0000", "G1 X5.000 Y1.0500 F12.0000", "G94", "G0 Z-150.0000", "G90" };

struct Rig {
    TestClock     clock;
    SimulatedGrbl board;
    GrblLink      link;
    Machine       lathe;
    Rig(bool lock = false) : board("", lock, 3), link(board, clock), lathe(link, clock, 0, 0.2, 0) { link.drain(0.02, 0.5, 0.05); }
    std::vector<std::string> g01() {
        std::vector<std::string> v;
        for (auto& l : PASS) {
            if (l.rfind("G0 ", 0) == 0 || l.rfind("G1 ", 0) == 0) {
                v.push_back(l);
            }
        }
        return v;
    }
};

TEST(test_a_new_session_must_home_before_it_may_cut) {
    Rig r;
    CHECK(contains(expect_throw<MachineError>([&] { r.lathe.run(PASS); }), "not been homed"));
    CHECK(r.board.executed.empty());
}

TEST(test_homing_from_the_start_up_alarm_clears_the_need_to_home) {
    Rig r(true);
    r.link.realtime(RT_SOFT_RESET);
    r.link.drain(0.02, 0.5, 0.05);
    r.lathe.home();
    CHECK(r.board.homed && !r.lathe.needs_homing);
    CHECK_EQ(r.lathe.status().state, std::string("Idle"));
}

TEST(test_a_homing_cycle_that_never_finds_its_switch_is_reported_and_leaves_the_machine_unhomed) {
    Rig r;
    r.board.homing_fails = true;
    CHECK(contains(expect_throw<Stopped>([&] { r.lathe.home(); }), "alarm 9"));
    CHECK(r.lathe.needs_homing);
}

TEST(test_a_pass_is_sent_in_order_and_waited_out) {
    Rig r;
    r.lathe.home();
    r.lathe.run(PASS);
    CHECK(r.board.executed == r.g01());
    CHECK_EQ(r.lathe.status().state, std::string("Idle"));
}

TEST(test_a_line_the_controller_refuses_stops_the_pass_with_the_reason) {
    Rig r;
    r.lathe.home();
    CHECK(contains(expect_throw<MachineError>([&] { r.lathe.run({ "G91", "$BOGUS", "G1 X1.000 F60.0000" }); }), "error:3"));
    CHECK(r.board.executed.empty());
}

TEST(test_jogging_is_allowed_before_homing_for_setting_up) {
    Rig r;
    r.lathe.jog('Y', 1.0, 60);
    CHECK(r.board.executed == std::vector<std::string> { "$J=G91 Y1.0000 F60" });
}

TEST(test_the_stop_switch_during_a_pass_ends_it_and_demands_homing) {
    Rig r;
    r.lathe.home();
    int start      = r.board.polls;
    r.board.on_poll = [&](int n) {
        if (n - start == 6) {
            r.board.press('E');
        }
    };
    CHECK(contains(expect_throw<Stopped>([&] { r.lathe.run(PASS); }), "stop switch was pressed"));
    CHECK(r.lathe.needs_homing);
}

TEST(test_nothing_can_be_done_while_the_stop_switch_is_held) {
    Rig r;
    r.lathe.home();
    r.board.press('E');
    size_t before = r.board.received.size();
    std::vector<std::function<void()>> attempts = { [&] { r.lathe.run(PASS); }, [&] { r.lathe.home(); }, [&] { r.lathe.recover(); },
                                                    [&] { r.lathe.jog('Y', 1, 60); } };
    for (auto& a : attempts) {
        CHECK(contains(expect_throw<MachineError>(a), "top switch"));
    }
    CHECK_EQ(r.board.received.size(), before);  // not even tried on the controller
}

TEST(test_releasing_the_stop_switch_alone_does_not_bring_the_machine_back) {
    Rig r;
    r.lathe.home();
    r.board.press('E');
    r.board.release('E');
    expect_throw<MachineError>([&] { r.lathe.run(PASS); });
    CHECK(r.board.executed.empty());
}

TEST(test_after_a_stop_recover_then_home_is_the_only_way_back_to_cutting) {
    Rig r;
    r.lathe.home();
    r.board.press('E');
    r.board.release('E');
    r.lathe.recover();
    CHECK(contains(expect_throw<MachineError>([&] { r.lathe.run(PASS); }), "not been homed"));
    r.lathe.home();
    r.lathe.run(PASS);
    CHECK_EQ(r.board.executed.back(), std::string("G0 Z-150.0000"));
}

TEST(test_a_stop_during_homing_is_reported_as_a_stop) {
    Rig r;
    int start       = r.board.polls;
    r.board.on_poll = [&](int n) {
        if (n - start == 3) {
            r.board.press('E');
        }
    };
    expect_throw<Stopped>([&] { r.lathe.home(); });
    CHECK(r.lathe.needs_homing);
}

TEST(test_a_limit_switch_alarm_during_a_pass_is_named_and_demands_homing) {
    Rig r;
    r.lathe.home();
    int start       = r.board.polls;
    r.board.on_poll = [&](int n) {
        if (n - start == 6) {
            r.board.alarm(1);
        }
    };
    CHECK(contains(expect_throw<Stopped>([&] { r.lathe.run(PASS); }), "alarm 1: hard limit"));
    CHECK(r.lathe.needs_homing);
}

TEST(test_a_pause_keeps_the_pass_alive_and_resume_finishes_it) {
    Rig r;
    r.lathe.home();
    int start       = r.board.polls;
    r.board.on_poll = [&](int n) {
        // the realtime bytes go straight to the board, as hold() and resume() do
        if (n - start == 6) {
            uint8_t b = '!';
            r.board.write(&b, 1);
        }
        if (n - start == 41) {
            uint8_t b = '~';
            r.board.write(&b, 1);
        }
    };
    r.lathe.run(PASS);
    CHECK(!r.lathe.needs_homing);  // a pause is not a stop: position is kept
    CHECK_EQ(r.lathe.status().state, std::string("Idle"));
}

TEST(test_abort_holds_the_machine_then_resets_it_keeping_the_position) {
    Rig  r;
    bool stop = false, ask = false;
    r.lathe.stop_requested = [&] { return stop; };
    r.lathe.hold_requested = [&] { return ask; };
    r.lathe.home();
    r.board.on_poll = [&](int n) {
        if (n == r.board.polls && r.board.state == "Run" && !ask) {
            r.board.write(reinterpret_cast<const uint8_t*>("!"), 1);  // the screen's feed hold on Abort
            ask = true;
        } else if (ask && r.board.state == "Hold") {
            stop = true;  // "Yes, abort"
        }
    };
    CHECK(contains(expect_throw<Stopped>([&] { r.lathe.run(PASS); }), "Stopped by the operator"));
    CHECK_EQ(r.lathe.status().state, std::string("Idle"));  // reset from a finished hold: no alarm
    CHECK(!r.lathe.needs_homing);                            // so the position is kept
}

TEST(test_nothing_new_starts_while_abort_is_asked) {
    Rig r;
    r.lathe.home();  // homing came first; now the operator pressed Abort
    bool ask = true, stop = false;
    r.lathe.hold_requested = [&] { return ask; };
    r.lathe.stop_requested = [&] { return stop; };
    int looks = 0;
    r.board.on_poll = [&](int) {
        if (++looks == 5) {
            ask = false;  // "Continue job"
        }
    };
    size_t before = r.board.received.size();
    r.lathe.run(PASS);
    CHECK(r.board.received.size() > before);  // sent only after Continue
    CHECK(looks >= 5);
}

TEST(test_a_controller_that_stops_answering_is_reported_not_waited_on_forever) {
    Rig r;
    r.lathe.home();
    r.board.intercept = [](const std::string& line) { return line.rfind("G1", 0) == 0; };
    CHECK(contains(expect_throw<MachineError>([&] { r.lathe.run(PASS); }), "no answer"));
}

TEST(test_an_old_alarm_line_waiting_in_the_input_is_not_taken_for_a_new_stop) {
    // On the controller, FluidNC's broadcast lines pile up while the operator thinks. An alarm
    // that was already dealt with must not stop the next, unrelated command.
    Rig r;
    r.lathe.home();
    r.board.say("ALARM:1");  // left over from before; the machine is Idle now
    r.lathe.jog('Y', 1.0, 60);
    CHECK(r.board.executed.back() == "$J=G91 Y1.0000 F60");
    CHECK(!r.lathe.needs_homing);
}

// ---------------------------------------------------------------- test_session.py

class Script : public Ui {
public:
    explicit Script(std::vector<std::string> answers) : answers(std::move(answers)) {}
    void say(const std::string& text) override { said.push_back(text); }
    // warnings are kept apart from messages: the screen beeps for these only
    void warn(const std::string& text) override { warned.push_back(text); }
    void refuse(Refusal why, double value) override {
        refused.push_back(why);
        said.push_back(describe(why, value));
    }
    bool on_purpose = false;  // as after Abort or Stop
    bool stopped_on_purpose() override { return on_purpose || abort; }
    bool abort = false;  // Abort confirmed
    bool aborted() override { return abort; }
    bool rotate = true;  // the screen always turns the tube in the cut; a test may not
    bool rotation_on() override { return rotate; }
    std::vector<JobView> views;  // every step the job told the screen, in order
    void view(const JobView& v) override { views.push_back(v); }
    double ask_number(const std::string& prompt) override { return std::stod(next(prompt)); }
    bool   confirm(const std::string& prompt) override { return next(prompt) == "y"; }
    // "current/target", e.g. "20/19"; an empty side stands for an empty box
    void ask_diameters(double& current, double& target) override {
        shown.push_back({ current, target });
        std::string a     = next("diameters");
        size_t      slash = a.find('/');
        std::string c = a.substr(0, slash), t = a.substr(slash + 1);
        current = c.empty() ? NAN : std::stod(c);
        target  = t.empty() ? NAN : std::stod(t);
    }
    std::vector<std::pair<double, double>> shown;  // what Step 5 showed first, each time
    // The arrows: each look takes the next of `jogs`: "Y+" / "Y-" / "Z+" / "Z-" a tap, with
    // "hold" added holding, "release", "next", "zero" (Back to zero), "wait" (nothing new).
    // With none left the operator presses Next; after a few of those in a row, the operator
    // walks away.
    JogEvent next_jog() override {
        JogEvent e;
        if (jogs.empty()) {
            if (++idle_nexts > 5) {
                throw Quit {};
            }
            e.kind = JogEvent::Kind::Next;
            return e;
        }
        std::string j = jogs.front();
        jogs.erase(jogs.begin());
        if (on_jog) {
            on_jog(j);
        }
        if (j == "next") {
            e.kind = JogEvent::Kind::Next;
        } else if (j == "zero") {
            e.kind = JogEvent::Kind::Origin;  // the manual page's Back to zero
        } else if (j == "release") {
            e.kind = JogEvent::Kind::Release;
        } else if (j != "wait") {
            e.axis = j[0];
            e.dir  = j[1] == '+' ? 1 : -1;
            e.kind = j.size() > 2 ? JogEvent::Kind::Hold : JogEvent::Kind::Tap;
        }
        return e;
    }
    std::vector<std::string>                jogs;
    int                                     idle_nexts = 0;
    std::function<void(const std::string&)> on_jog;
    bool                                    warned_of(const std::string& phrase) const {
        for (auto& l : warned) {
            if (contains(l, phrase)) {
                return true;
            }
        }
        return false;
    }
    bool heard(const std::string& phrase) const {
        for (auto& l : said) {
            if (contains(l, phrase)) {
                return true;
            }
        }
        return false;
    }
    std::vector<Refusal>                    refused;
    std::vector<std::string>                answers, said, asked, warned;
    std::function<void(const std::string&)> on_ask;

private:
    std::string next(const std::string& prompt) {
        asked.push_back(prompt);
        if (on_ask) {
            on_ask(prompt);
        }
        if (abort || answers.empty()) {
            throw Quit {};
        }
        std::string a = answers.front();
        answers.erase(answers.begin());
        return a;
    }
};

// at most 1 mm a cut, cut feed 60, Y toward the tube +1, Z toward A +1, arrows 120 (480 when
// held), Y travel 100, Z travel 250, tube 60 rev/min; before and after a cut 300, along the tube
// to switch A 360, from A back to the origin 960. Each speed is a different number, so that a
// test can tell which one a move used.
static CutSettings test_settings() {
    CutSettings s                        = { 1.0, 60, 1, 1, 120, 480, 100, 250, 60 };
    s.travel_feed_mm_per_min             = 300;
    s.switch_a_feed_mm_per_min           = 360;
    s.calibration_return_feed_mm_per_min = 960;
    return s;
}
static const CutSettings SETTINGS = test_settings();

// Step 1: hold up for a few looks (about 6 mm toward the tube); Step 2: hold left for about 30 mm.
static const std::vector<std::string> POSITION = { "Y+hold", "wait", "wait", "wait", "wait", "release", "next",
                                                   "Z+hold", "wait", "wait", "wait", "wait", "wait", "wait", "wait", "wait",
                                                   "wait",   "wait", "wait", "wait", "wait", "wait", "wait", "wait", "wait",
                                                   "wait",   "wait", "wait", "wait", "wait", "wait", "wait", "release", "next" };

struct SessionRig {
    TestClock     clock;
    SimulatedGrbl board;
    GrblLink      link;
    Machine       machine;
    Script        ui;
    Session       session;
    SessionRig(std::vector<std::string> answers, std::vector<std::string> jogs = POSITION, CutSettings settings = SETTINGS) :
        board("", false, 2), link(board, clock), machine(link, clock, 0, 0.2, 0), ui(std::move(answers)), session(machine, settings, ui) {
        ui.jogs          = std::move(jogs);
        board.switch_a_z = 180;  // switch A sits 180 mm along the tube from the origin
        link.drain(0.02, 0.5, 0.05);
    }
    std::vector<std::string> lines_with(const std::string& part) {
        std::vector<std::string> v;
        for (auto& l : board.executed) {
            if (contains(l, part)) {
                v.push_back(l);
            }
        }
        return v;
    }
};

static double gword(const std::string& line, char letter) {
    size_t i = line.find(std::string(" ") + letter);
    return i == std::string::npos ? 0 : std::atof(line.c_str() + i + 2);
}

TEST(test_a_cut_goes_in_travels_the_length_while_the_tube_turns_and_comes_back) {
    auto g = pass_gcode(8.0, 12.5, 0.0, 60.0, SETTINGS);
    // 60 mm at 60 mm/min = 1 minute, 60 turns in that minute: feed sqrt(60^2 + 60^2) per minute
    // before and after the cut at the travel speed (300), in to the depth at the cut feed (60)
    std::vector<std::string> want = { "G21 G90", "G1 Y8.000 F300.0", "G1 Z0.000 F300.0", "G1 Y12.500 F60.0", "G91",
                                      "G1 X60.000 Z60.000 F84.9", "G90", "G1 Y8.000 F300.0", "G1 Z0.000 F300.0" };
    CHECK(g == want);
    // a far end on the other side of the start: the length runs the other way
    CHECK_EQ(pass_gcode(8.0, 12.5, 60.0, 0.0, SETTINGS).at(5), std::string("G1 X60.000 Z-60.000 F84.9"));
}

TEST(test_a_cut_of_more_than_1000_turns_is_sent_as_equal_moves_that_add_up) {
    CutSettings slow         = SETTINGS;
    slow.cut_feed_mm_per_min = 2.0;
    slow.tube_rpm            = 200.0;
    // 50 mm at 2 mm/min = 25 minutes, at 200 rev/min = 5000 turns: five moves of 1000 turns
    auto g = pass_gcode(1.0, 3.0, 0.0, 50.0, slow);
    CHECK_EQ(g.at(4), std::string("G91"));
    CHECK_EQ(g.size(), size_t(4 + 1 + 5 + 1 + 2));
    for (size_t i = 5; i < 10; i++) {
        CHECK_EQ(g[i], std::string("G1 X1000.000 Z10.000 F200.0"));
    }
    CHECK_EQ(g.at(10), std::string("G90"));

    // 10.001 mm at 1 mm/min and 150 rev/min = 1500.15 turns: two moves, to the thousandth
    slow.cut_feed_mm_per_min = 1.0;
    slow.tube_rpm            = 150.0;
    for (int dir : { 1, -1 }) {
        auto   h = pass_gcode(1.0, 3.0, 0.0, dir * 10.001, slow);
        double x = 0, z = 0;
        int    moves = 0;
        for (auto& l : h) {
            if (l.rfind("G1 X", 0) == 0) {
                moves++;
                CHECK(gword(l, 'X') <= MAX_TURNS_PER_MOVE);
                x += gword(l, 'X');
                z += gword(l, 'Z');
            }
        }
        CHECK_EQ(moves, 2);
        CHECK_NEAR(x, 1500.15, 1e-9);
        CHECK_NEAR(z, dir * 10.001, 1e-9);
    }
}

TEST(test_with_the_tube_not_turning_the_cut_only_travels_the_length) {
    CutSettings off = SETTINGS;
    off.rotate      = false;
    CHECK_EQ(pass_gcode(8.0, 12.5, 0.0, 60.0, off).at(5), std::string("G1 Z60.000 F60.0"));
}

TEST(test_calibration_finds_b_then_c_then_a_and_goes_back_to_the_origin) {
    SessionRig r({});
    double     a = calibrate(r.machine, SETTINGS, r.ui);
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ" }));  // B, then C
    // A: a little toward the tube (clear of switch B), then along the tube as far as Z may go,
    // a probing move that stops at the switch; both at the speed to switch A (360)
    CHECK(!r.lines_with("G1 Y5.000 F360.0").empty());
    CHECK(!r.lines_with("G38.2 Z250.000 F360.0").empty());
    CHECK_NEAR(a, 180.0, 1e-9);
    // back to the origin, Z first, at the calibration's speed back (960)
    auto n = r.board.executed.size();
    CHECK_EQ(r.board.executed[n - 2], std::string("G1 Z0.000 F960.0"));
    CHECK_EQ(r.board.executed[n - 1], std::string("G1 Y0.000 F960.0"));
    CHECK(!r.machine.needs_homing);
    // the screen ticks Y (switch B), Z1 (C) and Z2 (A) as each is found, then the origin
    std::vector<int>  found;
    std::vector<bool> origin;
    for (auto& v : r.ui.views) {
        CHECK(v.step == JobView::Step::Calibrating);
        found.push_back(v.switches_found);
        origin.push_back(v.at_origin);
    }
    CHECK((found == std::vector<int> { 0, 1, 2, 3, 3 }));
    CHECK((origin == std::vector<bool> { false, false, false, false, true }));
    CHECK_NEAR(r.ui.views.back().length_mm, 180.0, 1e-9);  // the screen learns where A is
}

TEST(test_calibration_takes_switch_a_where_it_closed_not_where_the_blade_stopped) {
    SessionRig r({});
    r.board.probe_overrun = 1.06;  // as on the machine at 360 mm/min (2026-12-03)
    double a              = calibrate(r.machine, SETTINGS, r.ui);
    CHECK_NEAR(a, 180.0, 1e-9);
    CHECK_NEAR(r.ui.views.back().length_mm, 180.0, 1e-9);
    // so the arrows stop 1 mm (switch_a_margin_mm) short of where the switch closes
    r.ui.jogs = { "Z+hold", "wait", "wait", "wait", "release", "next" };
    CutSettings s = SETTINGS;
    s.a_mm        = a;
    arrows(r.machine, s, r.ui, "Z");
    auto j = r.lines_with("$J=");
    CHECK_EQ(j.at(0), std::string("$J=G90 G21 Z179.0000 F120"));
}

TEST(test_a_probe_report_is_read) {
    std::vector<double> where;
    bool                touched = false;
    CHECK(parse_probe("[PRB:0.000,5.000,155.640:1]", where, touched));
    CHECK(touched);
    CHECK_EQ(where.size(), size_t(3));
    CHECK_NEAR(where[2], 155.64, 1e-9);
    CHECK(parse_probe("[PRB:1.000,2.000,3.000:0]", where, touched));
    CHECK(!touched);
    CHECK(!parse_probe("[MSG:INFO: Screen: Calibrated]", where, touched));
    CHECK(!parse_probe("[PRB:1.000,x,3.000:1]", where, touched));
}

TEST(test_a_calibration_that_never_touches_switch_a_is_a_stop) {
    SessionRig r({});
    r.board.switch_a_z = 1e9;  // beyond Z's travel
    expect_throw<Stopped>([&] { calibrate(r.machine, SETTINGS, r.ui); });
    CHECK(r.machine.needs_homing);
}

TEST(test_a_switch_on_the_way_back_from_calibrating_is_a_warning_and_a_is_kept) {
    SessionRig r({});
    bool       tripped = false;
    r.board.on_poll    = [&](int) {
        if (!tripped && !r.board.executed.empty() && r.board.executed.back() == "G1 Z0.000 F960.0") {
            tripped = true;
            r.board.press('Z');
            r.board.alarm(1);
        }
    };
    double a = calibrate(r.machine, SETTINGS, r.ui);
    CHECK(tripped);
    CHECK_NEAR(a, 180.0, 1e-9);
    CHECK(r.ui.warned_of("on the way back to the origin"));
    CHECK(r.machine.needs_homing);  // so the next job calibrates first
}

TEST(test_calibration_after_a_stop_recovers_the_controller_first) {
    Rig r(true);  // the start-up alarm
    r.board.switch_a_z = 120;
    Script ui({});
    calibrate(r.lathe, SETTINGS, ui);
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ" }));
    CHECK(!r.lathe.needs_homing);
}

TEST(test_calibration_with_the_stop_switch_pressed_moves_nothing) {
    SessionRig r({});
    r.board.press('E');
    CHECK(contains(expect_throw<MachineError>([&] { calibrate(r.machine, SETTINGS, r.ui); }), "stop switch"));
    CHECK(r.board.homings.empty());
}

TEST(test_a_calibration_that_cannot_find_its_switch_is_a_stop) {
    SessionRig r({});
    r.board.homing_fails = true;
    expect_throw<Stopped>([&] { calibrate(r.machine, SETTINGS, r.ui); });
    CHECK(r.machine.needs_homing);
}

TEST(test_a_whole_job_positions_cuts_until_the_blade_touches_then_cuts_to_the_diameter) {
    // Step 3 0.5 mm, Step 4 no; Step 3 0.5 mm more, Step 4 yes; Step 5 20 to 19 mm; Step 6 yes
    SessionRig r({ "0.5", "n", "0.5", "y", "20/19", "y" });
    CutResult  res = r.session.run();
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ" }));  // calibrated first
    CHECK(res.done);
    CHECK_EQ(res.cuts, 3);
    CHECK_NEAR(res.depth_mm, 1.5, 1e-9);  // 0.5, 1.0, then 0.5 on the radius for 1 mm off the diameter
    CHECK_NEAR(res.target_od, 19.0, 1e-9);
    auto in = r.lines_with(" F60.0");  // the moves in to the depth (at the cut feed)
    std::vector<double> ys;
    for (auto& l : in) {
        if (l.rfind("G1 Y", 0) == 0) {
            ys.push_back(gword(l, 'Y'));
        }
    }
    CHECK_EQ(ys.size(), size_t(3));
    CHECK_NEAR(ys[1] - ys[0], 0.5, 1e-6);
    CHECK_NEAR(ys[2] - ys[1], 0.5, 1e-6);
    CHECK(ys[0] > 1.0);  // Step 1 moved the blade toward the tube
    CHECK_EQ(r.lines_with("G1 X").size(), size_t(3));  // every cut turns the tube
    CHECK_NEAR(gword(r.lines_with("G1 X").at(0), 'Z'), res.length_mm, 1e-6);
    CHECK(res.length_mm > 10);
    CHECK_EQ(r.board.executed.back(), std::string("G1 Z0.000 F300.0"));  // back at the origin
    CHECK(r.ui.refused.empty());
    CHECK(r.ui.warned.empty());
}

TEST(test_the_job_tells_the_screen_each_step_with_its_number) {
    SessionRig r({ "0.5", "y", "20/19", "y" });
    r.session.run();
    using S = JobView::Step;
    // the calibration first: at the start, after switches B, C and A, and back at the origin
    std::vector<std::pair<S, int>> want = { { S::Calibrating, 0 }, { S::Calibrating, 0 }, { S::Calibrating, 0 }, { S::Calibrating, 0 },
                                            { S::Calibrating, 0 }, { S::Position, 1 },    { S::Length, 2 },      { S::Depth, 3 },
                                            { S::Cutting, 3 },     { S::Contact, 4 },     { S::Diameters, 5 },   { S::Cutting, 5 },
                                            { S::Result, 6 },      { S::Back, 0 } };
    std::vector<std::pair<S, int>> got;
    for (auto& v : r.ui.views) {
        got.push_back({ v.step, v.number });
    }
    CHECK(got == want);
    const JobView& cut = r.ui.views[8];
    CHECK_NEAR(cut.depth_mm, 0.5, 1e-9);
    CHECK_NEAR(cut.pass_mm, 0.5, 1e-9);
    CHECK_EQ(cut.pass, 1);
    CHECK_EQ(cut.passes, 1);
    CHECK_NEAR(cut.length_mm, std::fabs(cut.z_end - cut.z_start), 1e-9);
    CHECK_NEAR(cut.tube_rpm, 60.0, 1e-9);
    CHECK_NEAR(cut.feed, 60.0, 1e-9);
    const JobView& result = r.ui.views[12];
    CHECK_NEAR(result.current_od, 20.0, 1e-9);
    CHECK_NEAR(result.target_od, 19.0, 1e-9);
}

TEST(test_step_3_refuses_too_little_and_more_than_one_cut) {
    SessionRig r({ "0", "1.5", "0.5", "y", "20/19", "y" });
    r.session.run();
    CHECK((r.ui.refused == std::vector<Refusal> { Refusal::TooSmall, Refusal::MoreThanOneCut }));
    CHECK(r.ui.heard("At most 1.00 mm in one cut."));
    CHECK_EQ(r.session.result.cuts, 2);
}

TEST(test_a_cut_beyond_the_travel_of_y_is_refused) {
    CutSettings short_y = SETTINGS;
    short_y.y_travel_mm = 1.8;  // Step 1 taps the blade 1 mm toward the tube: 0.8 mm of room left
    std::vector<std::string> taps;
    for (int i = 0; i < 10; i++) {
        taps.push_back("Y+");
    }
    taps.push_back("next");
    for (int i = 0; i < 20; i++) {
        taps.push_back("Z+");
    }
    taps.push_back("next");
    SessionRig r({ "0.5", "n", "0.5", "0.2", "y", "20/19", "20/19.8", "y" }, taps, short_y);
    r.session.run();
    // the second 0.5 mm would pass the end of Y; then 1 mm off the diameter would too
    CHECK((r.ui.refused == std::vector<Refusal> { Refusal::NoRoom, Refusal::NoRoom }));
    CHECK(r.ui.heard("Too deep: the blade can go only"));
    CHECK_EQ(r.session.result.cuts, 3);
}

TEST(test_step_5_refuses_a_larger_target_and_splits_a_deep_cut) {
    SessionRig r({ "0.5", "y", "20/21", "/19", "20/17", "y" });
    CutResult  res = r.session.run();
    CHECK((r.ui.refused == std::vector<Refusal> { Refusal::TargetNotSmaller, Refusal::Missing }));
    // 3 mm off the diameter = 1.5 mm on the radius, at most 1 mm a cut: two cuts of 0.75 mm
    std::vector<JobView> cuts;
    for (auto& v : r.ui.views) {
        if (v.step == JobView::Step::Cutting && v.number == 5) {
            cuts.push_back(v);
        }
    }
    CHECK_EQ(cuts.size(), size_t(2));
    CHECK_EQ(cuts[0].pass, 1);
    CHECK_EQ(cuts[1].pass, 2);
    CHECK_EQ(cuts[1].passes, 2);
    CHECK_NEAR(cuts[0].pass_mm, 0.75, 1e-9);
    CHECK_NEAR(cuts[1].depth_mm, 2.0, 1e-9);
    CHECK_NEAR(res.depth_mm, 2.0, 1e-9);
}

TEST(test_no_at_step_6_measures_again_with_both_values_shown) {
    SessionRig r({ "0.5", "y", "20/19", "n", "19.2/19", "y" });
    CutResult  res = r.session.run();
    CHECK_EQ(r.ui.shown.size(), size_t(2));
    CHECK(std::isnan(r.ui.shown[0].first) && std::isnan(r.ui.shown[0].second));  // empty the first time
    CHECK_NEAR(r.ui.shown[1].first, 20.0, 1e-9);                                   // as typed before
    CHECK_NEAR(r.ui.shown[1].second, 19.0, 1e-9);
    CHECK_NEAR(res.depth_mm, 0.5 + 0.5 + 0.1, 1e-9);
    CHECK_EQ(res.cuts, 3);
}

TEST(test_the_same_diameter_twice_asks_step_6_at_once_and_yes_ends_the_job) {
    // Step 5 20 and 20 mm (2026-12-01): no cut, the question of Step 6 straight away; yes ends the job
    SessionRig r({ "0.5", "y", "20/20", "y" });
    CutResult  res = r.session.run();
    CHECK(res.done);
    CHECK_EQ(res.cuts, 1);  // only the cut of Step 3
    CHECK_NEAR(res.depth_mm, 0.5, 1e-9);
    CHECK_NEAR(res.target_od, 20.0, 1e-9);
    CHECK(r.ui.refused.empty());
    using S        = JobView::Step;
    const size_t n = r.ui.views.size();
    std::vector<std::pair<S, int>> tail;
    for (size_t i = n - 3; i < n; i++) {
        tail.push_back({ r.ui.views[i].step, r.ui.views[i].number });
    }
    CHECK((tail == std::vector<std::pair<S, int>> { { S::Diameters, 5 }, { S::Result, 6 }, { S::Back, 0 } }));
    CHECK_NEAR(r.ui.views[n - 2].current_od, 20.0, 1e-9);
    CHECK_NEAR(r.ui.views[n - 2].target_od, 20.0, 1e-9);
    CHECK_EQ(r.board.executed.back(), std::string("G1 Z0.000 F300.0"));  // back at the origin
}

TEST(test_no_after_the_same_diameter_twice_is_step_5_again) {
    SessionRig r({ "0.5", "y", "20/20", "n", "20/19", "y" });
    CutResult  res = r.session.run();
    CHECK(res.done);
    CHECK_EQ(res.cuts, 2);  // Step 3, then one cut of Step 5
    CHECK_EQ(r.ui.shown.size(), size_t(2));
    CHECK_NEAR(r.ui.shown[1].first, 20.0, 1e-9);  // as typed before
    CHECK_NEAR(r.ui.shown[1].second, 20.0, 1e-9);
    CHECK_NEAR(res.depth_mm, 0.5 + 0.5, 1e-9);
    CHECK_NEAR(res.target_od, 19.0, 1e-9);
    CHECK(r.ui.refused.empty());
}

TEST(test_taps_move_small_steps_and_holding_moves_until_let_go) {
    SessionRig r({});
    calibrate(r.machine, SETTINGS, r.ui);
    // up twice, down once, a left tap (not this step's axis), then hold up for a while
    r.ui.jogs = { "Y+", "Y+", "Y-", "Z+", "Y+hold", "wait", "wait", "wait", "release", "next" };
    arrows(r.machine, SETTINGS, r.ui, "Y");
    auto j = r.lines_with("$J=");
    CHECK_EQ(j.size(), size_t(4));
    CHECK_EQ(j[0], std::string("$J=G91 Y0.1000 F120"));
    CHECK_EQ(j[1], std::string("$J=G91 Y0.1000 F120"));
    CHECK_EQ(j[2], std::string("$J=G91 Y-0.1000 F120"));
    CHECK_EQ(j[3], std::string("$J=G90 G21 Y100.0000 F120"));  // held: toward the end of Y, until let go
    CHECK(r.board.cancels >= 1);
    CHECK_NEAR(r.board.pos[2], 0.0, 1e-9);  // Z did not move
    CHECK(r.board.pos[1] > 1.0 && r.board.pos[1] < 10.0);
    CHECK_EQ(r.board.state, std::string("Idle"));
}

TEST(test_holding_away_from_the_tube_speeds_up_but_never_toward_it) {
    SessionRig r({});
    calibrate(r.machine, SETTINGS, r.ui);
    r.board.jog_step = 0.1;
    std::vector<std::string> jogs = { "Y+hold" };
    for (int i = 0; i < 40; i++) {
        jogs.push_back("wait");
    }
    jogs.push_back("release");
    jogs.push_back("Y-hold");
    for (int i = 0; i < 40; i++) {
        jogs.push_back("wait");
    }
    jogs.push_back("release");
    jogs.push_back("next");
    r.ui.jogs = jogs;
    arrows(r.machine, SETTINGS, r.ui, "Y");
    auto j = r.lines_with("$J=G90");
    CHECK_EQ(j.size(), size_t(3));
    CHECK_EQ(j[0], std::string("$J=G90 G21 Y100.0000 F120"));  // toward the tube: slow all along
    CHECK_EQ(j[1], std::string("$J=G90 G21 Y0.0000 F120"));    // away: slow at first,
    CHECK_EQ(j[2], std::string("$J=G90 G21 Y0.0000 F480"));    // then faster
}

TEST(test_with_switch_a_known_the_arrows_of_step_2_stop_just_before_it) {
    SessionRig r({ "0.5", "y", "20/19", "y" });
    r.board.switch_a_z = 20;  // the long hold of Step 2 would reach it
    CutResult res      = r.session.run();
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ" }));  // no stop, no second calibration
    CHECK_NEAR(res.length_mm, 19.0, 1e-9);                                  // 1 mm short of A
    CHECK(!r.lines_with("$J=G90 G21 Z19.0000").empty());                   // the hold went no farther
    CHECK_NEAR(gword(r.lines_with("G1 X").at(0), 'Z'), 19.0, 1e-9);
    CHECK(r.ui.warned.empty());
}

TEST(test_switch_a_touched_in_step_2_all_the_same_ends_the_length_just_before_it) {
    SessionRig r({ "0.5", "y", "20/19", "y" });
    // A is found at 180 by the calibration, then touched at 20 (as if steps had been lost)
    r.ui.on_jog = [&](const std::string& j) {
        if (j == "Z+hold") {
            r.board.switch_a_z = 20;
        }
    };
    CutResult res = r.session.run();
    // calibrated at the start, and again after A (the stop lost the position)
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ", "$HY", "$HZ" }));
    CHECK_NEAR(res.length_mm, 19.0, 1e-9);  // 1 mm short of A
    CHECK(!r.lines_with("G1 Z19.000 F300.0").empty());  // back to just before A, then in to Step 1's Y
    CHECK_NEAR(gword(r.lines_with("G1 X").at(0), 'Z'), 19.0, 1e-9);
    CHECK(r.ui.warned.empty());  // planned: a message, no warning
    CHECK(r.ui.heard("Switch A at Z 20.0"));
}

TEST(test_another_switch_in_step_2_is_a_stop_not_the_end_of_the_length) {
    SessionRig r({ "0.5", "y" });
    r.ui.on_jog = [&](const std::string& j) {
        if (j == "wait" && r.board.pos[2] > 5) {
            r.board.press('Y');
            r.board.alarm(1);  // switch B (a hard limit), not A
        }
    };
    expect_throw<Stopped>([&] { r.session.run(); });
    CHECK_EQ(r.session.result.cuts, 0);
}

TEST(test_abort_ends_the_job_where_it_is) {
    SessionRig r({ "0.5", "y" });
    r.ui.on_ask = [&](const std::string& prompt) {
        if (contains(prompt, "touching")) {
            r.ui.abort = true;  // Abort on Step 4, confirmed
        }
    };
    bool quit = false;
    try {
        r.session.run();
    } catch (const Quit&) {
        quit = true;
    }
    CHECK(quit);
    CHECK_EQ(r.session.result.cuts, 1);
    CHECK(r.lines_with("G1 Y0.000 F300.0").empty());  // not sent back to the origin (the job's way back)
}

TEST(test_abort_while_an_arrow_is_held_stops_the_move) {
    SessionRig r({});
    calibrate(r.machine, SETTINGS, r.ui);
    r.ui.jogs   = { "Y+hold", "wait", "wait", "wait", "wait" };
    r.ui.on_jog = [&](const std::string&) {
        if (r.ui.jogs.size() == 1) {
            r.ui.abort = true;
        }
    };
    bool quit = false;
    try {
        arrows(r.machine, SETTINGS, r.ui, "Y");
    } catch (const Quit&) {
        quit = true;
    }
    CHECK(quit);
    CHECK(r.board.cancels >= 1);
    CHECK_EQ(r.board.state, std::string("Idle"));
}

TEST(test_a_switch_on_the_way_back_is_a_warning_and_the_job_is_still_done) {
    SessionRig r({ "0.5", "y", "20/19", "y" });
    bool       tripped = false;
    r.board.on_poll    = [&](int) {
        // during the way back (its first move: out to Y 0; a cut only goes out to Step 1's Y - 2 mm)
        if (!tripped && !r.board.executed.empty() && r.board.executed.back() == "G1 Y0.000 F300.0") {
            tripped = true;
            r.board.press('Z');
            r.board.alarm(1);
        }
    };
    CutResult res = r.session.run();
    CHECK(tripped);
    CHECK(res.done);
    CHECK(r.ui.warned_of("On the way back to the origin"));
    CHECK(r.ui.warned_of("Pressed now: switch C."));
    CHECK(r.machine.needs_homing);
}

TEST(test_a_stop_the_operator_made_is_a_message_not_a_warning) {
    SessionRig r({ "0.5", "y", "20/19", "y" });
    r.ui.on_purpose = true;
    bool tripped    = false;
    r.board.on_poll = [&](int) {
        if (!tripped && !r.board.executed.empty() && r.board.executed.back() == "G1 Y0.000 F300.0") {
            tripped = true;
            r.board.alarm(1);
        }
    };
    r.session.run();
    CHECK(tripped);
    CHECK(r.ui.warned.empty());
    CHECK(r.ui.heard("On the way back to the origin"));
}

TEST(test_a_job_on_a_calibrated_machine_does_not_calibrate_again) {
    SessionRig r({ "0.5", "y", "20/19", "y" });
    calibrate(r.machine, SETTINGS, r.ui);
    r.session.run();
    CHECK_EQ(r.board.homings.size(), size_t(2));
}

TEST(test_the_manual_page_calibrates_first_then_follows_the_arrows) {
    SessionRig r({});
    r.ui.jogs = { "Z+", "Y+", "next" };
    manual_moves(r.machine, SETTINGS, r.ui);
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ" }));
    auto j = r.lines_with("$J=");
    CHECK_EQ(j.size(), size_t(2));
    CHECK_EQ(j[0], std::string("$J=G91 Z1.0000 F120"));
    CHECK_EQ(j[1], std::string("$J=G91 Y0.1000 F120"));
}

TEST(test_back_to_zero_takes_the_blade_out_then_along_to_the_origin_of_the_last_calibration) {
    SessionRig r({});
    // about 4 mm toward the tube and 6 mm along it, then Back to zero
    std::vector<std::string> jogs = { "Y+hold", "wait", "wait", "wait", "release", "Z+hold", "wait", "wait", "wait", "wait", "wait", "release", "zero" };
    for (int i = 0; i < 40; i++) {
        jogs.push_back("wait");
    }
    jogs.push_back("next");
    r.ui.jogs = jogs;
    manual_moves(r.machine, SETTINGS, r.ui);  // calibrates first: that sets the zero
    CHECK((r.board.homings == std::vector<std::string> { "$HY", "$HZ" }));  // and only that: no homing to go back
    auto j = r.lines_with("$J=G90");
    CHECK(j.size() >= 4);
    CHECK_EQ(j[j.size() - 2], std::string("$J=G90 G21 Y0.0000 F480"));  // out from the tube first,
    CHECK_EQ(j.back(), std::string("$J=G90 G21 Z0.0000 F480"));          // then along it
    Status s = r.machine.status();
    CHECK_NEAR(s.mpos[1], 0.0, 1e-9);
    CHECK_NEAR(s.mpos[2], 0.0, 1e-9);
    // the screen shows the way back (its button turns into Stop), then the arrows again
    size_t n = r.ui.views.size();
    CHECK(r.ui.views[n - 2].step == JobView::Step::Back);
    CHECK(r.ui.views[n - 1].step == JobView::Step::None);
    CHECK(r.ui.heard("the blade is at the origin"));
}

TEST(test_back_to_zero_pressed_again_stops_the_blade_where_it_is) {
    SessionRig r({});
    calibrate(r.machine, SETTINGS, r.ui);
    std::vector<std::string> jogs = { "Z+hold" };
    for (int i = 0; i < 10; i++) {
        jogs.push_back("wait");
    }
    // Y is at 0 already, so only Z goes back; stopped on the way, then a tap works again
    for (auto w : { "release", "zero", "wait", "wait", "zero", "Y+", "wait", "next" }) {
        jogs.push_back(w);
    }
    r.ui.jogs = jogs;
    int cancels_before = r.board.cancels;
    manual_moves(r.machine, SETTINGS, r.ui);
    CHECK(r.lines_with("$J=G90 G21 Y0").empty());
    CHECK_EQ(r.lines_with("$J=G90 G21 Z0.0000 F480").size(), size_t(1));
    CHECK_EQ(r.board.cancels - cancels_before, 2);  // let go of the arrow, and the stop
    Status s = r.machine.status();
    CHECK(s.mpos[2] > 1.0);  // stopped before the origin
    CHECK_EQ(r.lines_with("$J=G91 Y0.1000").size(), size_t(1));
    CHECK(r.ui.heard("Back to zero: stopped."));
    CHECK(r.ui.views.back().step == JobView::Step::None);
}

TEST(test_back_to_zero_does_nothing_in_the_steps_of_a_job) {
    SessionRig r({});
    calibrate(r.machine, SETTINGS, r.ui);
    r.ui.jogs = { "Y+", "wait", "zero", "wait", "wait", "next" };
    arrows(r.machine, SETTINGS, r.ui, "Y");  // as in Step 1
    CHECK(r.lines_with("$J=G90").empty());
    CHECK_NEAR(r.machine.status().mpos[1], 0.1, 1e-9);
}

TEST(test_the_x_test_turns_x_alone_at_the_speed_for_the_time_in_one_jog) {
    Rig    r;
    Script ui({});
    // 240 rev/min for 60 s: 240 turns, one jog (no move may turn more than 1000: 2026-11-27)
    CHECK_NEAR(x_test(r.lathe, 240, 60, 1, ui), 240.0, 1e-9);
    CHECK_EQ(r.board.executed.back(), std::string("$J=G91 X240.0000 F240"));
    CHECK_NEAR(x_test(r.lathe, 30, 10, -1, ui), 5.0, 1e-9);  // the other way: 30 rev/min for 10 s
    CHECK_EQ(r.board.executed.back(), std::string("$J=G91 X-5.0000 F30"));
    CHECK(ui.heard("counted -5.00 turns"));
    CHECK(r.lathe.needs_homing);  // X alone: Y and Z are not calibrated by it
}

TEST(test_an_x_test_out_of_range_moves_nothing) {
    Rig    r;
    Script ui({});
    CHECK(contains(expect_throw<MachineError>([&] { x_test(r.lathe, 60, 4, 1, ui); }), "5 to 60 s"));
    CHECK(contains(expect_throw<MachineError>([&] { x_test(r.lathe, 60, 61, 1, ui); }), "5 to 60 s"));
    CHECK(contains(expect_throw<MachineError>([&] { x_test(r.lathe, 0.5, 10, 1, ui); }), "at least 1 rev/min"));
    CHECK(contains(expect_throw<MachineError>([&] { x_test(r.lathe, 1200, 60, 1, ui); }), "more than one move"));
    CHECK(r.board.executed.empty());
}

TEST(test_the_x_test_unlocks_the_start_up_alarm_first) {
    Rig    locked(true);  // start-up alarm
    Script ui({});
    x_test(locked.lathe, 60, 5, 1, ui);
    CHECK_EQ(locked.board.executed.back(), std::string("$J=G91 X5.0000 F60"));
    CHECK(ui.heard("controller unlocked"));
    CHECK(locked.lathe.needs_homing);  // Y and Z still need calibrating
}

TEST(test_the_pressed_switches_are_named_from_the_inputs) {
    Status s;
    CHECK_EQ(switch_note(s), std::string(""));
    s.pins = "Z";
    CHECK_EQ(switch_note(s), std::string(" Pressed now: switch C."));
    s.pins = "PY";
    CHECK_EQ(switch_note(s), std::string(" Pressed now: switch B and A."));
}

TEST(test_the_newest_alarm_after_a_mark_is_found) {
    Rig r;
    r.lathe.status();
    size_t mark = r.lathe.link.unsolicited.size();
    CHECK_EQ(r.lathe.last_alarm(mark), -1);
    r.board.alarm(1);
    r.board.say("ALARM:18");
    r.lathe.status();
    CHECK_EQ(r.lathe.last_alarm(mark), 18);
    CHECK(contains(r.lathe.stop_reason(r.lathe.status(), mark), "alarm 18: switch A"));
    CHECK_EQ(r.lathe.last_alarm(r.lathe.link.unsolicited.size()), -1);  // nothing newer
}

TEST(test_a_box_takes_no_more_digits_than_its_largest_value_has) {
    const EntryRule um5 { 1, 99999, 0 };  // Step 5, in µm
    std::string     s;
    for (char k : std::string("999999999")) {
        s = type_key(s, k, um5);
    }
    CHECK_EQ(s, std::string("99999"));  // five digits, then the keypad refuses the rest
    CHECK_EQ(type_key(s, '.', um5), s);  // whole µm: no point
    CHECK_EQ(type_key(s, '<', um5), std::string("9999"));
    CHECK_EQ(type_key("0", '7', um5), std::string("7"));  // no leading zero
    const EntryRule rpm { 1, 240, 1 };  // the spindle speed on the Preference page
    s.clear();
    for (char k : std::string("2400.55")) {
        s = type_key(s, k, rpm);
    }
    CHECK_EQ(s, std::string("240.5"));  // three digits, one point, one decimal
    CHECK_EQ(type_key("", '.', rpm), std::string("0."));
    CHECK_EQ(whole_digits({ 10, 1000, 0 }), 4);  // Step 3 with max_pass_mm 1.0
    CHECK_EQ(whole_digits({ 5, 60, 1 }), 2);     // the X test's time
    CHECK_EQ(whole_digits({ 1, 960, 1 }), 3);    // the gantry speed
    CHECK_EQ(whole_digits({ 0, 0.5, 0 }), 1);
}

TEST(test_a_value_in_a_box_is_never_shown_in_exponent_form) {
    CHECK_EQ(entry_text(99999999, 1), std::string("99999999"));  // "%g" showed "1e+08"
    CHECK_EQ(entry_text(180.0, 1), std::string("180"));
    CHECK_EQ(entry_text(9.876 * 1000, 0), std::string("9876"));  // a diameter in mm, shown in µm
    CHECK_EQ(entry_text(0.5, 1), std::string("0.5"));
    CHECK_EQ(entry_text(1e12, 0), std::string(""));  // too long for a box
    CHECK_EQ(entry_text(NAN, 1), std::string(""));
}

TEST(test_a_box_in_micrometres_is_read_as_millimetres) {
    CHECK_NEAR(um_to_mm("12"), 0.012, 1e-12);
    CHECK_NEAR(um_to_mm("9876"), 9.876, 1e-12);
    CHECK(std::isnan(um_to_mm("")));
    CHECK(std::isnan(um_to_mm(".")));
    CHECK(std::isnan(um_to_mm("1e5")));
    CHECK(std::isnan(um_to_mm("1.2.3")));
}

TEST(test_step_5_refuses_a_diameter_above_the_largest_the_screen_takes) {
    // 100 mm is more than 99999 µm (five digits); the larger target is refused for its size first
    SessionRig r({ "0.5", "y", "100/19", "20/100", "20/19", "y" });
    CutResult  res = r.session.run();
    CHECK((r.ui.refused == std::vector<Refusal> { Refusal::DiameterTooLarge, Refusal::DiameterTooLarge }));
    CHECK(r.ui.heard("at most 99.999 mm"));
    CHECK(res.done);
    CHECK_EQ(res.cuts, 2);  // Step 3's cut and the one from 20 to 19 mm
}

TEST(test_settings_that_make_no_sense_are_refused) {
    CHECK(SETTINGS.problem().empty());
    CutSettings s = SETTINGS;
    s.max_pass_mm = 0;
    CHECK(!s.problem().empty());
    s             = SETTINGS;
    s.max_pass_mm = 20;
    CHECK(!s.problem().empty());
    s                     = SETTINGS;
    s.cut_feed_mm_per_min = -1;
    CHECK(!s.problem().empty());
    s                        = SETTINGS;
    s.travel_feed_mm_per_min = 0;
    CHECK(contains(s.problem(), "travel_feed_mm_per_min"));
    s                          = SETTINGS;
    s.switch_a_feed_mm_per_min = 0;
    CHECK(contains(s.problem(), "switch_a_feed_mm_per_min"));
    s                                    = SETTINGS;
    s.calibration_return_feed_mm_per_min = 0;
    CHECK(contains(s.problem(), "calibration_return_feed_mm_per_min"));
    s                 = SETTINGS;
    s.z_cut_direction = 0;
    CHECK(!s.problem().empty());
    s          = SETTINGS;
    s.tube_rpm = 0;
    CHECK(!s.problem().empty());
    s                    = SETTINGS;
    s.switch_a_margin_mm = -1;
    CHECK(!s.problem().empty());
    s             = SETTINGS;
    s.y_travel_mm = 0;
    CHECK(!s.problem().empty());
}

// ---------------------------------------------------------------- main

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    int failed = 0;
    for (auto& t : tests()) {
        try {
            t.fn();
            std::printf("  ok    %s\n", t.name);
        } catch (const Failure& f) {
            failed++;
            std::printf("  FAIL  %s\n        %s\n", t.name, f.what.c_str());
        } catch (const std::exception& e) {
            failed++;
            std::printf("  FAIL  %s\n        unexpected exception: %s\n", t.name, e.what());
        } catch (...) {
            failed++;
            std::printf("  FAIL  %s\n        unexpected exception\n", t.name);
        }
    }
    std::printf("%zu tests, %d failed\n", tests().size(), failed);
    return failed ? 1 : 0;
}
