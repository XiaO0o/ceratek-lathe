// Ceratek lathe screen: the touchscreen, as Kou designed it (2026-11-30: Ceratek-DEMO.html, made
// at 320 x 240 and scaled here to the 480 x 320 screen; the flow from the group's discussion).
//
// Pages: the boot screen, the calibration (by itself at power-on), the main menu (Recalibration,
// New Job, Manual Control, Preference), the six steps of a job with Abort, the manual page with
// its arrows and Back to zero (and the X-motor test), the preferences (spindle and gantry speed,
// language, beep),
// and a page for a stop nobody planned. English or French; the fonts are made from Roboto
// (Fonts.h).
//
// The job (core/Session) runs on its own task and talks to the screen only through the Ui
// interface. The screen task draws the pages and reads the touches.
#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <cmath>
#include <deque>
#include <string>
#include <vector>

#include "Display.h"
#include "core/Entry.h"
#include "core/Session.h"

namespace lathe {

    class LatheScreen;

    class TouchUi : public Ui {
    public:
        explicit TouchUi(LatheScreen& owner);
        void start();

        // Ui, called on the job task
        void     say(const std::string& text) override;
        void     refuse(Refusal why, double value) override;
        double   ask_number(const std::string& prompt) override;
        bool     confirm(const std::string& prompt) override;
        void     ask_diameters(double& current, double& target) override;
        JogEvent next_jog() override;
        bool     aborted() override;
        void     warn(const std::string& text) override;  // the stop page and three beeps
        bool     stopped_on_purpose() override;
        bool     rotation_on() override { return true; }  // the tube turns in every cut, and only then
        void     view(const JobView& v) override;

    private:
        enum class Ask { None, Number, Confirm, Diameters };
        enum class Page { Boot, Calibration, Menu, Position, Length, Depth, Cutting, Contact, Diameters, Result, Back, Busy, Abort, Manual, XTest, Preference, Warning };
        enum class Style { Menu, MenuPrimary, Primary, Secondary, Jog, Key, KeyDel, Yes, No, Abort, AbortYes, Field, Language, Toggle, Choice };
        enum class Font { R16, R18, M18, M21, M25, R30, B34, M13, COUNT };

        enum ButtonId {
            B_NONE = 0,
            B_RECALIBRATE,  // main menu
            B_NEW_JOB,
            B_MANUAL,
            B_PREFERENCE,
            B_WARN,  // the warning sign on the main menu
            B_NEXT,  // the job
            B_ABORT,
            B_ABORT_YES,
            B_ABORT_NO,
            B_CONFIRM,
            B_YES,
            B_NO,
            B_KEY_0,  // B_KEY_0 .. B_KEY_9 are consecutive
            B_KEY_9 = B_KEY_0 + 9,
            B_KEY_POINT,
            B_KEY_DEL,
            B_FIELD_0,  // Step 5 and the preferences: the two boxes
            B_FIELD_1,
            B_JOG_UP,  // the arrows
            B_JOG_DOWN,
            B_JOG_LEFT,
            B_JOG_RIGHT,
            B_MAIN_MENU,
            B_LANGUAGE,  // preferences
            B_BEEP,
            B_XTEST,  // manual page
            B_TOUCH,
            B_ZERO,   // manual page: Back to zero (Stop while the blade goes back)
            B_STOP,  // the calibration's own stop
            B_XT_CCW,   // the X-motor test: turn counter-clockwise,
            B_XT_CW,    //   clockwise,
            B_XT_STOP,  //   stop,
            B_XT_BACK,  //   back to the main menu
        };

        // What the job task is asked to do.
        enum class Do { Calibrate, Job, Manual, XTest };
        struct Command {
            Do     what;
            double rpm;        // X test: the speed,
            double seconds;    //   how long,
            int    direction;  //   +1 forward (+X), -1 backward
        };

        struct Button {
            int         id = B_NONE;
            int16_t     x = 0, y = 0, w = 0, h = 0;
            std::string label;
            bool        enabled  = true;
            Style       style    = Style::Secondary;
            int         icon     = -1;     // menu buttons and arrows
            bool        selected = false;  // a chosen box or speed
            bool        invalid  = false;  // a box whose value cannot be used
            bool        hidden   = false;  // a touch area over a picture: not drawn
        };
        static bool is_jog(int id) { return id >= B_JOG_UP && id <= B_JOG_RIGHT; }

