// Ceratek lathe screen: the pages and the job task. See TouchUi.h.
#include "TouchUi.h"

#include "Config.h"  // X_AXIS, Y_AXIS, Z_AXIS
#include "Fonts.h"
#include "LatheScreen.h"
#include "Logging.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <nvs.h>

namespace lathe {

    namespace {
        // RGB565 from #rrggbb (the colours of Kou's mock-up)
        constexpr uint16_t rgb(uint32_t hex) {
            return uint16_t((((hex >> 19) & 0x1F) << 11) | (((hex >> 10) & 0x3F) << 5) | ((hex >> 3) & 0x1F));
        }
        constexpr uint16_t PAPER       = rgb(0xf5f8fc);
        constexpr uint16_t HOME_BG     = rgb(0xf2f6fb);
        constexpr uint16_t PANEL       = rgb(0xf1f6fb);  // the keypad pages' left side
        constexpr uint16_t WHITE       = rgb(0xffffff);
        constexpr uint16_t INK         = rgb(0x19324d);
        constexpr uint16_t INK2        = rgb(0x1e3b55);
        constexpr uint16_t INK3        = rgb(0x21435f);
        constexpr uint16_t MUTED       = rgb(0x64788c);
        constexpr uint16_t READY       = rgb(0x60778c);
        constexpr uint16_t CAPTION     = rgb(0x6d8294);
        constexpr uint16_t STATUS      = rgb(0x627b90);
        constexpr uint16_t LINE        = rgb(0xd4e0eb);
        constexpr uint16_t SCENE_EDGE  = rgb(0xe1e9f1);
        constexpr uint16_t FOOT_LINE   = rgb(0xdde7ef);
        constexpr uint16_t BLUE        = rgb(0x176db0);
        constexpr uint16_t JOG         = rgb(0x197bb9);
        constexpr uint16_t JOG_EDGE    = rgb(0x14649e);
        constexpr uint16_t JOG_SHADE   = rgb(0x125586);
        constexpr uint16_t JOG_DOWN    = rgb(0x105b91);
        constexpr uint16_t MENU_EDGE   = rgb(0xc8d8e7);
        constexpr uint16_t MENU_TEXT   = rgb(0x234460);
        constexpr uint16_t MENU_ICON   = rgb(0x4382ad);
        constexpr uint16_t BRAND       = rgb(0x15334e);
        constexpr uint16_t LOGO_LIGHT  = rgb(0x7ec8fa);
        constexpr uint16_t BRAND_SMALL = rgb(0xa4c1d7);
        constexpr uint16_t LOGO_BLUE   = rgb(0x187ab8);
        constexpr uint16_t KEY_BG      = rgb(0xf2f6fa);
        constexpr uint16_t KEY_EDGE    = rgb(0xcddce8);
        constexpr uint16_t KEY_TEXT    = rgb(0x244969);
        constexpr uint16_t DEL_BG      = rgb(0xfff7e9);
        constexpr uint16_t DEL_EDGE    = rgb(0xecdcbd);
        constexpr uint16_t DEL_TEXT    = rgb(0x86612d);
        constexpr uint16_t FIELD_EDGE  = rgb(0xb8ccde);
        constexpr uint16_t FIELD_SEL   = rgb(0x1979be);
        constexpr uint16_t FIELD_TEXT  = rgb(0x123b5c);
        constexpr uint16_t LABEL       = rgb(0x49647e);
        constexpr uint16_t PREF_LABEL  = rgb(0x4b6680);
        constexpr uint16_t ERROR_RED   = rgb(0xad4938);
        constexpr uint16_t WARN_BG     = rgb(0xfff1da);
        constexpr uint16_t WARN_EDGE   = rgb(0xe3c38e);
        constexpr uint16_t WARN_TEXT   = rgb(0x885514);
        constexpr uint16_t BAD_EDGE    = rgb(0xc18c3b);
        constexpr uint16_t BAD_BG      = rgb(0xfffaf0);
        constexpr uint16_t YES_GREEN   = rgb(0x177a67);
        constexpr uint16_t NO_EDGE     = rgb(0xc0d0df);
        constexpr uint16_t NO_TEXT     = rgb(0x4c657d);
        constexpr uint16_t ABORT_EDGE  = rgb(0xd5a9a4);
        constexpr uint16_t ABORT_BG    = rgb(0xfff6f4);
        constexpr uint16_t ABORT_TEXT  = rgb(0xa44338);
        constexpr uint16_t ABORT_RED   = rgb(0xa94d42);
        constexpr uint16_t EXPLAIN     = rgb(0x667d91);
        constexpr uint16_t PILL_TEXT   = rgb(0x145a8e);
        constexpr uint16_t PILL_BG     = rgb(0xe5f0f9);
        constexpr uint16_t PILL_EDGE   = rgb(0xd0e2f0);
        constexpr uint16_t TRACK       = rgb(0xdce7f1);
        constexpr uint16_t FILL        = rgb(0x207eb9);
        constexpr uint16_t PERCENT     = rgb(0x1a618f);
        constexpr uint16_t CAL_TRACK   = rgb(0xdae5ee);
        constexpr uint16_t CAL_FILL    = rgb(0x197db8);
        constexpr uint16_t CHECK       = rgb(0x178064);
        constexpr uint16_t SPIN_RING   = rgb(0xd8e5ee);
        constexpr uint16_t SPIN_ARC    = rgb(0x267aaf);
        constexpr uint16_t PENDING     = rgb(0xa9bbca);
        constexpr uint16_t PLEASE      = rgb(0x63788d);
        constexpr uint16_t SMALL_STAT  = rgb(0x647b90);
        constexpr uint16_t SIGN_YELLOW = rgb(0xffdc52);
        constexpr uint16_t SIGN_EDGE   = rgb(0x2d342c);
        constexpr uint16_t SIGN_RED    = rgb(0xee4c40);
        constexpr uint16_t BOOT_SUB    = rgb(0x71859a);
        constexpr uint16_t BOOT_LINE   = rgb(0xd9e6f1);
        constexpr uint16_t BOOT_SEG    = rgb(0x2283c2);
        constexpr uint16_t BOOT_STATUS = rgb(0x637c92);
        constexpr uint16_t LANG_EDGE   = rgb(0xc1d3e2);
        constexpr uint16_t LANG_TEXT   = rgb(0x245176);
        constexpr uint16_t BEEP_TEXT   = rgb(0x536e84);
        constexpr uint16_t OFF_BG      = rgb(0xebf0f5);
        constexpr uint16_t OFF_TEXT    = rgb(0x6b7e8e);
        constexpr uint16_t ON_BG       = rgb(0xdef3ed);
        constexpr uint16_t ON_TEXT     = rgb(0x126b53);
        constexpr uint16_t TUBE_EDGE   = rgb(0x7b90a3);
        constexpr uint16_t FACE_DARK   = rgb(0x758a9d);
        constexpr uint16_t FACE_LIGHT  = rgb(0xcbd6e0);
        constexpr uint16_t FACE_EDGE   = rgb(0x6f879b);
        constexpr uint16_t BORE        = rgb(0x3e586e);
        constexpr uint16_t BORE2       = rgb(0x526d83);
        constexpr uint16_t BORE_SMALL  = rgb(0x405b71);
        constexpr uint16_t STRIPE      = rgb(0x5d7891);
        constexpr uint16_t HIGHLIGHT   = rgb(0xedf4fa);
        constexpr uint16_t TRAIL       = rgb(0x3291bb);
        constexpr uint16_t GROUND1     = rgb(0xd0deea);
        constexpr uint16_t GROUND2     = rgb(0xe3ecf3);
        constexpr uint16_t TICK        = rgb(0xc4d5e3);
        constexpr uint16_t POS_GROUND1 = rgb(0xd2dfe9);
        constexpr uint16_t POS_GROUND2 = rgb(0xe8eef4);
        constexpr uint16_t HINT        = rgb(0x9bb3c6);
        constexpr uint16_t HOLDER      = rgb(0x43586b);
        constexpr uint16_t HOLDER_EDGE = rgb(0x30475b);
        constexpr uint16_t HOLDER_IN   = rgb(0x60778b);
        constexpr uint16_t DIAMOND     = rgb(0xd6af68);
        constexpr uint16_t DIAMOND_EDGE = rgb(0x8e713d);
        constexpr uint16_t DIAMOND_HI  = rgb(0xf1d79f);
        constexpr uint16_t DIAMOND_LO  = rgb(0xb38b46);
        constexpr uint16_t TIP         = rgb(0xefd49c);
        constexpr uint16_t ESTOP_RED   = rgb(0xc62828);
        constexpr uint16_t PLUS_MARK   = rgb(0x92abc0);
        constexpr uint16_t SCENE_LINE  = rgb(0xe0e9f1);

        constexpr int W = 480;  // landscape; Kou's 320 x 240 times 1.5 across and 4/3 down
        constexpr int H = 320;

        constexpr size_t LOG_KEEP      = 40;
        constexpr int    WARNING_BEEPS = 3;
        constexpr int    BEEP_ON_MS    = 200;
        constexpr int    BEEP_OFF_MS   = 150;
        constexpr int    CLICK_MS      = 25;   // Preference: BEEP ON, a click on each button
        constexpr int    HOLD_MS       = 300;  // an arrow held this long moves on until let go
        constexpr int    BOOT_MS       = 2600;
        constexpr int    CAL_DONE_MS   = 1200;  // "Calibration complete" stays up this long

        const char* const WARNING_PREFIX = "WARNING: ";
        const char* const XTEST_SECONDS  = "10";  // the X test's time when the page first opens

        // Words on the screen, English then French (Kou's translations where the mock-up has them).
        enum Tx : int {
            T_POWERING_ON,
            T_STARTING,
            T_PRECISION,
            T_CONTROL_SYSTEM,
            T_CALIBRATING,
            T_PLEASE_WAIT,
            T_PROGRESS,
            T_Y_AXIS,
            T_Z1_AXIS,
            T_Z2_AXIS,
            T_ALL_CALIBRATED,
            T_CALIBRATION,
            T_COMPLETE,
            T_STOP,
            T_RECALIBRATION,
            T_NEW_JOB,
            T_MANUAL_CONTROL,
            T_PREFERENCE,
            T_ABORT,
            T_STEP,
            T_STEP1_RIGHT,
            T_STEP1_LEFT,
            T_STEP2_LEFT,
            T_STEP2_RIGHT,
            T_NEXT_WHEN_READY,
            T_NEXT,
            T_STEP3,
            T_CONFIRM,
            T_DEL,
            T_CUTTING,
            T_CUT_OF,
            T_CONTACT,
            T_YES,
            T_NO_GO_BACK,
            T_CURRENT_OD,
            T_TARGET_OD,
            T_AT_TARGET,
            T_TARGET_IS,
            T_BACK_TO_ORIGIN,
            T_ABORT_Q,
            T_ABORT_EXPLAIN,
            T_YES_ABORT,
            T_CONTINUE,
            T_MANUAL_TITLE,
            T_BACK_TO_ZERO,
            T_MAIN_MENU,
            T_XTEST,
            T_TOUCH,
            T_SPINDLE,
            T_GANTRY,
            T_LANGUAGE,
            T_LANG_NAME,
            T_BEEP,
            T_ON,
            T_OFF,
            T_KEYPAD,
            T_REV_MIN,
            T_MM_MIN,
            T_SPINDLE_RANGE,
            T_GANTRY_RANGE,
            T_STOPPED_TITLE,
            T_PROBLEM_TITLE,
            T_ESTOP,
            T_MOTION_OFF,
            T_REF_TOO_SMALL,
            T_REF_ONE_CUT,
            T_REF_MISSING,
            T_REF_TARGET,
            T_REF_LENGTH,
            T_BACK,
            T_XT_DURATION,
            T_XT_CCW,
            T_XT_CW,
            T_XT_TURNING_CCW,
            T_XT_TURNING_CW,
            T_XT_DONE,
            T_XT_STOPPED,
            T_XT_RANGE_S,
            T_XT_MOVING,
            T_SPINDLE_OVER,
            T_GANTRY_OVER,
            T_XT_OVER_S,
            T_NOT_CALIBRATED,
            T_NOT_CALIBRATED_WHY,
            T_SIGN_ESTOP,
            T_UNIT_UM,
            T_RANGE_UM,
            T_REF_NO_ROOM_UM,
            T_REF_DIAMETER_MAX,
            T_COUNT
        };
        struct Words {
            const char* en;
            const char* fr;
        };
        const Words WORDS[T_COUNT] = {
            { "Powering on…", "Mise sous tension…" },
            { "Starting system…", "Démarrage…" },
            { "PRECISION IN MOTION", "LA PRÉCISION EN MOUVEMENT" },
            { "CONTROL SYSTEM", "SYSTÈME DE\nCOMMANDE" },
            { "Calibrating…", "Calibrage…" },
            { "Please wait…", "Veuillez patienter…" },
            { "Progress:", "Avancée :" },
            { "Y-axis", "Axe Y" },
            { "Z1-axis", "Axe Z1" },
            { "Z2-axis", "Axe Z2" },
            { "All axes calibrated", "Axes calibrés" },
            { "Calibration", "Calibrage" },
            { "complete", "terminé" },
            { "Stop", "Arrêt" },
            { "Recalibration", "Recalibrage" },
            { "New Job", "Nouveau travail" },
            { "Manual Control", "Mode manuel" },
            { "Preference", "Préférences" },
            { "Abort", "Annuler" },
            { "Step %d / 6", "Étape %d / 6" },
            { "Move the blade to the\nbottom-right end of the tube.", "Déplacez la lame vers le\nbas à droite du tube." },
            { "Move the blade to the\nbottom-left end of the tube.", "Déplacez la lame vers le\nbas à gauche du tube." },
            { "Click the buttons to move\nthe blade along the tube\nto the most left", "Utilisez les touches pour\ndéplacer la lame le long\ndu tube, tout à gauche" },
            { "Click the buttons to move\nthe blade along the tube\nto the most right", "Utilisez les touches pour\ndéplacer la lame le long\ndu tube, tout à droite" },
            { "Click Next when ready.", "Appuyez sur Suivant." },
            { "Next", "Suivant" },
            { "Type in the distance\nyou want the blade\nto move towards\nthe tube.", "Saisissez la distance\nde déplacement\nde la lame vers\nle tube." },
            { "Confirm", "Confirmer" },
            { "DEL", "EFF" },
            { "Cutting tube…", "Découpe du tube…" },
            { "Cut %d of %d, please wait…", "Passe %d sur %d, veuillez patienter…" },
            { "Please make sure the\nblade is touching the tube", "Vérifiez que la lame\ntouche le tube" },
            { "YES", "OUI" },
            { "NO, go back", "NON, retour" },
            { "Current outer diameter", "Diamètre actuel" },
            { "Target outer diameter", "Diamètre cible" },
            { "Is the outer diameter\nat your target?", "Le diamètre extérieur\nest-il correct ?" },
            { "Target: %s µm", "Cible : %s µm" },
            { "Back to the origin…", "Retour à l'origine…" },
            { "Abort this job?", "Annuler ce travail ?" },
            { "Return to the main menu?\nCurrent job progress will be discarded.", "Retour au menu principal ?\nLa progression sera perdue." },
            { "Yes, abort", "Oui, annuler" },
            { "Continue job", "Continuer" },
            { "Click the buttons to move the blade", "Déplacez la lame avec les touches" },
            { "Back to zero", "Retour au zéro" },
            { "Main Menu", "Menu principal" },
            { "X-motor test", "Test moteur X" },
            { "Touch calibration", "Calibrer l'écran" },
            { "Spindle Speed", "Vitesse broche" },
            { "Gantry Speed", "Vitesse portique" },
            { "Language", "Langue" },
            { "English", "Français" },
            { "BEEP", "BIP" },
            { "ON", "ON" },
            { "OFF", "OFF" },
            { "Keypad", "Clavier" },
            { "rev/min", "tr/min" },
            { "mm/min", "mm/min" },
            { "Spindle: 1 to %.0f rev/min.", "Broche : 1 à %.0f tr/min." },
            { "Gantry: 1 to %.0f mm/min.", "Portique : 1 à %.0f mm/min." },
            { "The machine stopped", "La machine s'est arrêtée" },
            { "Cannot go on", "Impossible de continuer" },
            { "STOP SWITCH PRESSED", "ARRÊT D'URGENCE ENFONCÉ" },
            { "Motion is off: allow_motion is false.", "Mouvement désactivé : allow_motion est false." },
            { "Enter at least %.0f µm.", "Au moins %.0f µm." },
            { "At most %.0f µm in one cut.", "Au plus %.0f µm par passe." },
            { "Enter a diameter > 0.", "Diamètre requis > 0." },
            { "Target exceeds current.", "Cible > diamètre actuel." },
            { "Move along the tube first.", "Déplacez d'abord la lame." },
            { "Back", "Retour" },
            { "Test Duration", "Durée du test" },
            { "Counter-clockwise", "Sens antihoraire" },
            { "Clockwise", "Sens horaire" },
            { "Turning counter-clockwise: %.0f rev/min for %.0f s…", "Rotation antihoraire : %.0f tr/min pendant %.0f s…" },
            { "Turning clockwise: %.0f rev/min for %.0f s…", "Rotation horaire : %.0f tr/min pendant %.0f s…" },
            { "Done: the controller counted %.2f turns.", "Terminé : %.2f tours comptés." },
            { "Stopped after %.2f turns.", "Arrêté après %.2f tours." },
            { "Test duration: %.0f to %.0f s.", "Durée du test : %.0f à %.0f s." },
            { "X is still turning. Press Stop first.", "X tourne encore. Appuyez d'abord sur Arrêt." },
            { "Spindle speed: at most %.0f rev/min.", "Vitesse broche : au plus %.0f tr/min." },
            { "Gantry speed: at most %.0f mm/min.", "Vitesse portique : au plus %.0f mm/min." },
            { "Test duration: at most %.0f s.", "Durée du test : au plus %.0f s." },
            { "Not calibrated", "Non calibré" },
            { "The blade's position is not known: no calibration has finished since power-on, or the last one was stopped. Press Recalibration before a job.",
              "La position de la lame est inconnue : aucun calibrage terminé depuis la mise sous tension, ou le dernier a été arrêté. Appuyez sur Recalibrage avant un travail." },
            { "The stop switch is pressed. Release it, then press Recalibration.",
              "L'arrêt d'urgence est enfoncé. Relâchez-le, puis appuyez sur Recalibrage." },
            { "Unit: µm", "Unité : µm" },
            { "Range: %.0f–%.0f µm", "Plage : %.0f–%.0f µm" },
            { "Too deep: %.0f µm left.", "Trop profond : %.0f µm max." },
            { "At most %.0f µm.", "Au plus %.0f µm." },
        };

