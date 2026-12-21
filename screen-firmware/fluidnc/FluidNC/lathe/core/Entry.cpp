// See Entry.h.
#include "Entry.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace lathe {

    int whole_digits(const EntryRule& rule) {
        if (!(rule.hi < 1e9)) {
            return 9;  // also NaN
        }
        long long top = static_cast<long long>(std::floor(rule.hi > 1 ? rule.hi : 1));
        int       n   = 1;
        while (top >= 10) {
            top /= 10;
            n++;
        }
        return n;
    }

    std::string type_key(const std::string& text, char key, const EntryRule& rule) {
        if (key == '<') {
            return text.empty() ? text : text.substr(0, text.size() - 1);
        }
        const size_t point = text.find('.');
        if (key == '.') {
            if (rule.decimals <= 0 || point != std::string::npos) {
                return text;
            }
            return text.empty() ? "0." : text + ".";
        }
        if (key < '0' || key > '9') {
            return text;
        }
        if (point != std::string::npos) {
            return int(text.size() - point - 1) < rule.decimals ? text + key : text;
        }
        if (text == "0") {
            return std::string(1, key);  // no leading zero
        }
        return int(text.size()) < whole_digits(rule) ? text + key : text;
    }

    std::string entry_text(double value, int decimals, size_t max_chars) {
        if (std::isnan(value) || std::isinf(value)) {
            return "";
        }
        char t[64];
        std::snprintf(t, sizeof(t), "%.*f", decimals > 0 ? decimals : 0, value);
        std::string s = t;
        if (s.find('.') != std::string::npos) {
            while (s.back() == '0') {
                s.pop_back();
            }
            if (s.back() == '.') {
                s.pop_back();
            }
        }
        if (s == "-0") {
            s = "0";
        }
        return s.size() <= max_chars ? s : "";
    }

    double um_to_mm(const std::string& text) {
        const double nan    = std::numeric_limits<double>::quiet_NaN();
        int          digits = 0, points = 0;
        for (char c : text) {
            if (c >= '0' && c <= '9') {
                digits++;
            } else if (c == '.') {
                points++;
            } else {
                return nan;
            }
        }
        if (digits == 0 || points > 1) {
            return nan;
        }
        return std::strtod(text.c_str(), nullptr) / 1000.0;
    }

}  // namespace lathe