        // job task
        static void job_task(void* self);
        void        job_loop();
        std::string wait_answer(Ask kind, const std::string& prompt);

        // screen task
        static void screen_task(void* self);
        void        screen_loop();
        void        bring_up_display();
        lgfx::LGFX_Sprite* reuse(lgfx::LGFX_Sprite*& sp, int w, int h);  // a picture kept for the next frame
        void        load_fonts();
        void        use(Font f);
        Page        page_now();
        void        draw_page(Page p);
        void        animate(Page p);
        void        on_button(int id);
        void        on_touch(int32_t x, int32_t y, bool down);
        void        answer(const std::string& text, bool quit = false);
        void        send_command(Do what, double rpm = 0, double seconds = 0, int direction = 1);
        void        update_beeper();
        void        watch_idle_stops();
        void        update_estop_banner(bool force);
        bool        machine_moving();
        const char* tx(int id) const;

        // drawing helpers
        void text(const std::string& s, int x, int y, Font f, uint16_t fg, uint16_t bg, lgfx::textdatum_t datum = lgfx::top_left);
        int  text_width(const std::string& s, Font f);
        int  lines(const std::string& s, int x, int y, int line_h, Font f, uint16_t fg, uint16_t bg, int max_w = 0, int max_lines = 9);
        void spaced(const std::string& s, int cx, int y, Font f, uint16_t fg, uint16_t bg, int spacing);
        void draw_button(const Button& b, bool pressed = false);
        void add_button(const Button& b);
        int  hit(int32_t x, int32_t y) const;
        void draw_icon(int icon, int x, int y, int size, uint16_t color, uint16_t bg);
        void draw_sign(int x, int y, int size, uint16_t bg);  // the yellow warning sign
        void draw_job_header(int number, bool abort_button = true);
        void draw_keypad(int x, int y);
        void draw_entry();
        void draw_fields();
        void field_label(int word, double lo, double hi, int y);  // a box's name and its range
        bool field_limits(int i, double& lo, double& hi);         // the preferences and the X test
        EntryRule entry_rule(int i);                              // what box i of the page takes
        void draw_footer(bool next_enabled);

        // pages
        void draw_boot(uint32_t ms);
        void draw_calibration();
        void draw_menu();
        void draw_position(bool along);
        void draw_depth();
        void draw_cutting();
        void draw_question(Page p);  // Contact, Result, Abort
        void draw_diameters();
        void draw_back();
        void draw_manual();
        void draw_xtest();
        void draw_preference();
        void draw_warning();

        // the pictures
        void tube_scene(lgfx::LovyanGFX& g, int ox, int oy, int bx, int by, double k);
        void blade(lgfx::LovyanGFX& g, double cx, double cy, double k, uint16_t bg);
        void animate_blade(bool along, uint32_t ms);
        void draw_cut_scene();
        void update_cut(bool force);
        void draw_face(double angle);
        void draw_stripes(double angle);
        void draw_cut_blade(int x);
        uint16_t steel(double t);  // the tube's colour from its top (0) to its bottom (1)
        int      mx(int x, int cx) const;  // mirrored around cx when switch C is on the left

        // settings kept in flash: spindle (tube) rev/min, gantry (cut) mm/min, language, beep
        void        load_prefs();
        void        save_prefs();
        CutSettings settings_now();

        LatheScreen& _owner;
        Display      _lcd;