        // The pictures on the buttons
        enum Icon { I_LOGO, I_RECALIBRATE, I_NEW_JOB, I_MANUAL, I_PREFERENCE, I_UP, I_DOWN, I_LEFT, I_RIGHT, I_CHECK, I_CCW, I_CW };

        class Lock {
        public:
            explicit Lock(SemaphoreHandle_t m) : _m(m) { xSemaphoreTake(_m, portMAX_DELAY); }
            ~Lock() { xSemaphoreGive(_m); }

        private:
            SemaphoreHandle_t _m;
        };

        bool busy(const std::string& state) { return is_busy_state(state); }

        uint16_t mix(uint16_t a, uint16_t b, double t) {
            t      = t < 0 ? 0 : t > 1 ? 1 : t;
            int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
            int br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
            int r  = int(ar + (br - ar) * t + 0.5), g = int(ag + (bg - ag) * t + 0.5), bl = int(ab + (bb - ab) * t + 0.5);
            return uint16_t((r << 11) | (g << 5) | bl);
        }

        // One character at a time (UTF-8), for spaced capitals.
        std::vector<std::string> characters(const std::string& s) {
            std::vector<std::string> out;
            for (size_t i = 0; i < s.size();) {
                unsigned char c = static_cast<unsigned char>(s[i]);
                size_t        n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
                out.push_back(s.substr(i, n));
                i += n;
            }
            return out;
        }

        std::vector<std::string> split_lines(const std::string& s) {
            std::vector<std::string> out;
            size_t                   start = 0;
            while (true) {
                size_t nl = s.find('\n', start);
                out.push_back(s.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
                if (nl == std::string::npos) {
                    return out;
                }
                start = nl + 1;
            }
        }

        // A value in a box (2026-12-03): no "1e+08", see core/Entry.h. µm boxes pass 0 decimals.
        std::string shown(double v, int decimals = 1) { return entry_text(v, decimals); }
    }  // namespace

    TouchUi::TouchUi(LatheScreen& owner) : _owner(owner) {
        _mutex        = xSemaphoreCreateMutex();
        _answer_ready = xSemaphoreCreateBinary();
        _commands     = xQueueCreate(4, sizeof(Command));
    }

    void TouchUi::start() {
        // Both on core 0 at priority 1, next to FluidNC's polling task. Core 1 runs FluidNC's
        // motion loop at priority 2 and is left alone.
        xTaskCreatePinnedToCore(screen_task, "lathescr", 10240, this, 1, nullptr, 0);
        xTaskCreatePinnedToCore(job_task, "lathejob", 12288, this, 1, nullptr, 0);
    }

    const char* TouchUi::tx(int id) const { return _lang ? WORDS[id].fr : WORDS[id].en; }

    // ------------------------------------------------------------------ Ui (job task)

    void TouchUi::say(const std::string& text) {
        log_info("Screen: " << text.c_str());
        Lock l(_mutex);
        _log.push_back(text);
        while (_log.size() > LOG_KEEP) {
            _log.pop_front();
        }
        _version++;
    }

    // `value` is in mm; Steps 3 and 5 show it in µm (2026-12-01 and 2026-12-03).
    void TouchUi::refuse(Refusal why, double value) {
        char t[96];
        switch (why) {
            case Refusal::TooSmall:
                std::snprintf(t, sizeof(t), tx(T_REF_TOO_SMALL), value * 1000);
                break;
            case Refusal::MoreThanOneCut:
                std::snprintf(t, sizeof(t), tx(T_REF_ONE_CUT), value * 1000);
                break;
            case Refusal::NoRoom:
                std::snprintf(t, sizeof(t), tx(T_REF_NO_ROOM_UM), value * 1000);
                break;
            case Refusal::DiameterTooLarge:
                std::snprintf(t, sizeof(t), tx(T_REF_DIAMETER_MAX), value * 1000);
                break;
            case Refusal::Missing:
                std::snprintf(t, sizeof(t), "%s", tx(T_REF_MISSING));
                break;
            case Refusal::TargetNotSmaller:
                std::snprintf(t, sizeof(t), "%s", tx(T_REF_TARGET));
                break;
            default:
                std::snprintf(t, sizeof(t), "%s", tx(T_REF_LENGTH));
                break;
        }
        log_info("Screen: refused: " << describe(why, value).c_str());
        Lock l(_mutex);
        _refusal = t;
        _version++;
    }

    std::string TouchUi::wait_answer(Ask kind, const std::string& prompt) {
        {
            Lock l(_mutex);
            _ask    = kind;
            _prompt = prompt;
            _question++;
            _answer.clear();
            _quit = false;
            _version++;
            if (_abort) {
                _ask = Ask::None;
                throw Quit {};
            }
        }
        xSemaphoreTake(_answer_ready, portMAX_DELAY);
        std::string a;
        bool        quit;
        {
            Lock l(_mutex);
            a    = _answer;
            quit = _quit;
            _ask = Ask::None;
            _refusal.clear();
            _operator_stop = false;  // a stop after this answer is a new one
            _version++;
        }
        if (quit) {
            throw Quit {};
        }
        return a;
    }

    // Step 3, typed in µm (2026-12-01); the job works in mm.
    double TouchUi::ask_number(const std::string& prompt) {
        return um_to_mm(wait_answer(Ask::Number, prompt));  // NaN: refused by the job as too small
    }

    bool TouchUi::confirm(const std::string& prompt) { return wait_answer(Ask::Confirm, prompt) == "y"; }

    // Step 5, typed in µm (2026-12-03); the job works in mm.
    void TouchUi::ask_diameters(double& current, double& target) {
        {
            Lock l(_mutex);
            _initial[0] = current;
            _initial[1] = target;
        }
        std::string a     = wait_answer(Ask::Diameters, "diameters");
        size_t      slash = a.find('/');
        std::string c = slash == std::string::npos ? a : a.substr(0, slash), t = slash == std::string::npos ? "" : a.substr(slash + 1);
        current = um_to_mm(c);  // typed in µm since 2026-12-03; NaN when empty
        target  = um_to_mm(t);
    }

    JogEvent TouchUi::next_jog() {
        Lock l(_mutex);
        if (_jogs.empty()) {
            return JogEvent {};
        }
        JogEvent e = _jogs.front();
        _jogs.pop_front();
        return e;
    }

    bool TouchUi::aborted() {
        Lock l(_mutex);
        return _abort;
    }

    void TouchUi::warn(const std::string& text) {
        log_info("Screen: WARNING: " << text.c_str());
        {
            Lock l(_mutex);
            _beep_request = WARNING_BEEPS;
            _stop_handled = true;  // the alarm now showing has had its warning
            _alert        = true;
            _alert_beeped = true;
            _alert_text   = text;
            _calibrated   = false;
            _log.push_back(WARNING_PREFIX + text);
            while (_log.size() > LOG_KEEP) {
                _log.pop_front();
            }
            _version++;
        }
    }

    bool TouchUi::stopped_on_purpose() {
        Lock l(_mutex);
        return _abort || _operator_stop;
    }

    void TouchUi::view(const JobView& v) {
        Lock l(_mutex);
        _view = v;
        if (v.step == JobView::Step::Calibrating && v.at_origin) {
            _cal_done_until = xTaskGetTickCount() + pdMS_TO_TICKS(CAL_DONE_MS);  // "Calibration complete" a moment
            if (v.length_mm > 0) {
                _a_mm = v.length_mm;  // switch C to switch A: later moves stop short of A
            }
        }
        _version++;
    }

    // ------------------------------------------------------------------ settings in flash

    namespace {
        const char* PREF_NS = "ceratek";
    }

    // Spindle and gantry speed, language and beep from the Preference page; config.yaml's speeds
    // until one is saved.
    void TouchUi::load_prefs() {
        const CutSettings cfg = _owner.cut_settings();
        double            rpm = cfg.tube_rpm, feed = cfg.cut_feed_mm_per_min;
        int               lang = 0;
        bool              beep = false;
        nvs_handle_t      h;
        if (nvs_open(PREF_NS, NVS_READONLY, &h) == ESP_OK) {
            uint32_t v;
            if (nvs_get_u32(h, "tube_rpm_x10", &v) == ESP_OK && v > 0) {
                rpm = v / 10.0;
            }
            if (nvs_get_u32(h, "cut_feed_x10", &v) == ESP_OK && v > 0) {
                feed = v / 10.0;
            }
            uint8_t b;
            if (nvs_get_u8(h, "lang", &b) == ESP_OK) {
                lang = b ? 1 : 0;
            }
            if (nvs_get_u8(h, "beep", &b) == ESP_OK) {
                beep = b != 0;
            }
            nvs_close(h);
        }
        // a speed saved before a lower limit was set in config.yaml is held to the limit (the
        // gantry speed too since 2026-12-03)
        const double x_max = _owner.max_rate(X_AXIS);
        if (x_max > 0 && rpm > x_max) {
            rpm = x_max;
        }
        const double yz_max = std::min(_owner.max_rate(Y_AXIS), _owner.max_rate(Z_AXIS));
        if (yz_max > 0 && feed > yz_max) {
            feed = yz_max;
        }
        _tube_rpm = rpm;
        _cut_feed = feed;
        _lang     = lang;
        _beep     = beep;
    }

    // Written with nothing moving (flash writes pause the processor's cache).
    void TouchUi::save_prefs() {
        nvs_handle_t h;
        if (nvs_open(PREF_NS, NVS_READWRITE, &h) != ESP_OK) {
            return;
        }
        nvs_set_u32(h, "tube_rpm_x10", uint32_t(_tube_rpm * 10 + 0.5));
        nvs_set_u32(h, "cut_feed_x10", uint32_t(_cut_feed * 10 + 0.5));
        nvs_set_u8(h, "lang", uint8_t(_lang));
        nvs_set_u8(h, "beep", uint8_t(_beep ? 1 : 0));
        nvs_commit(h);
        nvs_close(h);
    }

    CutSettings TouchUi::settings_now() {
        CutSettings cfg         = _owner.cut_settings();
        cfg.tube_rpm            = _tube_rpm;
        cfg.cut_feed_mm_per_min = _cut_feed;
        Lock l(_mutex);
        cfg.a_mm = _a_mm;
        return cfg;
    }

    // ------------------------------------------------------------------ job task

    void TouchUi::job_task(void* self) { static_cast<TouchUi*>(self)->job_loop(); }

    void TouchUi::job_loop() {
        ChannelPort port(_owner.inbox(), _owner.outbox());
        RtosClock   clock;
        GrblLink    link(port, clock);
        Machine     machine(link, clock);
        // Abort (2026-11-30): while it is asked nothing new starts; once confirmed the machine
        // is held and reset without losing its position (see Machine::stop_kept).
        machine.hold_requested = [this] {
            Lock l(_mutex);
            return _abort_asked;
        };
        machine.stop_requested = [this] {
            Lock l(_mutex);
            return _abort;
        };
        _machine = &machine;  // lives as long as this task
        link.drain(0.3, 2.0, 0.3);  // whatever FluidNC said at start-up
        load_prefs();
        {
            Lock l(_mutex);
            _version++;  // the language is known now
        }

        // A stop that reached the screen: a warning (stop page, three beeps) unless the
        // operator made it. The switches pressed now are named, unless the text already does.
        auto tell_stop = [&](const std::string& text) {
            std::string note;
            if (text.find("Pressed now") == std::string::npos) {
                try {
                    note = switch_note(machine.status());
                } catch (const std::exception&) {
                }
            }
            report_stop(*this, text + note);
        };
        // Something that cannot be done (the stop switch held, no answer): the stop page, quietly.
        auto problem = [&](const std::string& text) {
            log_info("Screen: " << text.c_str());
            Lock l(_mutex);
            _alert        = true;
            _alert_beeped = false;
            _alert_text   = text;
            _version++;
        };
        auto finish = [&]() {
            bool alarmed = false;
            try {
                alarmed = machine.status().alarmed();
                if (alarmed) {
                    Lock l(_mutex);
                    _stop_handled = true;  // dealt with here: the idle watch must not warn again
                }
            } catch (const std::exception&) {
            }
            _owner.release_motors();
            Lock l(_mutex);
            _calibrated = !machine.needs_homing && !alarmed;
            if (_calibrated && !_alert) {
                _alert_text.clear();  // the earlier stop has been dealt with
            }
            _running    = false;
            _busy       = false;
            _xt_turning = false;
            _ask        = Ask::None;
            _view       = JobView {};
            _jogs.clear();
            _version++;
        };

        // Power-on calibration (Kou's design: by itself), once the boot screen has been shown.
        while (true) {
            {
                Lock l(_mutex);
                if (_boot_done) {
                    break;
                }
            }
            vTaskDelay(pdMS_TO_TICKS(50));
        }
        if (_owner.motion_allowed()) {
            send_command(Do::Calibrate);
        }

        while (true) {
            Command c;
            xQueueReceive(_commands, &c, portMAX_DELAY);
            {
                Lock l(_mutex);
                _operator_stop = false;  // a new operation: an earlier own stop no longer counts
            }
            if (!_owner.motion_allowed()) {
                finish();
                continue;
            }
            switch (c.what) {
                case Do::Calibrate:
                    try {
                        calibrate(machine, settings_now(), *this);
                    } catch (const Stopped& e) {
                        tell_stop(std::string("Calibration: ") + e.what());
                    } catch (const std::exception& e) {
                        problem(std::string("Calibration: ") + e.what());
                    }
                    break;
                case Do::Job: {
                    {
                        Lock l(_mutex);
                        _running = true;
                        _view    = JobView {};
                        _log.clear();
                        _version++;
                    }
                    say("New job.");
                    try {
                        Session session(machine, settings_now(), *this);
                        session.run();
                    } catch (const Quit&) {
                        say("Job ended by the operator.");
                    } catch (const Stopped& e) {
                        // planned switch touches never get here: only stops nobody planned (or Abort)
                        tell_stop(std::string("The job stopped: ") + e.what());
                    } catch (const std::exception& e) {
                        problem(e.what());
                    }
                    break;
                }
                case Do::Manual:
                    try {
                        manual_moves(machine, settings_now(), *this);
                    } catch (const Quit&) {
                    } catch (const Stopped& e) {
                        tell_stop(e.what());
                    } catch (const std::exception& e) {
                        problem(e.what());
                    }
                    break;
                case Do::XTest: {
                    // The X-motor test (core/Session.h, x_test); its news above the keypad.
                    auto note = [&](const std::string& t) {
                        Lock l(_mutex);
                        _xt_note = t;
                        _version++;
                    };
                    const bool cw = (c.direction > 0) == _owner._x_forward_clockwise;
                    char       t[128];
                    std::snprintf(t, sizeof(t), tx(cw ? T_XT_TURNING_CW : T_XT_TURNING_CCW), c.rpm, c.seconds);
                    note(t);
                    try {
                        const double turned  = x_test(machine, c.rpm, c.seconds, c.direction, *this);
                        const double planned = c.rpm * c.seconds / 60.0;
                        std::snprintf(t, sizeof(t), tx(turned < planned - 0.01 ? T_XT_STOPPED : T_XT_DONE), turned);
                        note(t);
                    } catch (const Stopped& e) {
                        note(e.what());
                        tell_stop(std::string("X test: ") + e.what());
                    } catch (const std::exception& e) {
                        note(e.what());
                        say(std::string("X test: ") + e.what());
                    }
                    break;
                }
            }
            finish();
        }
    }

