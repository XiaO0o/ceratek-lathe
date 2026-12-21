// Ceratek lathe screen: what may be typed into a box on the keypad (2026-12-03).
//
// Each box takes at most as many whole digits as its largest value has, and only as many
// decimals as it needs (none in µm). So nothing typed can run out of its box, or be shown as
// "1e+08". Whether a value lies inside its range is still checked where it is used: the job's
// refusals (Steps 3 and 5), the Preference page and the X test.
#pragma once

#include <cstddef>
#include <string>

namespace lathe {

    struct EntryRule {
        double lo;        // the least value the box takes
        double hi;        // the largest
        int    decimals;  // digits after the point; 0: whole numbers only
    };

    // The digits before the point of the box's largest value (1 to 9).
    int whole_digits(const EntryRule& rule);

    // The text after one key: '0'-'9', '.', or '<' (DEL). A key the box does not take (a digit
    // too many, a second point, a point in a whole-number box) leaves the text as it was.
    std::string type_key(const std::string& text, char key, const EntryRule& rule);

    // A value as a box shows it: at most `decimals` decimals, no trailing zeros, never in
    // exponent form. Empty for NaN or infinity, or when it needs more than `max_chars` characters.
    std::string entry_text(double value, int decimals, size_t max_chars = 9);

    // A box in µm, read as mm ("12" -> 0.012). NaN unless it is digits with at most one point.
    double um_to_mm(const std::string& text);

}  // namespace lathe