        // shared between the tasks, under _mutex
        SemaphoreHandle_t       _mutex;
        SemaphoreHandle_t       _answer_ready;
        QueueHandle_t           _commands;
        std::deque<std::string> _log;
        uint32_t                _version     = 1;  // rises with every change the page shows
        Ask                     _ask         = Ask::None;
        std::string             _prompt;
        std::string             _answer;
        bool                    _quit        = false;
        uint32_t                _question    = 0;  // rises with every question asked
        double                  _initial[2]  = { NAN, NAN };  // Step 5: the values shown first
        std::string             _refusal;              // why the last value was refused (cleared by the next answer)
        JobView                 _view;                 // the job's step and numbers
        bool                    _running     = false;  // a job is in progress
        bool                    _busy        = false;  // a calibration, the manual page's moves or an X test is in progress
        bool                    _manual      = false;  // the manual page is open
        bool                    _xtest       = false;  // the X-motor test page is open
        bool                    _xt_turning  = false;  // an X test runs
        std::string             _xt_note;              // the X test's latest news, above the keypad
        bool                    _pref        = false;  // the preference page is open
        bool                    _calibrated  = false;  // calibrated since power-on, and no stop since
        bool                    _abort       = false;  // Abort was confirmed
        bool                    _abort_asked = false;  // the Abort page is up (the machine is held)
        bool                    _operator_stop = false;  // Stop (calibration) or an X test reset: no warning
        bool                    _stop_handled  = false;  // the alarm now showing has been dealt with
        bool                    _alert       = false;    // the stop page shows once nothing runs
        bool                    _sign_open   = false;    // the menu's warning sign was tapped: why the machine is not calibrated
        bool                    _alert_beeped = false;   // a warning (three beeps) rather than a problem
        std::string             _alert_text;
        int                     _beep_request = 0;
        bool                    _boot_done   = false;   // the boot screen has been shown
        TickType_t              _cal_done_until = 0;    // "Calibration complete" stays up until then
        double                  _a_mm = 0;              // switch C to switch A, from the last calibration (0: unknown)
        std::deque<JogEvent>    _jogs;                  // the arrows, for the job task

        // screen task only
        Page                _page = Page::Boot;
        uint32_t            _drawn_version = 0;
        std::vector<Button> _buttons;
        int                 _down_id   = B_NONE;  // the button the finger is on
        TickType_t          _down_at   = 0;
        bool                _jog_held  = false;   // an arrow held long enough to move on
        TickType_t          _ignore_until = 0;
        TickType_t          _anim_next = 0;
        bool                _estop_shown = false;
        std::string         _entry;               // the keypad's value (Step 3)
        uint32_t            _entry_question = 0;
        std::string         _field[2];            // Step 5, the preferences and the X test: the two boxes
        int                 _field_sel = 0;
        uint32_t            _field_question = 0;
        std::string         _field_error;         // the preferences and the X test: why a value cannot be used
        std::string         _xt_value[2];         // the X test's time and speed, kept for its next visit
        TickType_t          _xt_stop_check = 0;
        bool                _want_touch_calibration = false;
        // the cut's picture
        double              _cut_angle = 0;
        double              _cut_done  = 0;       // mm of the length cut so far (never goes back)
        double              _cut_x0    = 0;       // X when the cut's page opened: the cut starts when X turns
        bool                _cut_x0_set = false;
        int                 _cut_blade_x = -1;    // where the blade was last drawn
        int                 _cut_trail_x = -1;
        int                 _stripe_rows[3] = { -1, -1, -1 };
        std::string         _cut_text;
        int                 _cut_bar = -1;
        double              _cut_key = -1;        // which cut the picture belongs to (depth and pass)
        int                 _cal_axes_drawn = -1;
        bool                _boot_second = false;
        lgfx::LGFX_Sprite*  _anim_sprite  = nullptr;  // Steps 1 and 2: the blade's hint
        lgfx::LGFX_Sprite*  _blade_sprite = nullptr;  // the cut: the blade
        // buzzer and the idle watch
        int                 _beeps_left = 0;
        bool                _beep_on    = false;
        TickType_t          _beep_next  = 0;
        TickType_t          _click_until = 0;
        bool                _watch_valid = false;
        bool                _watch_alarm = false;
        TickType_t          _last_release = 0;
        Machine* volatile   _machine = nullptr;

        // settings (screen and job task; written only with nothing moving)
        volatile double _tube_rpm = 0;
        volatile double _cut_feed = 0;
        volatile int    _lang     = 0;  // 0 English, 1 French
        volatile bool   _beep     = false;

        lgfx::PointerWrapper _font_data[int(Font::COUNT)];
        lgfx::VLWfont        _fonts[int(Font::COUNT)];
    };

}  // namespace lathe