    // From either task: hand one operation to the job task.
    void TouchUi::send_command(Do what, double rpm, double seconds, int direction) {
        {
            Lock l(_mutex);
            if (_running || _busy) {
                return;  // one thing at a time
            }
            _abort       = false;
            _abort_asked = false;
            _alert       = false;
            _sign_open   = false;
            _busy        = what != Do::Job;
            _running     = what == Do::Job;  // the job's first page at once, before the job task picks it up
            _xt_turning  = what == Do::XTest;
            _jogs.clear();
            _version++;
        }
        Command c { what, rpm, seconds, direction };
        if (xQueueSend(_commands, &c, 0) != pdTRUE) {
            Lock l(_mutex);
            _busy       = false;
            _running    = false;
            _xt_turning = false;
            _version++;
        }
    }

    // ------------------------------------------------------------------ screen task

    void TouchUi::screen_task(void* self) { static_cast<TouchUi*>(self)->screen_loop(); }

    bool TouchUi::machine_moving() {
        LiveStatus live = _owner.live();
        return live.valid && busy(live.status.state);
    }

    void TouchUi::load_fonts() {
        const uint8_t* data[int(Font::COUNT)] = { fonts::R16, fonts::R18, fonts::M18, fonts::M21, fonts::M25, fonts::R30, fonts::B34, fonts::M13 };
        const size_t   size[int(Font::COUNT)] = { fonts::R16_size, fonts::R18_size, fonts::M18_size, fonts::M21_size,
                                                  fonts::M25_size, fonts::R30_size, fonts::B34_size, fonts::M13_size };
        for (int i = 0; i < int(Font::COUNT); i++) {
            _font_data[i].set(data[i], uint32_t(size[i]));
            if (!_fonts[i].loadFont(&_font_data[i])) {
                log_error("Lathe screen: font " << i << " did not load");
            }
        }
    }

    void TouchUi::use(Font f) { _lcd.setFont(&_fonts[int(f)]); }

    void TouchUi::bring_up_display() {
        DisplayPins pins;
        pins.sck       = _owner._sck.getNative(Pin::Capabilities::Output | Pin::Capabilities::Native);
        pins.mosi      = _owner._mosi.getNative(Pin::Capabilities::Output | Pin::Capabilities::Native);
        pins.miso      = _owner._miso.getNative(Pin::Capabilities::Input | Pin::Capabilities::Native);
        pins.lcd_cs    = _owner._lcd_cs.getNative(Pin::Capabilities::Output | Pin::Capabilities::Native);
        pins.lcd_dc    = _owner._lcd_dc.getNative(Pin::Capabilities::Output | Pin::Capabilities::Native);
        pins.lcd_reset = _owner._lcd_reset.defined() ? _owner._lcd_reset.getNative(Pin::Capabilities::Output | Pin::Capabilities::Native) : -1;
        pins.touch_cs  = _owner._touch_cs.getNative(Pin::Capabilities::Output | Pin::Capabilities::Native);

        DisplayOptions options;
        options.lcd_spi_hz    = _owner._lcd_spi_hz;
        options.touch_spi_hz  = _owner._touch_spi_hz;
        options.rotation      = _owner._rotation;
        options.invert_colors = _owner._invert_colors;
        options.swap_red_blue = _owner._swap_red_blue;

        _lcd.configure(pins, options);
        _lcd.init();
        _lcd.setRotation(options.rotation);
        load_fonts();
        _lcd.fillScreen(PAPER);

        // The picture is drawn: light the backlight. Pin::write(true) gives the active level
        // set in config.yaml (gpio.5 = high, gpio.5:low = low).
        if (_owner._backlight.defined()) {
            _owner._backlight.write(true);
            log_info("Lathe screen: backlight on (" << _owner._backlight.name() << ")");
        }

        // Touch held during start-up, or no saved calibration: calibrate the touch now. Nothing
        // moves at start-up (FluidNC starts locked until homed), so the NVS write is safe.
        int32_t x, y;
        bool    held = false;
        for (int i = 0; i < 10; i++) {
            held = _lcd.getTouch(&x, &y) > 0;
            if (!held) {
                break;
            }
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        if (held || !_lcd.load_calibration()) {
            _lcd.run_calibration();
            if (!machine_moving()) {
                bool ok = _lcd.save_calibration();
                log_info("Lathe screen: touch calibration " << (ok ? "saved" : "NOT saved"));
            }
        }
        _lcd.fillScreen(PAPER);
    }

    TouchUi::Page TouchUi::page_now() {
        TickType_t now = xTaskGetTickCount();
        Lock       l(_mutex);
        if (!_boot_done) {
            return Page::Boot;
        }
        if (_running && _abort_asked) {
            return Page::Abort;
        }
        if ((_alert || _sign_open) && !_running && !_busy) {
            return Page::Warning;
        }
        if (_view.step == JobView::Step::Calibrating || int32_t(now - _cal_done_until) < 0) {
            return Page::Calibration;
        }
        if (_running) {
            switch (_view.step) {
                case JobView::Step::Position:
                    return Page::Position;
                case JobView::Step::Length:
                    return Page::Length;
                case JobView::Step::Depth:
                    return Page::Depth;
                case JobView::Step::Cutting:
                    return Page::Cutting;
                case JobView::Step::Contact:
                    return Page::Contact;
                case JobView::Step::Diameters:
                    return Page::Diameters;
                case JobView::Step::Result:
                    return Page::Result;
                case JobView::Step::Back:
                    return Page::Back;
                default:
                    return Page::Busy;
            }
        }
        if (_xtest) {
            return Page::XTest;
        }
        if (_manual) {
            return Page::Manual;
        }
        if (_pref) {
            return Page::Preference;
        }
        return Page::Menu;
    }

    void TouchUi::screen_loop() {
        bring_up_display();
        log_info("Lathe screen: ready, free heap " << xPortGetFreeHeapSize());

        // The boot screen (Kou: the logo, "Powering on", "Starting system"), then the job task
        // calibrates.
        TickType_t boot_start = xTaskGetTickCount();
        draw_boot(0);
        while (true) {
            uint32_t ms = (xTaskGetTickCount() - boot_start) * portTICK_PERIOD_MS;
            if (ms >= BOOT_MS) {
                break;
            }
            draw_boot(ms);
            vTaskDelay(pdMS_TO_TICKS(40));
        }
        {
            Lock l(_mutex);
            _boot_done = true;
            _version++;
        }

        int     press_count = 0, release_count = 0;
        bool    pressed = false;
        int32_t last_x = 0, last_y = 0;

        while (true) {
            if (_want_touch_calibration) {
                _want_touch_calibration = false;
                if (!machine_moving()) {
                    _lcd.run_calibration();
                    _lcd.save_calibration();
                }
                _drawn_version = 0;
                _page          = Page::Boot;  // everything is drawn again
            }

            watch_idle_stops();
            update_beeper();

            // Stop on the X test page: if X is still moving 0.6 s after the jog cancel, the
            // controller is reset (stops every motor at once; calibration is needed again).
            if (_xt_stop_check && int32_t(xTaskGetTickCount() - _xt_stop_check) >= 0) {
                _xt_stop_check = 0;
                if (machine_moving()) {
                    {
                        Lock l(_mutex);
                        _operator_stop = true;  // this reset is the operator's Stop: no warning
                    }
                    uint8_t b = RT_SOFT_RESET;
                    _owner.outbox().push(&b, 1);
                    say("X test: X did not stop, so the controller was reset. Calibrate before a job.");
                }
            }

            Page     p = page_now();
            uint32_t version;
            {
                Lock l(_mutex);
                version = _version;
            }
            if (p != _page || version != _drawn_version) {
                bool new_page = p != _page;
                if (new_page && _down_id != B_NONE) {
                    // A finger still on a button of the old page: an arrow being held stops.
                    if (is_jog(_down_id) && _jog_held) {
                        uint8_t b = RT_JOG_CANCEL;
                        _owner.outbox().push(&b, 1);
                        Lock     l(_mutex);
                        JogEvent e;
                        e.kind = JogEvent::Kind::Release;
                        _jogs.push_back(e);
                    }
                    _down_id  = B_NONE;
                    _jog_held = false;
                }
                _page          = p;
                _drawn_version = version;
                draw_page(p);
                _estop_shown = false;
                update_estop_banner(true);
                if (new_page) {
                    // a press that began on the old page must not act on the new one
                    _ignore_until = xTaskGetTickCount() + pdMS_TO_TICKS(400);
                }
            }
            animate(p);
            update_estop_banner(false);

            // Touch: a press counts after 2 matching reads (40 ms), a release after 3 empty
            // reads (60 ms, so that a hold survives a missed read).
            int32_t x, y;
            bool    raw = _lcd.getTouch(&x, &y) > 0;
            if (raw) {
                release_count = 0;
                if (++press_count >= 2) {
                    last_x = x;
                    last_y = y;
                    if (!pressed) {
                        pressed = true;
                        on_touch(x, y, true);
                    } else {
                        on_touch(x, y, true);
                    }
                }
            } else {
                press_count = 0;
                if (pressed && ++release_count >= 3) {
                    pressed       = false;
                    release_count = 0;
                    on_touch(last_x, last_y, false);
                }
            }
            vTaskDelay(pdMS_TO_TICKS(20));
        }
    }

    // A finger down (or still down) at x, y, or lifted there. Buttons act when the finger lifts
    // inside the same button; the arrows also act while held.
    void TouchUi::on_touch(int32_t x, int32_t y, bool down) {
        TickType_t now = xTaskGetTickCount();
        if (down) {
            if (_down_id == B_NONE && !_jog_held) {
                if (int32_t(now - _ignore_until) < 0) {
                    return;
                }
                int id = hit(x, y);
                if (id == B_NONE) {
                    return;
                }
                _down_id  = id;
                _down_at  = now;
                _jog_held = false;
                for (auto& b : _buttons) {
                    if (b.id == id && !b.hidden && b.style != Style::Field && b.style != Style::Toggle) {
                        draw_button(b, true);
                    }
                }
                return;
            }
            if (is_jog(_down_id) && !_jog_held && int32_t(now - _down_at) >= int32_t(pdMS_TO_TICKS(HOLD_MS))) {
                _jog_held = true;
                JogEvent e;
                e.kind = JogEvent::Kind::Hold;
                const bool c_right = _owner._switch_c_on_right;
                e.axis             = (_down_id == B_JOG_UP || _down_id == B_JOG_DOWN) ? 'Y' : 'Z';
                e.dir              = _down_id == B_JOG_UP ? 1 : _down_id == B_JOG_DOWN ? -1 : (_down_id == B_JOG_LEFT) == c_right ? 1 : -1;
                Lock l(_mutex);
                _jogs.push_back(e);
            }
            return;
        }
        // lifted
        int id    = _down_id;
        _down_id  = B_NONE;
        bool held = _jog_held;
        _jog_held = false;
        if (id == B_NONE) {
            return;
        }
        for (auto& b : _buttons) {
            if (b.id == id && !b.hidden && b.style != Style::Field && b.style != Style::Toggle) {
                draw_button(b, false);
            }
        }
        if (is_jog(id)) {
            JogEvent e;
            if (held) {
                uint8_t b = RT_JOG_CANCEL;  // at once, before the job task even looks
                _owner.outbox().push(&b, 1);
                e.kind = JogEvent::Kind::Release;
            } else if (hit(x, y) == id) {
                const bool c_right = _owner._switch_c_on_right;
                e.kind             = JogEvent::Kind::Tap;
                e.axis             = (id == B_JOG_UP || id == B_JOG_DOWN) ? 'Y' : 'Z';
                e.dir              = id == B_JOG_UP ? 1 : id == B_JOG_DOWN ? -1 : (id == B_JOG_LEFT) == c_right ? 1 : -1;
            } else {
                return;
            }
            Lock l(_mutex);
            _jogs.push_back(e);
            return;
        }
        if (hit(x, y) == id) {
            if (_beep && _owner._beeper.defined() && _beeps_left == 0 && !_beep_on) {
                _owner._beeper.write(true);  // a click (Preference: BEEP ON)
                _click_until = xTaskGetTickCount() + pdMS_TO_TICKS(CLICK_MS);
            }
            on_button(id);
        }
    }

    // ------------------------------------------------------------------ drawing helpers

    void TouchUi::text(const std::string& s, int x, int y, Font f, uint16_t fg, uint16_t bg, lgfx::textdatum_t datum) {
        use(f);
        _lcd.setTextColor(fg, bg);
        _lcd.setTextDatum(datum);
        _lcd.drawString(s.c_str(), x, y);
        _lcd.setTextDatum(lgfx::top_left);
    }

    int TouchUi::text_width(const std::string& s, Font f) {
        use(f);
        return _lcd.textWidth(s.c_str());
    }

    // Lines broken at '\n', and also at spaces when max_w is given. Returns the lines drawn.
    int TouchUi::lines(const std::string& s, int x, int y, int line_h, Font f, uint16_t fg, uint16_t bg, int max_w, int max_lines) {
        use(f);
        std::vector<std::string> out;
        for (const auto& para : split_lines(s)) {
            if (max_w <= 0 || _lcd.textWidth(para.c_str()) <= max_w) {
                out.push_back(para);
                continue;
            }
            std::string line, word;
            auto        flush = [&]() {
                if (word.empty()) {
                    return;
                }
                std::string candidate = line.empty() ? word : line + " " + word;
                if (line.empty() || _lcd.textWidth(candidate.c_str()) <= max_w) {
                    line = candidate;
                } else {
                    out.push_back(line);
                    line = word;
                }
                word.clear();
            };
            for (char c : para) {
                if (c == ' ') {
                    flush();
                } else {
                    word += c;
                }
            }
            flush();
            if (!line.empty()) {
                out.push_back(line);
            }
        }
        int n = 0;
        for (const auto& l : out) {
            if (n >= max_lines) {
                break;
            }
            text(l, x, y + n * line_h, f, fg, bg);
            n++;
        }
        return n;
    }

    // Capitals with room between the letters, centred on cx (several lines at '\n').
    void TouchUi::spaced(const std::string& s, int cx, int y, Font f, uint16_t fg, uint16_t bg, int spacing) {
        use(f);
        int line_h = _lcd.fontHeight() + 3;
        int row    = 0;
        for (const auto& line : split_lines(s)) {
            auto chars = characters(line);
            int  total = 0;
            for (const auto& c : chars) {
                total += _lcd.textWidth(c.c_str()) + spacing;
            }
            total -= spacing;
            int x = cx - total / 2;
            for (const auto& c : chars) {
                text(c, x, y + row * line_h, f, fg, bg);
                x += _lcd.textWidth(c.c_str()) + spacing;
            }
            row++;
        }
    }

    void TouchUi::add_button(const Button& b) {
        _buttons.push_back(b);
        draw_button(b, false);
    }

    int TouchUi::hit(int32_t x, int32_t y) const {
        for (auto it = _buttons.rbegin(); it != _buttons.rend(); ++it) {  // the last drawn is on top
            const Button& b = *it;
            if (b.enabled && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) {
                return b.id;
            }
        }
        return B_NONE;
    }

    void TouchUi::draw_button(const Button& b, bool pressed) {
        const int x = b.x, y = b.y, w = b.w, h = b.h;
        uint16_t  bg = WHITE, edge = MENU_EDGE, ink = MENU_TEXT;
        Font      f = Font::M21;
        int       r = 9;
        switch (b.style) {
            case Style::Menu:
                bg = pressed ? rgb(0xdcecf9) : WHITE, edge = MENU_EDGE, ink = MENU_TEXT, f = Font::M18;
                break;
            case Style::MenuPrimary:
                bg = pressed ? rgb(0x125f9b) : BLUE, edge = BLUE, ink = WHITE, f = Font::M18;
                break;
            case Style::Primary:
                bg = pressed ? rgb(0x105c99) : BLUE, edge = BLUE, ink = WHITE, f = Font::M21;
                break;
            case Style::Secondary:
                bg = pressed ? rgb(0xe9f3fb) : WHITE, edge = MENU_EDGE, ink = MENU_TEXT, f = Font::R18;
                break;
            case Style::Jog:
                bg = pressed ? JOG_DOWN : JOG, edge = JOG_EDGE, ink = WHITE;
                break;
            case Style::Key:
                bg = pressed ? rgb(0xd0e4f4) : KEY_BG, edge = KEY_EDGE, ink = KEY_TEXT, f = Font::R30, r = 7;
                break;
            case Style::KeyDel:
                bg = pressed ? rgb(0xf6e8cc) : DEL_BG, edge = DEL_EDGE, ink = DEL_TEXT, f = Font::R16, r = 7;
                break;
            case Style::Yes:
                bg = pressed ? rgb(0x0c6856) : YES_GREEN, edge = YES_GREEN, ink = WHITE, f = Font::M21;
                break;
            case Style::No:
                bg = pressed ? rgb(0xe9f1f8) : WHITE, edge = NO_EDGE, ink = NO_TEXT, f = Font::M21;
                break;
            case Style::Abort:
                bg = pressed ? rgb(0xffe6e1) : ABORT_BG, edge = ABORT_EDGE, ink = ABORT_TEXT, f = Font::M18, r = 7;
                break;
            case Style::AbortYes:
                bg = pressed ? rgb(0x913c32) : ABORT_RED, edge = ABORT_RED, ink = WHITE, f = Font::M21;
                break;
            case Style::Choice:
                bg = b.selected ? WHITE : KEY_BG, edge = b.selected ? FIELD_SEL : KEY_EDGE, ink = KEY_TEXT, f = Font::M18, r = 7;
                break;
            case Style::Field: {
                // a box with a value: the chosen one has a blue edge, a value that cannot be used an amber one
                bg          = b.invalid ? BAD_BG : WHITE;
                edge        = b.invalid ? BAD_EDGE : b.selected ? FIELD_SEL : FIELD_EDGE;
                _lcd.fillRoundRect(x, y, w, h, 7, bg);
                _lcd.drawRoundRect(x, y, w, h, 7, edge);
                if (b.selected || b.invalid) {
                    _lcd.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 6, edge);
                }
                return;  // the value is drawn by draw_entry / draw_fields
            }
            case Style::Language:
                bg = pressed ? rgb(0xe5f0f8) : WHITE, edge = LANG_EDGE, ink = LANG_TEXT, f = Font::M18, r = 7;
                break;
            case Style::Toggle: {
                bg   = WHITE;
                edge = LANG_EDGE;
                _lcd.fillRoundRect(x, y, w, h, 7, bg);
                _lcd.drawRoundRect(x, y, w, h, 7, edge);
                text(tx(T_BEEP), x + 12, y + h / 2, Font::R16, BEEP_TEXT, bg, lgfx::middle_left);
                const char* v  = _beep ? tx(T_ON) : tx(T_OFF);
                int         pw = text_width(v, Font::R16) + 16;
                uint16_t    pb = _beep ? ON_BG : OFF_BG;
                _lcd.fillRoundRect(x + w - pw - 10, y + (h - 24) / 2, pw, 24, 5, pb);
                text(v, x + w - 10 - pw / 2, y + h / 2, Font::R16, _beep ? ON_TEXT : OFF_TEXT, pb, lgfx::middle_center);
                return;
            }
        }
        if (!b.enabled) {
            bg   = mix(bg, PAPER, 0.6);
            ink  = mix(ink, PAPER, 0.6);
            edge = mix(edge, PAPER, 0.6);
        }
        if (b.style == Style::Jog && !pressed) {
            _lcd.fillRoundRect(x, y + 2, w, h, r, JOG_SHADE);  // the key's lower edge
            _lcd.fillRoundRect(x, y, w, h - 1, r, bg);
            _lcd.drawRoundRect(x, y, w, h - 1, r, edge);
        } else if (b.style == Style::Key && !pressed) {
            _lcd.fillRoundRect(x, y + 1, w, h, r, LINE);
            _lcd.fillRoundRect(x, y, w, h - 1, r, bg);
            _lcd.drawRoundRect(x, y, w, h - 1, r, edge);
        } else {
            _lcd.fillRoundRect(x, y, w, h, r, bg);
            _lcd.drawRoundRect(x, y, w, h, r, edge);
        }
        if (b.icon >= 0 && (b.style == Style::Menu || b.style == Style::MenuPrimary)) {
            draw_icon(b.icon, x + 14, y + (h - 26) / 2, 26, b.style == Style::MenuPrimary ? WHITE : MENU_ICON, bg);
            text(b.label, x + 52, y + h / 2, f, ink, bg, lgfx::middle_left);
            return;
        }
        if (b.icon >= 0 && !b.label.empty()) {
            // the picture, then the words, together in the middle (the X test's ways round)
            const int s     = h * 55 / 100;
            const int room  = w - s - 26;
            int       width = text_width(b.label, f);
            for (Font smaller : { Font::M18, Font::R16 }) {
                if (width <= room) {
                    break;
                }
                f     = smaller;
                width = text_width(b.label, f);
            }
            const int x0 = x + (w - (s + 8 + width)) / 2;
            draw_icon(b.icon, x0, y + (h - s) / 2, s, ink, bg);
            text(b.label, x0 + s + 8, y + h / 2, f, ink, bg, lgfx::middle_left);
            return;
        }
        if (b.icon >= 0) {
            int s = std::min(w, h) * 5 / 10;
            draw_icon(b.icon, x + (w - s) / 2, y + (h - s) / 2, s, ink, bg);
            return;
        }
        if (b.style == Style::Language) {
            text(b.label, x + 12, y + h / 2, f, ink, bg, lgfx::middle_left);
            return;
        }
        if (text_width(b.label, f) > w - 10) {
            f = Font::R16;
        }
        text(b.label, x + w / 2, y + h / 2, f, ink, bg, lgfx::middle_center);
    }

    // Kou's icons (24 x 24 strokes; the logo 64 x 64), drawn smooth in a little picture first.
    void TouchUi::draw_icon(int icon, int x, int y, int size, uint16_t color, uint16_t bg) {
        lgfx::LGFX_Sprite sp(&_lcd);
        sp.setColorDepth(16);
        if (!sp.createSprite(size, size)) {
            return;
        }
        sp.fillSprite(bg);
        const double vb = icon == I_LOGO ? 64.0 : 24.0;
        const double k  = size / vb;
        auto         P  = [&](double v) { return int32_t(std::lround(v * k)); };
        auto         seg = [&](double x0, double y0, double x1, double y1, double width) {
            sp.drawWideLine(P(x0), P(y0), P(x1), P(y1), float(width * k / 2), color);
        };
        auto poly = [&](std::initializer_list<double> pts, double width, bool closed) {
            std::vector<double> v(pts);
            for (size_t i = 2; i + 1 < v.size(); i += 2) {
                seg(v[i - 2], v[i - 1], v[i], v[i + 1], width);
            }
            if (closed && v.size() >= 4) {
                seg(v[v.size() - 2], v[v.size() - 1], v[0], v[1], width);
            }
        };
        auto ring = [&](double cx, double cy, double r, double width) {
            sp.fillSmoothCircle(P(cx), P(cy), P(r + width / 2), color);
            sp.fillSmoothCircle(P(cx), P(cy), std::max<int32_t>(1, P(r - width / 2)), bg);
        };
        switch (icon) {
            case I_LOGO:
                poly({ 32, 5, 57, 19, 57, 46, 32, 60, 7, 46, 7, 19 }, 3, true);
                poly({ 7, 19, 32, 33, 57, 19 }, 3, false);
                poly({ 32, 33, 32, 60 }, 3, false);
                poly({ 19, 26, 32, 18, 45, 26 }, 3, false);
                sp.fillSmoothCircle(P(32), P(33), P(5), color);
                break;
            case I_RECALIBRATE: {
                // an arrow going round: most of a circle, and its head at the top right
                const double cx = 12.2, cy = 11.9, r = 7.0;
                double       a0 = std::atan2(8 - cy, 18 - cx), a1 = a0 - 2 * M_PI + 0.95;
                for (int i = 0; i < 24; i++) {
                    double t0 = a0 + (a1 - a0) * i / 24, t1 = a0 + (a1 - a0) * (i + 1) / 24;
                    seg(cx + r * std::cos(t0), cy + r * std::sin(t0), cx + r * std::cos(t1), cy + r * std::sin(t1), 1.6);
                }
                poly({ 18, 3, 18, 8, 13, 8 }, 1.6, false);
                break;
            }
            case I_NEW_JOB:
                poly({ 6, 3, 18, 3, 20, 5, 20, 19, 18, 21, 6, 21, 4, 19, 4, 5 }, 1.6, true);
                poly({ 12, 8, 12, 16 }, 1.6, false);
                poly({ 8, 12, 16, 12 }, 1.6, false);
                break;
            case I_MANUAL:
                poly({ 12, 3, 12, 21 }, 1.6, false);
                poly({ 3, 12, 21, 12 }, 1.6, false);
                poly({ 9, 6, 12, 3, 15, 6 }, 1.6, false);
                poly({ 9, 18, 12, 21, 15, 18 }, 1.6, false);
                poly({ 6, 9, 3, 12, 6, 15 }, 1.6, false);
                poly({ 18, 9, 21, 12, 18, 15 }, 1.6, false);
                break;
            case I_PREFERENCE:
                poly({ 4, 7, 20, 7 }, 1.6, false);
                poly({ 4, 17, 20, 17 }, 1.6, false);
                ring(9, 7, 3, 1.6);
                ring(15, 17, 3, 1.6);
                break;
            case I_UP:
                poly({ 6, 15, 12, 9, 18, 15 }, 3, false);
                break;
            case I_DOWN:
                poly({ 6, 9, 12, 15, 18, 9 }, 3, false);
                break;
            case I_LEFT:
                poly({ 15, 6, 9, 12, 15, 18 }, 3, false);
                break;
            case I_RIGHT:
                poly({ 9, 6, 15, 12, 9, 18 }, 3, false);
                break;
            case I_CHECK:
                poly({ 5, 12.5, 10, 17.5, 19.5, 7 }, 2.6, false);
                break;
            case I_CW:
            case I_CCW: {
                // Clockwise: from the top right round by the right, the bottom and the left to the
                // top, the head pointing right. Counter-clockwise: the same, mirrored.
                const double cx = 12, cy = 12.5, r = 7.5;
                const double a0 = -45 * M_PI / 180, a1 = 255 * M_PI / 180;  // y down: the angle grows clockwise
                auto X = [&](double v) { return icon == I_CW ? v : 24 - v; };
                for (int i = 0; i < 30; i++) {
                    double t0 = a0 + (a1 - a0) * i / 30, t1 = a0 + (a1 - a0) * (i + 1) / 30;
                    seg(X(cx + r * std::cos(t0)), cy + r * std::sin(t0), X(cx + r * std::cos(t1)), cy + r * std::sin(t1), 2.0);
                }
                // the head at the end, along the way round
                const double ex = cx + r * std::cos(a1), ey = cy + r * std::sin(a1);
                const double dx = -std::sin(a1), dy = std::cos(a1);  // the way round there
                for (double side : { -1.0, 1.0 }) {
                    const double c = std::cos(0.6), sn = std::sin(0.6) * side;
                    const double hx = -(dx * c - dy * sn), hy = -(dx * sn + dy * c);  // back from the tip, 34 degrees off
                    seg(X(ex), ey, X(ex + 4.5 * hx), ey + 4.5 * hy, 2.0);
                }
                break;
            }
        }
        sp.pushSprite(x, y);
        sp.deleteSprite();
    }

    // The yellow warning sign of Kou's calibration page (90 x 80 units), size wide.
    void TouchUi::draw_sign(int x, int y, int size, uint16_t bg) {
        const int         h = size * 80 / 90 + 2;
        lgfx::LGFX_Sprite sp(&_lcd);
        sp.setColorDepth(16);
        if (!sp.createSprite(size, h)) {
            return;
        }
        sp.fillSprite(bg);
        const double k = size / 90.0;
        auto         P = [&](double v) { return int32_t(std::lround(v * k)); };
        sp.fillTriangle(P(45), P(3), P(4), P(76), P(86), P(76), SIGN_YELLOW);
        sp.drawWideLine(P(45), P(3), P(4), P(76), float(1.6 * k), SIGN_EDGE);
        sp.drawWideLine(P(4), P(76), P(86), P(76), float(1.6 * k), SIGN_EDGE);
        sp.drawWideLine(P(86), P(76), P(45), P(3), float(1.6 * k), SIGN_EDGE);
        sp.fillTriangle(P(41), P(23), P(49), P(23), P(48), P(50), SIGN_RED);
        sp.fillTriangle(P(41), P(23), P(48), P(50), P(42), P(50), SIGN_RED);
        sp.drawWideLine(P(41), P(23), P(49), P(23), float(0.9 * k), SIGN_EDGE);
        sp.drawWideLine(P(49), P(23), P(48), P(50), float(0.9 * k), SIGN_EDGE);
        sp.drawWideLine(P(48), P(50), P(42), P(50), float(0.9 * k), SIGN_EDGE);
        sp.drawWideLine(P(42), P(50), P(41), P(23), float(0.9 * k), SIGN_EDGE);
        sp.fillSmoothCircle(P(45), P(63), P(6), SIGN_EDGE);
        sp.fillSmoothCircle(P(45), P(63), P(5) - 1, SIGN_RED);
        sp.pushSprite(x, y);
        sp.deleteSprite();
    }

    // Every page of a job: its step (top left) and Abort (top right).
    void TouchUi::draw_job_header(int number, bool abort_button) {
        if (number > 0) {
            char t[32];
            std::snprintf(t, sizeof(t), tx(T_STEP), number);
            uint16_t bg = (_page == Page::Depth || _page == Page::Diameters) ? PANEL : PAPER;
            text(t, 18, 8, Font::R16, MUTED, bg);
        }
        if (abort_button) {
            Button b;
            b.id    = B_ABORT;
            b.x     = 354;
            b.y     = 8;
            b.w     = 108;
            b.h     = 43;
            b.label = tx(T_ABORT);
            b.style = Style::Abort;
            add_button(b);
        }
    }

    // Kou's keypad: 1 2 3 / 4 5 6 / 7 8 9 / . 0 DEL, 3 columns from x, 4 rows from y.
    void TouchUi::draw_keypad(int x0, int y0) {
        const char* keys[12] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "0", tx(T_DEL) };
        const int   ids[12]  = { B_KEY_0 + 1, B_KEY_0 + 2, B_KEY_0 + 3, B_KEY_0 + 4, B_KEY_0 + 5, B_KEY_0 + 6,
                                 B_KEY_0 + 7, B_KEY_0 + 8, B_KEY_0 + 9, B_KEY_POINT, B_KEY_0,     B_KEY_DEL };
        for (int i = 0; i < 12; i++) {
            Button b;
            b.id    = ids[i];
            b.x     = x0 + (i % 3) * 72;
            b.y     = y0 + (i / 3) * 64;
            b.w     = 66;
            b.h     = 59;
            b.label = keys[i];
            b.style = ids[i] == B_KEY_DEL ? Style::KeyDel : Style::Key;
            add_button(b);
        }
    }

    // Step 3's value box, with why the last value was refused under it.
    void TouchUi::draw_entry() {
        Button box;
        box.x     = 18;
        box.y     = 150;
        box.w     = 210;
        box.h     = 52;
        box.style = Style::Field;
        box.selected = true;
        draw_button(box);
        text(_entry, 18 + 210 - 12, 150 + 26, Font::R30, FIELD_TEXT, WHITE, lgfx::middle_right);
        std::string why;
        {
            Lock l(_mutex);
            why = _refusal;
        }
        // Under the box: the range, from the least a cut may go deeper to max_pass_mm (2026-12-01;
        // at the top right it covered Abort). A refused value puts the reason there instead, in
        // red; it names the limit, and typing again brings the range back.
        _lcd.fillRect(18, 206, 219, 38, PANEL);
        if (why.empty()) {
            char range[48];
            std::snprintf(range, sizeof(range), tx(T_RANGE_UM), CutSettings::MIN_PASS_MM * 1000, _owner.cut_settings().max_pass_mm * 1000);
            text(range, 18, 208, Font::R16, MUTED, PANEL);
        } else {
            lines(why, 18, 208, 18, Font::R16, ERROR_RED, PANEL, 214, 2);
        }
    }

    // The preferences and the X test: the range of box i (0 or 1). False on other pages.
    bool TouchUi::field_limits(int i, double& lo, double& hi) {
        const double x_max = _owner.max_rate(X_AXIS);
        if (_page == Page::Preference) {
            lo = 1;
            hi = i == 0 ? x_max : std::min(_owner.max_rate(Y_AXIS), _owner.max_rate(Z_AXIS));
            return true;
        }
        if (_page == Page::XTest) {
            lo = i == 0 ? XTEST_MIN_S : XTEST_MIN_RPM;
            hi = i == 0 ? XTEST_MAX_S : x_max;
            return true;
        }
        return false;
    }

    // What box i of the page takes (2026-12-03, see core/Entry.h): Step 3 and Step 5 in whole µm,
    // the preferences and the X test with one decimal. The keypad refuses a digit beyond it.
    EntryRule TouchUi::entry_rule(int i) {
        if (_page == Page::Depth) {
            return { CutSettings::MIN_PASS_MM * 1000, _owner.cut_settings().max_pass_mm * 1000, 0 };
        }
        if (_page == Page::Diameters) {
            return { MIN_DIAMETER_MM * 1000, MAX_DIAMETER_MM * 1000, 0 };
        }
        double lo = 1, hi = 0;
        field_limits(i, lo, hi);
        return { lo, hi > 0 ? hi : 99999, 1 };
    }

    // A box's name, and on its right the range it takes (the unit is in the box).
    void TouchUi::field_label(int word, double lo, double hi, int y) {
        text(tx(word), 18, y, Font::R18, PREF_LABEL, PANEL);
        char r[32];
        std::snprintf(r, sizeof(r), "%.0f–%.0f", lo, hi);
        text(r, 228, y + 10, Font::R16, MUTED, PANEL, lgfx::middle_right);
    }

    // Step 5, the preferences and the X test: the two boxes, the chosen one with a blue edge.
    // On the preferences and the X test a value above its limit turns its box amber at once, with
    // a warning above the keypad (2026-12-01); one below its limit is refused when it is used.
    void TouchUi::draw_fields() {
        const bool step5 = _page == Page::Diameters;
        const bool xt    = _page == Page::XTest;
        const int  y0    = step5 ? 52 : xt ? 66 : 37;
        const int  y1    = step5 ? 134 : xt ? 134 : 108;
        const int  h     = step5 ? 50 : xt ? 40 : 42;
        double     v[2];
        for (int i = 0; i < 2; i++) {
            v[i] = _field[i].empty() ? NAN : std::strtod(_field[i].c_str(), nullptr);
        }
        const bool bad = step5 && v[0] > 0 && v[1] > 0 && v[0] < v[1];  // Kou: the target above the diameter now
        bool       over[2] = { false, false };
        double     top[2]  = { 0, 0 };
        for (int i = 0; i < 2 && !step5; i++) {
            double lo;
            over[i] = field_limits(i, lo, top[i]) && top[i] > 0 && v[i] > top[i] + 1e-9;
        }
        for (int i = 0; i < 2; i++) {
            Button b;
            b.id       = B_FIELD_0 + i;
            b.x        = 18;
            b.y        = i == 0 ? y0 : y1;
            b.w        = 210;
            b.h        = h;
            b.style    = Style::Field;
            b.selected = _field_sel == i;
            b.invalid  = bad || over[i];
            bool known = false;
            for (auto& o : _buttons) {
                if (o.id == b.id) {
                    o     = b;
                    known = true;
                }
            }
            if (!known) {
                _buttons.push_back(b);
            }
            draw_button(b);
            uint16_t bg = b.invalid ? BAD_BG : WHITE;
            if (!step5) {
                const char* unit = xt ? (i == 0 ? "s" : tx(T_REV_MIN)) : tx(i == 0 ? T_REV_MIN : T_MM_MIN);
                text(unit, b.x + 10, b.y + h / 2, Font::R16, MUTED, bg, lgfx::middle_left);
            }
            text(_field[i], b.x + b.w - 12, b.y + h / 2, Font::R30, FIELD_TEXT, bg, lgfx::middle_right);
        }
        if (!step5) {
            // above the keypad: why a value cannot be used, else a value over its limit, else
            // (X test) its news, else "Keypad"
            std::string warning = _field_error;
            for (int i = 0; i < 2 && warning.empty(); i++) {
                if (over[i]) {
                    char t[96];
                    std::snprintf(t, sizeof(t), tx(xt ? (i == 0 ? T_XT_OVER_S : T_SPINDLE_OVER) : (i == 0 ? T_SPINDLE_OVER : T_GANTRY_OVER)), top[i]);
                    warning = t;
                }
            }
            std::string note;
            if (xt) {
                Lock l(_mutex);
                note = _xt_note;
            }
            _lcd.fillRect(237, 0, W - 237, 54, WHITE);
            if (!warning.empty()) {
                _lcd.fillRoundRect(245, 6, 226, 46, 5, WARN_BG);
                _lcd.drawRoundRect(245, 6, 226, 46, 5, WARN_EDGE);
                draw_sign(251, 14, 32, WARN_BG);
                lines(warning, 289, 10, 19, Font::R16, WARN_TEXT, WARN_BG, 178, 2);
            } else if (!note.empty()) {
                lines(note, 249, 8, 19, Font::R16, INK, WHITE, 222, 2);
            } else {
                text(tx(T_KEYPAD), 348, 22, Font::R16, MUTED, WHITE, lgfx::middle_center);
            }
            return;
        }
        std::string why;
        {
            Lock l(_mutex);
            why = _refusal;
        }
        if (bad && why.empty()) {
            why = tx(T_REF_TARGET);
        }
        _lcd.fillRect(18, 190, 219, 52, PANEL);
        if (!why.empty()) {
            use(Font::R16);
            _lcd.fillRoundRect(18, 192, 210, 46, 5, WARN_BG);
            _lcd.drawRoundRect(18, 192, 210, 46, 5, WARN_EDGE);
            lines(why, 26, 197, 18, Font::R16, WARN_TEXT, WARN_BG, 196, 2);
        } else {
            char range[48];  // as under Step 3's box (2026-12-03)
            std::snprintf(range, sizeof(range), tx(T_RANGE_UM), MIN_DIAMETER_MM * 1000, MAX_DIAMETER_MM * 1000);
            text(range, 18, 196, Font::R16, MUTED, PANEL);
        }
    }

    // Steps 1 and 2: "Click Next when ready." and Next.
    void TouchUi::draw_footer(bool next_enabled) {
        _lcd.drawFastHLine(18, 248, 444, FOOT_LINE);
        text(tx(T_NEXT_WHEN_READY), 18, 283, Font::R16, READY, PAPER, lgfx::middle_left);
        Button b;
        b.id      = B_NEXT;
        b.x       = 334;
        b.y       = 258;
        b.w       = 128;
        b.h       = 52;
        b.label   = tx(T_NEXT);
        b.style   = Style::Primary;
        b.enabled = next_enabled;
        add_button(b);
    }

    int TouchUi::mx(int x, int cx) const { return _owner._switch_c_on_right ? x : 2 * cx - x; }

    uint16_t TouchUi::steel(double t) {
        // Kou's steel: #889aab, #d3dce5 at 20 %, #f7fafc at 42 %, #cad5df at 70 %, #8497a9
        static const double   at[5]  = { 0, 0.2, 0.42, 0.7, 1.0 };
        static const uint16_t col[5] = { rgb(0x889aab), rgb(0xd3dce5), rgb(0xf7fafc), rgb(0xcad5df), rgb(0x8497a9) };
        for (int i = 1; i < 5; i++) {
            if (t <= at[i]) {
                return mix(col[i - 1], col[i], (t - at[i - 1]) / (at[i] - at[i - 1]));
            }
        }
        return col[4];
    }

    // The diamond tool (Kou's 24-unit drawing) with its centre at cx, cy, k pixels a unit.
    void TouchUi::blade(lgfx::LovyanGFX& g, double cx, double cy, double k, uint16_t bg) {
        (void)bg;
        auto X = [&](double u) { return int32_t(std::lround(cx + u * k)); };
        auto Y = [&](double u) { return int32_t(std::lround(cy + u * k)); };
        auto quad = [&](double ax, double ay, double bx, double by, double qx, double qy, double dx, double dy, uint16_t c) {
            g.fillTriangle(X(ax), Y(ay), X(bx), Y(by), X(qx), Y(qy), c);
            g.fillTriangle(X(ax), Y(ay), X(qx), Y(qy), X(dx), Y(dy), c);
        };
        quad(-7, 7, 7, 7, 10, 23, -10, 23, HOLDER);  // the holder
        g.drawLine(X(-7), Y(7), X(7), Y(7), HOLDER_EDGE);
        g.drawLine(X(7), Y(7), X(10), Y(23), HOLDER_EDGE);
        g.drawLine(X(10), Y(23), X(-10), Y(23), HOLDER_EDGE);
        g.drawLine(X(-10), Y(23), X(-7), Y(7), HOLDER_EDGE);
        quad(-5, 9, 5, 9, 7, 21, -7, 21, HOLDER_IN);
        quad(0, -12, 7, 0, 0, 12, -7, 0, DIAMOND);  // the diamond
        g.fillTriangle(X(0), Y(-10), X(5), Y(0), X(0), Y(0), DIAMOND_HI);
        g.fillTriangle(X(0), Y(0), X(5), Y(0), X(0), Y(10), DIAMOND_LO);
        g.drawLine(X(0), Y(-12), X(7), Y(0), DIAMOND_EDGE);
        g.drawLine(X(7), Y(0), X(0), Y(12), DIAMOND_EDGE);
        g.drawLine(X(0), Y(12), X(-7), Y(0), DIAMOND_EDGE);
        g.drawLine(X(-7), Y(0), X(0), Y(-12), DIAMOND_EDGE);
    }

    // Steps 1 and 2: Kou's tube (147 x 112 units) in its white box, k pixels a unit, from ox, oy.
    // The blade is drawn by animate_blade.
    void TouchUi::tube_scene(lgfx::LovyanGFX& g, int ox, int oy, int bx, int by, double k) {
        (void)bx;
        (void)by;
        const int cx = ox + int(73.5 * k);
        auto      X  = [&](double u) { return mx(int(std::lround(ox + u * k)), cx); };
        auto      Y  = [&](double u) { return int(std::lround(oy + u * k)); };
        // the body, from the open end (left in Kou's drawing) to the rounded end, shaded like steel
        const int top = Y(35), bottom = Y(53);
        for (int y = top; y <= bottom; y++) {
            double   t   = double(y - top) / (bottom - top);
            double   dy  = (oy + 44 * k - y) / (9 * k);
            double   cap = 5.25 * k * std::sqrt(std::max(0.0, 1 - dy * dy));
            int      x0 = X(12), x1 = mx(int(std::lround(ox + 133 * k + cap)), cx);
            uint16_t c  = (y == top || y == bottom) ? TUBE_EDGE : steel(t);
            g.drawFastHLine(std::min(x0, x1), y, std::abs(x1 - x0) + 1, c);
            g.drawPixel(x1, y, TUBE_EDGE);
        }
        g.drawFastHLine(std::min(X(15), X(132)), Y(39), std::abs(X(132) - X(15)), HIGHLIGHT);
        // the open end: a light-to-dark face and the bore
        for (int x = -int(4 * k); x <= int(4 * k); x++) {
            double hy = 9 * k * std::sqrt(std::max(0.0, 1 - double(x * x) / (16 * k * k)));
            g.drawFastVLine(X(12) + x, int(oy + 44 * k - hy), int(2 * hy) + 1, mix(FACE_DARK, FACE_LIGHT, (x + 4 * k) / (8 * k)));
        }
        g.fillEllipse(X(12), Y(44), int(2.3 * k), int(6 * k), BORE_SMALL);
        // the ground under the blade
        g.fillRect(std::min(X(9), X(140)), Y(99) - 1, std::abs(X(140) - X(9)), 2, POS_GROUND1);
        g.drawFastHLine(std::min(X(9), X(140)), Y(103), std::abs(X(140) - X(9)), POS_GROUND2);
    }

    // The blade's hint animation (Kou: up and down in Step 1, along the tube in Step 2), in a
    // little picture so that it does not flicker.
    void TouchUi::animate_blade(bool along, uint32_t ms) {
        const double k = 1.143, ox = 54, oy = 112;
        const int    cx = int(ox + 73.5 * k);
        // the strip the blade moves in, under the tube and above the ground
        const int x0 = along ? int(ox + (137 - 125 - 13) * k) : int(ox + (128 - 13) * k);
        const int x1 = along ? int(ox + (137 + 13) * k) : int(ox + (128 + 13) * k);
        const int y0 = int(oy + 56 * k), y1 = int(oy + 97 * k);
        const int left = std::min(mx(x0, cx), mx(x1, cx));
        const int w = x1 - x0, h = y1 - y0;
        lgfx::LGFX_Sprite* spp = reuse(_anim_sprite, w, h);
        if (!spp) {
            return;
        }
        lgfx::LGFX_Sprite& sp = *spp;
        sp.fillSprite(WHITE);
        double bx, by = 72;
        if (along) {
            double t = std::fmod(ms / 3200.0, 1.0);
            double e = (1 - std::cos(2 * M_PI * t)) / 2;  // out and back, easing
            bx       = 137 - 125 * e;
        } else {
            bx = 128;
            by = 72 + 2 * std::cos(2 * M_PI * ms / 1100.0);
            // Kou's "+" where the blade should touch
            int hx = mx(int(ox + 130 * k), cx) - left, hy = int(oy + 57.5 * k) - y0;
            sp.drawFastVLine(hx, hy - 2, 5, HINT);
            sp.drawFastHLine(hx - 3, hy, 7, HINT);
        }
        int px = mx(int(std::lround(ox + bx * k)), cx) - left;
        blade(sp, px, oy + by * k - y0, k, WHITE);
        sp.pushSprite(left, y0);
    }

    lgfx::LGFX_Sprite* TouchUi::reuse(lgfx::LGFX_Sprite*& sp, int w, int h) {
        if (sp && (sp->width() != w || sp->height() != h)) {
            sp->deleteSprite();
            delete sp;
            sp = nullptr;
        }
        if (!sp) {
            sp = new lgfx::LGFX_Sprite(&_lcd);
            sp->setColorDepth(16);
            if (!sp->createSprite(w, h)) {
                delete sp;
                sp = nullptr;
            }
        }
        return sp;
    }

    // ------------------------------------------------------------------ pages

    void TouchUi::draw_page(Page p) {
        _buttons.clear();
        switch (p) {
            case Page::Boot:
                draw_boot(0);
                break;
            case Page::Calibration:
                draw_calibration();
                break;
            case Page::Menu:
                draw_menu();
                break;
            case Page::Position:
                draw_position(false);
                break;
            case Page::Length:
                draw_position(true);
                break;
            case Page::Depth:
                draw_depth();
                break;
            case Page::Cutting:
                draw_cutting();
                break;
            case Page::Contact:
            case Page::Result:
            case Page::Abort:
                draw_question(p);
                break;
            case Page::Diameters:
                draw_diameters();
                break;
            case Page::Back:
            case Page::Busy:
                draw_back();
                break;
            case Page::Manual:
                draw_manual();
                break;
            case Page::XTest:
                draw_xtest();
                break;
            case Page::Preference:
                draw_preference();
                break;
            case Page::Warning:
                draw_warning();
                break;
        }
        _anim_next = 0;  // the moving parts at once
    }

    void TouchUi::draw_boot(uint32_t ms) {
        if (ms == 0) {
            _lcd.fillScreen(PAPER);
            draw_icon(I_LOGO, 240 - 39, 64, 78, LOGO_BLUE, PAPER);
            text("Ceratek", 240, 172, Font::B34, INK, PAPER, lgfx::middle_center);
            spaced(tx(T_PRECISION), 240, 196, Font::M13, BOOT_SUB, PAPER, 2);
        }
        // the loading line: a short piece running along it
        const int lx = 240 - 72, ly = 230, lw = 144, lh = 4;
        _lcd.fillRect(lx, ly, lw, lh, BOOT_LINE);
        double t   = std::fmod(ms / 1200.0, 1.0);
        int    seg = lw * 40 / 100;
        int    sx  = lx + int((-1 + 4.5 * t) * seg);
        int    a = std::max(sx, lx), b = std::min(sx + seg, lx + lw);
        if (b > a) {
            _lcd.fillRect(a, ly, b - a, lh, BOOT_SEG);
        }
        const bool second = ms >= 1300;
        if (ms == 0 || second != _boot_second) {
            _boot_second = second;
            _lcd.fillRect(0, 244, W, 24, PAPER);
            text(tx(second ? T_STARTING : T_POWERING_ON), 240, 256, Font::R16, BOOT_STATUS, PAPER, lgfx::middle_center);
        }
    }

    void TouchUi::draw_calibration() {
        JobView v;
        bool    running, motion_off;
        {
            Lock l(_mutex);
            v       = _view;
            running = _running;
        }
        motion_off      = !_owner.motion_allowed();
        const bool done = v.step != JobView::Step::Calibrating || v.at_origin;
        _cal_axes_drawn = -1;
        _lcd.fillScreen(PAPER);
        draw_sign(24, 21, 73, PAPER);
        if (done) {
            text(tx(T_CALIBRATION), 116, 34, Font::M25, INK, PAPER);
            text(tx(T_COMPLETE), 116, 66, Font::R18, PLEASE, PAPER);
            draw_icon(I_CHECK, 116 + text_width(tx(T_COMPLETE), Font::R18) + 6, 64, 22, CHECK, PAPER);
        } else {
            text(tx(T_CALIBRATING), 116, 34, Font::M25, INK, PAPER);
            text(tx(T_PLEASE_WAIT), 116, 66, Font::R18, PLEASE, PAPER);
        }
        text(tx(T_PROGRESS), 24, 128, Font::M18, INK, PAPER, lgfx::middle_left);
        // the three switches in the order they are found: B (Y), C (Z1), A (Z2) (2026-12-01)
        const char* names[3] = { tx(T_Y_AXIS), tx(T_Z1_AXIS), tx(T_Z2_AXIS) };
        for (int i = 0; i < 3; i++) {
            int x = 24 + i * 147;
            _lcd.fillRoundRect(x, 160, 137, 71, 8, WHITE);
            _lcd.drawRoundRect(x, 160, 137, 71, 8, LINE);
            text(names[i], x + 68, 182, Font::M18, INK, WHITE, lgfx::middle_center);
        }
        if (motion_off) {
            text(tx(T_MOTION_OFF), 240, 290, Font::R16, ERROR_RED, PAPER, lgfx::middle_center);
        }
        if (!done) {
            Button b;
            b.id    = running ? B_ABORT : B_STOP;
            b.x     = 354;
            b.y     = 8;
            b.w     = 108;
            b.h     = 43;
            b.label = tx(running ? T_ABORT : T_STOP);
            b.style = Style::Abort;
            add_button(b);
        }
    }

    void TouchUi::draw_menu() {
        bool calibrated, busy_now, alert_text;
        {
            Lock l(_mutex);
            calibrated = _calibrated;
            busy_now   = _busy || _running;
            alert_text = !_alert_text.empty();
        }
        const bool allowed = _owner.motion_allowed();
        _lcd.fillScreen(HOME_BG);
        _lcd.fillRoundRect(18, 16, 174, 288, 12, BRAND);
        draw_icon(I_LOGO, 105 - 36, 72, 73, LOGO_LIGHT, BRAND);
        text("Ceratek", 105, 176, Font::B34, WHITE, BRAND, lgfx::middle_center);
        spaced(tx(T_CONTROL_SYSTEM), 105, 204, Font::M13, BRAND_SMALL, BRAND, 2);
        (void)alert_text;
        if (!calibrated) {
            // Kou: the warning sign lights only when something needs looking at
            draw_sign(150, 26, 34, BRAND);
            Button w;  // a tap shows why (2026-12-01)
            w.id    = B_WARN;
            w.x     = 134;
            w.y     = 16;
            w.w     = 58;
            w.h     = 54;
            w.hidden = true;
            _buttons.push_back(w);  // touch area only: the sign is its picture
        }
        const int   ids[4]   = { B_RECALIBRATE, B_NEW_JOB, B_MANUAL, B_PREFERENCE };
        const int   words[4] = { T_RECALIBRATION, T_NEW_JOB, T_MANUAL_CONTROL, T_PREFERENCE };
        const int   icons[4] = { I_RECALIBRATE, I_NEW_JOB, I_MANUAL, I_PREFERENCE };
        for (int i = 0; i < 4; i++) {
            Button b;
            b.id      = ids[i];
            b.x       = 210;
            b.y       = 16 + i * 74;
            b.w       = 252;
            b.h       = 63;
            b.label   = tx(words[i]);
            b.style   = ids[i] == B_NEW_JOB ? Style::MenuPrimary : Style::Menu;
            b.icon    = icons[i];
            b.enabled = ids[i] == B_PREFERENCE || (allowed && !busy_now);
            add_button(b);
        }
    }

    // Steps 1 (along = false) and 2.
    void TouchUi::draw_position(bool along) {
        _lcd.fillScreen(PAPER);
        draw_job_header(along ? 2 : 1);
        const bool c_right = _owner._switch_c_on_right;
        int        words   = along ? (c_right ? T_STEP2_LEFT : T_STEP2_RIGHT) : (c_right ? T_STEP1_RIGHT : T_STEP1_LEFT);
        lines(tx(words), 18, 30, 25, Font::M21, INK, PAPER);
        // the picture in its white box (Kou: 160 x 101 at 320 x 240)
        _lcd.fillRoundRect(18, 112, 240, 128, 10, WHITE);
        _lcd.drawRoundRect(18, 112, 240, 128, 10, SCENE_EDGE);
        tube_scene(_lcd, 54, 112, 18, 112, 1.143);
        animate_blade(along, 0);
        // the arrows (Kou: up / down in Step 1, left / right in Step 2)
        Button b;
        b.style = Style::Jog;
        b.w     = 72;
        b.h     = 60;
        if (!along) {
            b.id   = B_JOG_UP;
            b.icon = I_UP;
            b.x    = 333;
            b.y    = 112;
            add_button(b);
            b.id   = B_JOG_DOWN;
            b.icon = I_DOWN;
            b.y    = 180;
            add_button(b);
        } else {
            b.id   = B_JOG_LEFT;
            b.icon = I_LEFT;
            b.x    = 289;
            b.y    = 146;
            add_button(b);
            b.id   = B_JOG_RIGHT;
            b.icon = I_RIGHT;
            b.x    = 376;
            add_button(b);
        }
        draw_footer(true);
    }

    // Step 3: how much further toward the tube the next cut goes.
    void TouchUi::draw_depth() {
        uint32_t question;
        bool     asking;
        {
            Lock l(_mutex);
            question = _question;
            asking   = _ask == Ask::Number;
        }
        if (asking && question != _entry_question) {
            _entry_question = question;
            _entry.clear();  // Kou: the box starts empty
        }
        _lcd.fillRect(0, 0, 237, H, PANEL);
        _lcd.fillRect(237, 0, W - 237, H, WHITE);
        draw_job_header(3);
        lines(tx(T_STEP3), 18, 30, 27, Font::M21, INK, PANEL);
        text(tx(T_UNIT_UM), 249, 15, Font::R16, MUTED, WHITE, lgfx::middle_left);  // in µm since 2026-12-01; the range is under the box
        draw_keypad(249, 57);
        draw_entry();
        Button c;
        c.id      = B_CONFIRM;
        c.x       = 18;
        c.y       = 248;
        c.w       = 210;
        c.h       = 56;
        c.label   = tx(T_CONFIRM);
        c.style   = Style::Primary;
        c.enabled = asking;
        add_button(c);
    }

    void TouchUi::draw_cutting() {
        JobView v;
        {
            Lock l(_mutex);
            v = _view;
        }
        _lcd.fillScreen(PAPER);
        draw_job_header(v.number);
        text(tx(T_CUTTING), 24, 28, Font::M25, INK3, PAPER);
        char t[96];
        if (v.passes > 1) {
            std::snprintf(t, sizeof(t), tx(T_CUT_OF), v.pass, v.passes);
        } else {
            std::snprintf(t, sizeof(t), "%s", tx(T_PLEASE_WAIT));
        }
        text(t, 24, 60, Font::R18, CAPTION, PAPER);
        const double key = v.depth_mm * 1000 + v.pass;
        if (key != _cut_key) {
            _cut_key    = key;  // a new cut: it starts when X turns
            _cut_done   = 0;
            _cut_x0_set = false;
        }
        _cut_blade_x = -1;
        _cut_trail_x = -1;
        _cut_bar     = -1;
        _cut_text.clear();
        for (int& r : _stripe_rows) {
            r = -1;
        }
        draw_cut_scene();
        _lcd.fillRoundRect(24, 256, 432, 7, 3, TRACK);
        update_cut(true);
    }

    // Kou's cutting picture (288 x 126 units): 1.5 px a unit across, 1.27 down, from 24, 86.
    namespace {
        constexpr double CUT_OX = 24, CUT_OY = 86, CUT_KX = 1.5, CUT_KY = 1.27;
        int              cut_x(double u) { return int(std::lround(CUT_OX + u * CUT_KX)); }
        int              cut_y(double u) { return int(std::lround(CUT_OY + u * CUT_KY)); }
    }

    void TouchUi::draw_cut_scene() {
        const int cx  = cut_x(144);
        const int top = cut_y(31), bottom = cut_y(71);
        for (int y = top; y <= bottom; y++) {
            double   t   = double(y - top) / (bottom - top);
            double   dy  = (CUT_OY + 51 * CUT_KY - y) / (20 * CUT_KY);
            double   cap = 7.5 * CUT_KX * std::sqrt(std::max(0.0, 1 - dy * dy));
            int      x0 = mx(cut_x(28), cx), x1 = mx(int(std::lround(CUT_OX + 250 * CUT_KX + cap)), cx);
            uint16_t c  = (y == top || y == bottom) ? TUBE_EDGE : steel(t);
            _lcd.drawFastHLine(std::min(x0, x1), y, std::abs(x1 - x0) + 1, c);
            _lcd.drawPixel(x1, y, TUBE_EDGE);
        }
        int hy = cut_y(39);  // the light along the top
        _lcd.drawFastHLine(std::min(mx(cut_x(32), cx), mx(cut_x(250), cx)), hy, std::abs(cut_x(250) - cut_x(32)), mix(steel(double(hy - top) / (bottom - top)), WHITE, 0.65));
        draw_face(_cut_angle);
        // the ground with its marks
        int g0 = std::min(mx(cut_x(22), cx), mx(cut_x(264), cx)), gw = std::abs(cut_x(264) - cut_x(22));
        _lcd.fillRect(g0, cut_y(111) - 1, gw, 3, GROUND1);
        _lcd.drawFastHLine(g0, cut_y(116), gw, GROUND2);
        for (int i = 0; i < 12; i++) {
            _lcd.drawFastVLine(mx(cut_x(28 + i * 20), cx), cut_y(117), 4, TICK);
        }
        _lcd.drawFastHLine(24, 247, 432, SCENE_LINE);
    }

    // The tube's open end, its bore, and a light mark that goes round as the tube turns.
    void TouchUi::draw_face(double angle) {
        const int    cx = cut_x(144);
        const double fx = CUT_OX + 28 * CUT_KX, fy = CUT_OY + 51 * CUT_KY;
        const double rx = 7 * CUT_KX, ry = 20 * CUT_KY;
        for (int x = -int(rx); x <= int(rx); x++) {
            double hy = ry * std::sqrt(std::max(0.0, 1 - double(x * x) / (rx * rx)));
            _lcd.drawFastVLine(mx(int(fx) + x, cx), int(fy - hy), int(2 * hy) + 1, mix(FACE_DARK, FACE_LIGHT, (x + rx) / (2 * rx)));
        }
        _lcd.drawEllipse(mx(int(fx), cx), int(fy), int(rx), int(ry), FACE_EDGE);
        _lcd.fillEllipse(mx(int(fx), cx), int(fy), int(4.2 * CUT_KX), int(14.5 * CUT_KY), BORE);
        _lcd.fillEllipse(mx(int(fx), cx), int(fy), int(2.8 * CUT_KX), int(12 * CUT_KY), BORE2);
        int mxp = mx(int(std::lround(fx + std::sin(angle) * 5 * CUT_KX)), cx);
        int myp = int(std::lround(fy + std::cos(angle) * 17 * CUT_KY));
        _lcd.fillCircle(mxp, myp, 2, HIGHLIGHT);
    }

    // Three faint lines on the tube that move as it turns (Kou's stripes).
    void TouchUi::draw_stripes(double angle) {
        const int cx  = cut_x(144);
        const int top = cut_y(31), bottom = cut_y(71), hy = cut_y(39);
        const int x0 = std::min(mx(cut_x(36), cx), mx(cut_x(250), cx)), w = std::abs(cut_x(250) - cut_x(36));
        auto      base = [&](int y) {
            uint16_t c = steel(double(y - top) / (bottom - top));
            return y == hy ? mix(c, WHITE, 0.65) : c;
        };
        int rows[3];
        for (int i = 0; i < 3; i++) {
            double a = angle + i * 2 * M_PI / 3;
            rows[i]  = cut_y(51 + std::sin(a) * 16);
        }
        for (int i = 0; i < 3; i++) {
            int r = _stripe_rows[i];
            if (r > top && r < bottom && r != rows[0] && r != rows[1] && r != rows[2]) {
                _lcd.drawFastHLine(x0, r, w, base(r));  // the old line goes
            }
        }
        for (int i = 0; i < 3; i++) {
            double a       = angle + i * 2 * M_PI / 3;
            double opacity = 0.12 + 0.28 * (1 + std::cos(a)) / 2;  // stronger than Kou's 4-14 %: a small screen
            if (rows[i] > top && rows[i] < bottom) {
                _lcd.drawFastHLine(x0, rows[i], w, mix(base(rows[i]), STRIPE, opacity));
            }
            _stripe_rows[i] = rows[i];
        }
    }

    // The blade under the tube at x (screen), in a little picture covering where it was.
    void TouchUi::draw_cut_blade(int x) {
        const int y0 = cut_y(71) + 1, h = cut_y(96) - y0;
        const int w  = 60;
        if (_cut_blade_x >= 0 && std::abs(x - _cut_blade_x) > 16) {
            _lcd.fillRect(_cut_blade_x - w / 2, y0, w, h, PAPER);  // a jump: the old one goes first
        }
        lgfx::LGFX_Sprite* spp = reuse(_blade_sprite, w, h);
        if (!spp) {
            return;
        }
        lgfx::LGFX_Sprite& sp = *spp;
        sp.fillSprite(PAPER);
        blade(sp, w / 2, CUT_OY + 83 * CUT_KY - y0, CUT_KX * 0.85, PAPER);
        sp.fillCircle(w / 2, int(std::lround(CUT_OY + 71.5 * CUT_KY)) - y0, 2, TIP);
        sp.pushSprite(x - w / 2, y0);
        _cut_blade_x = x;
    }

    // The cut, ten times a second: how far the blade has gone (from the controller's Z once the
    // tube turns), the turning tube, the blade and its trail, the bar and the numbers.
    void TouchUi::update_cut(bool force) {
        JobView v;
        {
            Lock l(_mutex);
            v = _view;
        }
        LiveStatus live = _owner.live();
        if (live.valid && live.status.has_mpos && live.status.mpos.size() >= 3) {
            const double x = live.status.mpos[0], z = live.status.mpos[2];
            if (!_cut_x0_set) {
                _cut_x0     = x;
                _cut_x0_set = true;
            }
            const bool turning = std::fabs(x - _cut_x0) > 0.01;
            if (turning) {
                _cut_done = std::max(_cut_done, std::min(std::fabs(z - v.z_start), v.length_mm));
                if (live.status.state == "Run") {
                    _cut_angle += 2 * M_PI * 0.1 / 1.8;  // Kou: a turn in 1.8 s on the picture
                }
            }
        }
        const double p  = v.length_mm > 0 ? _cut_done / v.length_mm : 0;
        const int    cx = cut_x(144);
        draw_stripes(_cut_angle);
        draw_face(_cut_angle);
        // the blade, from the start end (Kou: right) toward the far end, 220 units in all
        const int bx = mx(int(std::lround(cut_x(250) - p * 220 * CUT_KX)), cx);
        if (force || bx != _cut_blade_x) {
            draw_cut_blade(bx);
        }
        const int ty = cut_y(71);
        const int sx = mx(cut_x(250), cx);
        if (_cut_trail_x < 0) {
            _cut_trail_x = sx;
        }
        if (bx != _cut_trail_x) {
            int a = std::min(bx, _cut_trail_x), b = std::max(bx, _cut_trail_x);
            _lcd.drawFastHLine(a, ty, b - a + 1, TRAIL);
            _lcd.drawFastHLine(a, ty - 1, b - a + 1, TRAIL);
            _cut_trail_x = bx;
        }
        const int bar = int(432 * p + 0.5);
        if (bar > _cut_bar) {
            _lcd.fillRoundRect(24, 256, std::max(bar, 6), 7, 3, FILL);
            _cut_bar = bar;
        }
        char left[48], right[16];
        std::snprintf(left, sizeof(left), "%.2f / %.1f mm", _cut_done, v.length_mm);
        std::snprintf(right, sizeof(right), "%d%%", int(p * 100 + 0.5));
        std::string key = std::string(left) + "|" + right;
        if (force || key != _cut_text) {
            _cut_text = key;
            _lcd.fillRect(24, 268, 432, 26, PAPER);
            text(left, 24, 280, Font::R18, STATUS, PAPER, lgfx::middle_left);
            text(right, 456, 280, Font::M18, PERCENT, PAPER, lgfx::middle_right);
        }
    }

    // Step 4 (Contact), Step 6 (Result) and the Abort question.
    void TouchUi::draw_question(Page p) {
        JobView v;
        bool    asking;
        {
            Lock l(_mutex);
            v      = _view;
            asking = _ask == Ask::Confirm;
        }
        _lcd.fillScreen(PAPER);
        if (p != Page::Abort) {
            draw_job_header(v.number);
        }
        Button yes, no;
        yes.x = 24, yes.y = 232, yes.w = 209, yes.h = 61;
        no.x = 248, no.y = 232, no.w = 208, no.h = 61;
        if (p == Page::Abort) {
            text(tx(T_ABORT_Q), 24, 64, Font::M25, INK2, PAPER);
            lines(tx(T_ABORT_EXPLAIN), 24, 116, 26, Font::R18, EXPLAIN, PAPER);
            yes.id = B_ABORT_YES, yes.label = tx(T_YES_ABORT), yes.style = Style::AbortYes;
            no.id = B_ABORT_NO, no.label = tx(T_CONTINUE), no.style = Style::No;
        } else {
            lines(tx(p == Page::Contact ? T_CONTACT : T_AT_TARGET), 24, 64, 34, Font::M25, INK2, PAPER);
            if (p == Page::Result) {
                char t[64];
                std::snprintf(t, sizeof(t), tx(T_TARGET_IS), shown(v.target_od * 1000, 0).c_str());
                int w = text_width(t, Font::M21) + 30;
                _lcd.fillRoundRect(24, 152, w, 43, 7, PILL_BG);
                _lcd.drawRoundRect(24, 152, w, 43, 7, PILL_EDGE);
                text(t, 39, 173, Font::M21, PILL_TEXT, PILL_BG, lgfx::middle_left);
            }
            yes.id = B_YES, yes.label = tx(T_YES), yes.style = Style::Yes, yes.enabled = asking;
            no.id = B_NO, no.label = tx(T_NO_GO_BACK), no.style = Style::No, no.enabled = asking;
        }
        add_button(yes);
        add_button(no);
    }

    // Step 5: the diameter now and the one wanted.
    void TouchUi::draw_diameters() {
        uint32_t question;
        bool     asking;
        double   initial[2];
        {
            Lock l(_mutex);
            question   = _question;
            asking     = _ask == Ask::Diameters;
            initial[0] = _initial[0];
            initial[1] = _initial[1];
        }
        if (asking && question != _field_question) {
            _field_question = question;
            _field[0]       = shown(initial[0] * 1000, 0);  // µm
            _field[1]       = shown(initial[1] * 1000, 0);
            _field_sel      = 0;
        }
        _lcd.fillRect(0, 0, 237, H, PANEL);
        _lcd.fillRect(237, 0, W - 237, H, WHITE);
        draw_job_header(5);
        text(tx(T_CURRENT_OD), 18, 30, Font::R18, LABEL, PANEL);
        text(tx(T_TARGET_OD), 18, 111, Font::R18, LABEL, PANEL);
        text(tx(T_UNIT_UM), 249, 22, Font::R16, MUTED, WHITE, lgfx::middle_left);  // in µm since 2026-12-03
        draw_keypad(249, 57);
        draw_fields();
        Button c;
        c.id      = B_CONFIRM;
        c.x       = 18;
        c.y       = 248;
        c.w       = 210;
        c.h       = 56;
        c.label   = tx(T_CONFIRM);
        c.style   = Style::Primary;
        c.enabled = asking;
        add_button(c);
    }

    // The way back to the origin, and the moments between two steps.
    void TouchUi::draw_back() {
        JobView v;
        {
            Lock l(_mutex);
            v = _view;
        }
        _lcd.fillScreen(PAPER);
        draw_job_header(0);
        text(v.step == JobView::Step::Back ? tx(T_BACK_TO_ORIGIN) : tx(T_PLEASE_WAIT), 240, 150, Font::M25, INK3, PAPER, lgfx::middle_center);
    }

    void TouchUi::draw_manual() {
        bool busy_now, going_back;
        {
            Lock l(_mutex);
            busy_now   = _busy;
            going_back = _view.step == JobView::Step::Back;  // Back to zero is under way
        }
        _lcd.fillScreen(PAPER);
        text(tx(going_back ? T_BACK_TO_ORIGIN : T_MANUAL_TITLE), 18, 16, Font::M21, INK, PAPER);
        // Kou's 3 x 3 pad: up, left, right, down, a "+" in the middle (left of centre since
        // 2026-12-01, to make room for Back to zero). The arrows rest while the blade goes back.
        const int cx = 190;
        Button    b;
        b.style = Style::Jog;
        b.w     = 72;
        b.h     = 62;
        b.id = B_JOG_UP, b.icon = I_UP, b.x = cx - 36, b.y = 56, b.enabled = busy_now && !going_back;
        add_button(b);
        b.id = B_JOG_LEFT, b.icon = I_LEFT, b.x = cx - 111, b.y = 123;
        add_button(b);
        b.id = B_JOG_RIGHT, b.icon = I_RIGHT, b.x = cx + 39, b.y = 123;
        add_button(b);
        b.id = B_JOG_DOWN, b.icon = I_DOWN, b.x = cx - 36, b.y = 190;
        add_button(b);
        text("+", cx, 154, Font::M25, PLUS_MARK, PAPER, lgfx::middle_center);
        // Back to zero: the origin of the last calibration (Y out first, then Z); Stop meanwhile
        Button z;
        z.id      = B_ZERO;
        z.x       = 326;
        z.y       = 123;
        z.w       = 136;
        z.h       = 62;
        z.label   = tx(going_back ? T_STOP : T_BACK_TO_ZERO);
        z.style   = going_back ? Style::AbortYes : Style::Primary;
        z.enabled = busy_now;
        add_button(z);
        Button m;
        m.style = Style::Secondary;
        m.h     = 40;
        m.y     = 268;
        m.id = B_MAIN_MENU, m.x = 18, m.w = 150, m.label = tx(T_MAIN_MENU);
        add_button(m);
        m.id = B_XTEST, m.x = 176, m.w = 140, m.label = tx(T_XTEST);
        add_button(m);
        m.id = B_TOUCH, m.x = 324, m.w = 138, m.label = tx(T_TOUCH);
        add_button(m);
    }

    // The X-motor test (Kou's sketch, 2026-12-01; from Manual Control): how long and how fast,
    // typed on the keypad, then counter-clockwise or clockwise. Stop while X turns; Back to the
    // main menu.
    void TouchUi::draw_xtest() {
        bool busy_now, turning;
        {
            Lock l(_mutex);
            busy_now = _busy;
            turning  = _xt_turning;
        }
        _lcd.fillRect(0, 0, 237, H, PANEL);
        _lcd.fillRect(237, 0, W - 237, H, WHITE);
        text(tx(T_XTEST), 18, 10, Font::M21, INK, PANEL);
        double lo, hi;
        field_limits(0, lo, hi);
        field_label(T_XT_DURATION, lo, hi, 43);
        field_limits(1, lo, hi);
        field_label(T_SPINDLE, lo, hi, 111);
        draw_fields();
        Button b;
        b.x = 18;
        b.w = 210;
        if (turning) {
            b.id = B_XT_STOP, b.y = 184, b.h = 86, b.label = tx(T_STOP), b.style = Style::AbortYes;
            add_button(b);
        } else {
            b.style   = Style::Primary;
            b.h       = 40;
            b.enabled = !busy_now && _owner.motion_allowed();
            b.id = B_XT_CCW, b.y = 184, b.label = tx(T_XT_CCW), b.icon = I_CCW;
            add_button(b);
            b.id = B_XT_CW, b.y = 230, b.label = tx(T_XT_CW), b.icon = I_CW;
            add_button(b);
        }
        Button back;
        back.id = B_XT_BACK, back.x = 18, back.y = 278, back.w = 210, back.h = 34, back.label = tx(T_BACK), back.style = Style::Secondary;
        add_button(back);
        draw_keypad(249, 57);
    }

    void TouchUi::draw_preference() {
        _lcd.fillRect(0, 0, 237, H, PANEL);
        _lcd.fillRect(237, 0, W - 237, H, WHITE);
        double lo, hi;
        field_limits(0, lo, hi);
        field_label(T_SPINDLE, lo, hi, 14);
        field_limits(1, lo, hi);
        field_label(T_GANTRY, lo, hi, 85);
        text(tx(T_LANGUAGE), 18, 156, Font::R18, PREF_LABEL, PANEL);
        draw_fields();
        Button b;
        b.id = B_LANGUAGE, b.x = 18, b.y = 180, b.w = 210, b.h = 42, b.label = tx(T_LANG_NAME), b.style = Style::Language;
        add_button(b);
        b.id = B_BEEP, b.y = 229, b.h = 37, b.label = "", b.style = Style::Toggle;
        add_button(b);
        b.id = B_MAIN_MENU, b.y = 274, b.h = 38, b.label = tx(T_MAIN_MENU), b.style = Style::Primary;
        add_button(b);
        draw_keypad(249, 57);
    }

    // A stop nobody planned, something that cannot be done, or (the menu's warning sign tapped)
    // why the machine is not calibrated.
    void TouchUi::draw_warning() {
        std::string why;
        bool        beeped, sign;
        {
            Lock l(_mutex);
            why    = _alert_text;
            beeped = _alert_beeped;
            sign   = _sign_open && !_alert;
        }
        int title = beeped ? T_STOPPED_TITLE : T_PROBLEM_TITLE;
        if (sign) {
            LiveStatus live = _owner.live();
            title           = T_NOT_CALIBRATED;
            if (!_owner.motion_allowed()) {
                why = tx(T_MOTION_OFF);
            } else if (live.valid && live.status.has_pin(STOP_PIN)) {
                why = tx(T_SIGN_ESTOP);
            } else if (why.empty()) {
                why = tx(T_NOT_CALIBRATED_WHY);  // else the stop or problem that lost the position
            }
        }
        _lcd.fillScreen(PAPER);
        draw_sign(24, 21, 73, PAPER);
        lines(tx(title), 116, 40, 30, Font::M25, INK, PAPER, 340, 2);
        lines(why, 24, 108, 23, Font::R18, INK, PAPER, 432, 5);
        Button a, b;
        a.id = B_MAIN_MENU, a.x = 24, a.y = 244, a.w = 209, a.h = 61, a.label = tx(T_MAIN_MENU), a.style = Style::No;
        b.id = B_RECALIBRATE, b.x = 248, b.y = 244, b.w = 208, b.h = 61, b.label = tx(T_RECALIBRATION), b.style = Style::Primary;
        b.enabled = _owner.motion_allowed();
        add_button(a);
        add_button(b);
    }

    // The moving parts of a page, about ten times a second.
    void TouchUi::animate(Page p) {
        TickType_t now = xTaskGetTickCount();
        if (_anim_next && int32_t(now - _anim_next) < 0) {
            return;
        }
        _anim_next   = now + pdMS_TO_TICKS(p == Page::Cutting ? 100 : 60);
        const uint32_t ms = now * portTICK_PERIOD_MS;
        switch (p) {
            case Page::Position:
            case Page::Length:
                animate_blade(p == Page::Length, ms);
                break;
            case Page::Cutting:
                update_cut(false);
                break;
            case Page::Calibration: {
                JobView v;
                {
                    Lock l(_mutex);
                    v = _view;
                }
                const bool done = v.step != JobView::Step::Calibrating || v.at_origin;
                // the bar: a quarter for each switch and one for the way back to the origin,
                // creeping on while one is under way
                int       axes  = done ? 3 : std::min(3, v.switches_found);
                double    creep = done ? 0 : 0.25 * (1 - std::exp(-double(ms % 60000) / 8000.0));
                double    frac  = done ? 1.0 : std::min(1.0, (axes + creep) / 4.0);
                const bool going_back = !done && axes >= 3;
                const int tx0 = 24 + text_width(tx(T_PROGRESS), Font::M18) + 16, tw = 456 - tx0;
                _lcd.fillRoundRect(tx0, 123, tw, 11, 5, CAL_TRACK);
                _lcd.fillRoundRect(tx0, 123, std::max(8, int(tw * frac)), 11, 5, CAL_FILL);
                const bool axes_changed = axes != _cal_axes_drawn;
                _cal_axes_drawn         = axes;
                for (int i = 0; i < 3; i++) {
                    int x = 24 + i * 147 + 68, y = 212;
                    if (i < axes) {
                        if (axes_changed) {
                            _lcd.fillRect(x - 14, y - 14, 29, 29, WHITE);
                            draw_icon(I_CHECK, x - 12, y - 12, 25, CHECK, WHITE);
                        }
                    } else if (i == axes && v.step == JobView::Step::Calibrating) {
                        float a = float((ms % 1000) * 360 / 1000);
                        _lcd.fillArc(x, y, 9, 11, 0, 360, SPIN_RING);
                        _lcd.fillArc(x, y, 9, 11, a, a + 90, SPIN_ARC);
                    } else if (axes_changed) {
                        _lcd.fillRect(x - 14, y - 14, 29, 29, WHITE);
                        _lcd.fillCircle(x, y, 3, PENDING);
                    }
                }
                char t[48];
                std::snprintf(t, sizeof(t), "%d%%", int(frac * 100 + 0.5));
                if (going_back) {
                    std::snprintf(t, sizeof(t), "%s  %d%%", tx(T_BACK_TO_ORIGIN), int(frac * 100 + 0.5));
                }
                _lcd.fillRect(0, 262, W, 24, PAPER);
                text(done ? tx(T_ALL_CALIBRATED) : t, 240, 274, Font::R18, SMALL_STAT, PAPER, lgfx::middle_center);
                break;
            }
            case Page::Back:
            case Page::Busy: {
                int   x = 240, y = 200;
                float a = float((ms % 1000) * 360 / 1000);
                _lcd.fillArc(x, y, 12, 15, 0, 360, SPIN_RING);
                _lcd.fillArc(x, y, 12, 15, a, a + 90, SPIN_ARC);
                break;
            }
            default:
                break;
        }
    }

    // A red band over the top while the stop switch is pressed.
    void TouchUi::update_estop_banner(bool force) {
        LiveStatus live    = _owner.live();
        bool       pressed = live.valid && live.status.has_pin(STOP_PIN);
        if (pressed == _estop_shown && !force) {
            return;
        }
        if (pressed) {
            _lcd.fillRect(0, 0, W, 40, ESTOP_RED);
            text(tx(T_ESTOP), 240, 20, Font::M21, WHITE, ESTOP_RED, lgfx::middle_center);
        } else if (_estop_shown) {
            _drawn_version = 0;  // the page again, without the band
        }
        _estop_shown = pressed;
    }

    // ------------------------------------------------------------------ the buzzer and stops

    // The buzzer, from the screen task only: warn() asks for beeps; this plays them a step at a
    // time (on BEEP_ON_MS, off BEEP_OFF_MS), so neither task waits for the sound. A click (BEEP
    // ON in the preferences) ends after CLICK_MS.
    void TouchUi::update_beeper() {
        int request;
        {
            Lock l(_mutex);
            request       = _beep_request;
            _beep_request = 0;
        }
        if (!_owner._beeper.defined()) {
            return;
        }
        TickType_t now = xTaskGetTickCount();
        if (_click_until && int32_t(now - _click_until) >= 0) {
            _click_until = 0;
            if (!_beep_on) {
                _owner._beeper.write(false);
            }
        }
        if (request > _beeps_left) {
            _beeps_left = request;  // a new warning: three beeps (again), never piling up
        }
        if (!_beep_on && _beeps_left == 0) {
            return;
        }
        if (int32_t(now - _beep_next) < 0) {
            return;
        }
        if (_beep_on) {
            _owner._beeper.write(false);
            _beep_on   = false;
            _beep_next = now + pdMS_TO_TICKS(BEEP_OFF_MS);
        } else {
            _owner._beeper.write(true);
            _beep_on = true;
            _beeps_left--;
            _beep_next = now + pdMS_TO_TICKS(BEEP_ON_MS);
        }
    }

    // A stop while nothing runs (a switch pressed by hand while Idle): the job task is not
    // watching, so the screen warns. The start-up alarm, an alarm already seen, and the job
    // task's own stops are left alone. While in alarm, the motors are released every 2 s
    // (FluidNC ignores it when idle_ms is 255).
    void TouchUi::watch_idle_stops() {
        LiveStatus live = _owner.live();
        if (!live.valid) {
            return;
        }
        bool alarm = live.status.state == "Alarm";
        if (alarm) {
            TickType_t now = xTaskGetTickCount();
            if (now - _last_release >= pdMS_TO_TICKS(2000)) {
                _last_release = now;
                _owner.release_motors();
            }
        }
        bool first   = !_watch_valid;
        bool was     = _watch_alarm;
        _watch_valid = true;
        _watch_alarm = alarm;
        if (!alarm) {
            if (was) {
                Lock l(_mutex);
                _stop_handled = false;  // that stop is over: the next one is new
            }
            return;
        }
        if (first || was) {
            return;
        }
        {
            Lock l(_mutex);
            bool quiet    = _running || _busy || _abort || _operator_stop || _stop_handled || !_boot_done;
            _stop_handled = true;
            _calibrated   = false;
            _version++;
            if (quiet) {
                return;  // the job task deals with it, or the operator made it
            }
        }
        warn("Stopped while nothing was running." + switch_note(live.status) + " Press Recalibration before going on.");
    }

    void TouchUi::answer(const std::string& text, bool quit) {
        {
            Lock l(_mutex);
            if (_ask == Ask::None) {
                return;  // nothing is waiting for an answer
            }
            _answer = text;
            _quit   = quit;
            _ask    = Ask::None;  // so a second touch cannot answer twice
            _version++;
        }
        xSemaphoreGive(_answer_ready);
    }

    // ------------------------------------------------------------------ buttons

    void TouchUi::on_button(int id) {
        Page p = _page;
        // A digit beyond what the box takes is refused (2026-12-03, see core/Entry.h).
        auto edit = [&](std::string& s, int key, const EntryRule& rule) {
            char k = key == B_KEY_DEL ? '<' : key == B_KEY_POINT ? '.' : char('0' + (key - B_KEY_0));
            s      = type_key(s, k, rule);
        };
        if ((id >= B_KEY_0 && id <= B_KEY_9) || id == B_KEY_POINT || id == B_KEY_DEL) {
            {
                Lock l(_mutex);
                _refusal.clear();  // typing again: the old reason goes
            }
            _field_error.clear();
            if (p == Page::Depth) {
                edit(_entry, id, entry_rule(0));
                draw_entry();
            } else if (p == Page::Diameters || p == Page::Preference || p == Page::XTest) {
                edit(_field[_field_sel], id, entry_rule(_field_sel));
                draw_fields();
            }
            return;
        }
        switch (id) {
            case B_RECALIBRATE: {
                {
                    Lock l(_mutex);
                    _alert     = false;
                    _sign_open = false;
                }
                send_command(Do::Calibrate);
                break;
            }
            case B_NEW_JOB:
                send_command(Do::Job);
                break;
            case B_MANUAL: {
                {
                    Lock l(_mutex);
                    _manual = true;
                }
                send_command(Do::Manual);
                break;
            }
            case B_PREFERENCE: {
                _field[0]  = shown(_tube_rpm);
                _field[1]  = shown(_cut_feed);
                _field_sel = 0;
                _field_error.clear();
                Lock l(_mutex);
                _pref = true;
                _version++;
                break;
            }
            case B_WARN: {
                Lock l(_mutex);
                _sign_open = true;  // why the machine is not calibrated
                _version++;
                break;
            }
            case B_NEXT: {
                Lock     l(_mutex);
                JogEvent e;
                e.kind = JogEvent::Kind::Next;
                _jogs.push_back(e);
                break;
            }
            case B_ABORT: {
                uint8_t b = RT_FEED_HOLD;  // the machine stands at once while the operator decides
                _owner.outbox().push(&b, 1);
                Lock l(_mutex);
                _abort_asked = true;
                _version++;
                break;
            }
            case B_ABORT_YES: {
                {
                    Lock l(_mutex);
                    _abort       = true;
                    _abort_asked = false;
                    _version++;
                }
                answer("", true);  // a question waiting: the job ends
                break;
            }
            case B_ABORT_NO: {
                {
                    Lock l(_mutex);
                    _abort_asked = false;
                    _version++;
                }
                LiveStatus live = _owner.live();
                if (live.valid && live.status.state == "Hold") {
                    uint8_t b = RT_CYCLE_START;  // carry on where it stood
                    _owner.outbox().push(&b, 1);
                }
                break;
            }
            case B_STOP: {
                // the calibration's own Stop: FluidNC ends homing and the position stays unknown
                {
                    Lock l(_mutex);
                    _operator_stop = true;
                }
                uint8_t b = RT_SOFT_RESET;
                _owner.outbox().push(&b, 1);
                break;
            }
            case B_CONFIRM:
                if (p == Page::Depth) {
                    if (!_entry.empty() && _entry != "0.") {
                        answer(_entry);
                    }
                } else if (p == Page::Diameters) {
                    answer(_field[0] + "/" + _field[1]);
                }
                break;
            case B_YES:
                answer("y");
                break;
            case B_NO:
                answer("n");
                break;
            case B_FIELD_0:
            case B_FIELD_1:
                _field_sel = id - B_FIELD_0;
                _field_error.clear();
                draw_fields();
                break;
            case B_MAIN_MENU:
                if (p == Page::Preference) {
                    const double x_max  = _owner.max_rate(X_AXIS);
                    double       yz_max = std::min(_owner.max_rate(Y_AXIS), _owner.max_rate(Z_AXIS));
                    double       rpm    = _field[0].empty() ? _tube_rpm : std::strtod(_field[0].c_str(), nullptr);
                    double       feed   = _field[1].empty() ? _cut_feed : std::strtod(_field[1].c_str(), nullptr);
                    char         t[96];
                    if (!(rpm >= 1) || (x_max > 0 && rpm > x_max)) {
                        std::snprintf(t, sizeof(t), tx(T_SPINDLE_RANGE), x_max);
                        _field_error = t;
                        _field_sel   = 0;
                        draw_fields();
                        break;
                    }
                    if (!(feed >= 1) || (yz_max > 0 && feed > yz_max)) {
                        std::snprintf(t, sizeof(t), tx(T_GANTRY_RANGE), yz_max);
                        _field_error = t;
                        _field_sel   = 1;
                        draw_fields();
                        break;
                    }
                    _tube_rpm = rpm;
                    _cut_feed = feed;
                    if (!machine_moving()) {
                        save_prefs();
                    }
                    Lock l(_mutex);
                    _pref = false;
                    _version++;
                } else if (p == Page::Manual) {
                    Lock     l(_mutex);
                    JogEvent e;
                    e.kind = JogEvent::Kind::Next;  // ends the manual page's moves
                    _jogs.push_back(e);
                    _manual = false;
                    _version++;
                } else {
                    Lock l(_mutex);
                    _alert     = false;
                    _sign_open = false;
                    _version++;
                }
                break;
            case B_LANGUAGE: {
                _lang = _lang ? 0 : 1;
                Lock l(_mutex);
                _version++;  // the page in the other language
                break;
            }
            case B_BEEP:
                _beep = !_beep;
                for (auto& b : _buttons) {
                    if (b.id == B_BEEP) {
                        draw_button(b);
                    }
                }
                break;
            case B_ZERO: {
                Lock     l(_mutex);
                JogEvent e;
                e.kind = JogEvent::Kind::Origin;  // the job task goes back, or stops if it is going back
                _jogs.push_back(e);
                break;
            }
            case B_XTEST:
            case B_TOUCH: {
                Lock     l(_mutex);
                JogEvent e;
                e.kind = JogEvent::Kind::Next;  // the manual page's moves end first
                _jogs.push_back(e);
                _manual = false;
                if (id == B_XTEST) {
                    _xtest     = true;
                    _field[0]  = _xt_value[0].empty() ? XTEST_SECONDS : _xt_value[0];
                    _field[1]  = _xt_value[1].empty() ? shown(_tube_rpm) : _xt_value[1];
                    _field_sel = 0;
                    _field_error.clear();
                    _xt_note.clear();
                } else {
                    _want_touch_calibration = true;
                }
                _version++;
                break;
            }
            case B_XT_CCW:
            case B_XT_CW: {
                double lo, hi;
                if (machine_moving()) {
                    _field_error = tx(T_XT_MOVING);
                    draw_fields();
                    break;
                }
                const double seconds = _field[0].empty() ? NAN : std::strtod(_field[0].c_str(), nullptr);
                const double rpm     = _field[1].empty() ? NAN : std::strtod(_field[1].c_str(), nullptr);
                char         t[96];
                field_limits(0, lo, hi);
                if (!(seconds >= lo && seconds <= hi)) {
                    std::snprintf(t, sizeof(t), tx(T_XT_RANGE_S), lo, hi);
                    _field_error = t;
                    _field_sel   = 0;
                    draw_fields();
                    break;
                }
                field_limits(1, lo, hi);
                if (!(rpm >= lo) || (hi > 0 && rpm > hi)) {
                    std::snprintf(t, sizeof(t), tx(T_SPINDLE_RANGE), hi);
                    _field_error = t;
                    _field_sel   = 1;
                    draw_fields();
                    break;
                }
                _xt_value[0] = _field[0];
                _xt_value[1] = _field[1];
                // clockwise is forward (+X) unless config.yaml says otherwise (x_forward_clockwise)
                const bool clockwise = id == B_XT_CW;
                send_command(Do::XTest, rpm, seconds, clockwise == _owner._x_forward_clockwise ? 1 : -1);
                break;
            }
            case B_XT_STOP:
            case B_XT_BACK: {
                uint8_t b = RT_JOG_CANCEL;  // ends a test turn or run at once (the position is kept)
                _owner.outbox().push(&b, 1);
                _xt_stop_check = xTaskGetTickCount() + pdMS_TO_TICKS(600);
                if (_xt_stop_check == 0) {
                    _xt_stop_check = 1;
                }
                if (id == B_XT_BACK) {
                    _xt_value[0] = _field[0];
                    _xt_value[1] = _field[1];
                    Lock l(_mutex);
                    _xtest = false;
                    _version++;
                } else {
                    say("X test: stop.");
                }
                break;
            }
            default:
                break;
        }
    }

}  // namespace lathe
