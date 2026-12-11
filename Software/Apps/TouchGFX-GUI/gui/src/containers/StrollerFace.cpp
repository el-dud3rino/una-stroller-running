#include <gui/containers/StrollerFace.hpp>

#include <gui/model/Model.hpp>
#include <SDK/GUI/Color.hpp>
#include <SDK/Utils/Utils.hpp>

#include <cmath>
#include <cstdio>

namespace
{
constexpr int16_t kLeftX     = 74;
constexpr int16_t kRightX    = 166;
constexpr int16_t kCaptionY  = 131;
constexpr int16_t kValueY    = 160;

/// "m:ss", rounded to the nearest second, or "---" with no pace.
void formatPace(char* out, size_t size, float pace)
{
    if (!(pace >= App::Display::kMinPace)) {
        std::snprintf(out, size, "---");
        return;
    }
    const auto hms = SDK::Utils::toHMS(static_cast<std::time_t>(pace + 0.5f));
    if (hms.h > 0) {
        std::snprintf(out, size, "---");   // Slower than an hour a km or mile: walking at best.
        return;
    }
    std::snprintf(out, size, "%u:%02u", static_cast<unsigned>(hms.m), static_cast<unsigned>(hms.s));
}
} // namespace

StrollerFace::StrollerFace()
{
    setPosition(0, 0, 240, 240);

    mSoloCaption.init(T_TMP_ITALIC_18_L, SDK::GUI::Color::YELLOW_DARK);
    mSoloCaption.setAnchor(120, 30);
    add(mSoloCaption);

    mSolo.init(T_TMP_SEMIBOLD_60_L, SDK::GUI::Color::WHITE);
    mSolo.setAnchor(120, 72);
    add(mSolo);

    mDividerTop.setPosition(30, 108, 180, 3);
    mDividerTop.setColor(SDK::GUI::Color::TEAL);
    add(mDividerTop);

    mColumns.setPosition(119, 118, 3, 60);
    mColumns.setColor(SDK::GUI::Color::TEAL);
    add(mColumns);

    mPaceCaption.init(T_TMP_ITALIC_18_L, SDK::GUI::Color::WHITE);
    mPace.init(T_TMP_SEMIBOLD_35_L, SDK::GUI::Color::WHITE);
    mHrCaption.init(T_TMP_ITALIC_18_L, SDK::GUI::Color::WHITE);
    mHr.init(T_TMP_SEMIBOLD_35_L, SDK::GUI::Color::WHITE);
    mPaceCaption.setAnchor(kLeftX, kCaptionY);
    mPace.setAnchor(kLeftX, kValueY);
    mHrCaption.setAnchor(kRightX, kCaptionY);
    mHr.setAnchor(kRightX, kValueY);
    mHrCaption.setText("HR");
    add(mPaceCaption);
    add(mPace);
    add(mHrCaption);
    add(mHr);

    mDividerBottom.setPosition(30, 186, 180, 3);
    mDividerBottom.setColor(SDK::GUI::Color::TEAL);
    add(mDividerBottom);

    mDistance.init(T_TMP_SEMIBOLD_25_L, SDK::GUI::Color::WHITE);
    mDistance.setAnchor(120, 208);
    add(mDistance);

    set(0.0f, 0.0f, 0.0f, 0.0f, -1.0f, false, true);
}

void StrollerFace::set(float soloPace, float pace, float grade, float hr, float distance,
                       bool isImperial, bool strollerOn)
{
    char text[24];

    std::snprintf(text, sizeof(text), "%s %s", strollerOn ? "SOLO" : "GAP",
                  isImperial ? "/mi" : "/km");
    mSoloCaption.setText(text);

    formatPace(text, sizeof(text), soloPace);
    mSolo.setText(text);

    // The grade, to the nearest percent, beside the caption of the pace it
    // was worked out for: "Pace", "Pace +4%", "Pace -2%".
    const int pct = static_cast<int>(std::lround(grade * 100.0f));
    if (pct == 0) {
        std::snprintf(text, sizeof(text), "Pace");
    } else {
        // The sign by hand: "%+d" is not in every small C library.
        std::snprintf(text, sizeof(text), "Pace %c%d%%", pct > 0 ? '+' : '-',
                      pct > 0 ? pct : -pct);
    }
    mPaceCaption.setText(text);

    formatPace(text, sizeof(text), pace);
    mPace.setText(text);

    if (hr >= 1.0f) {
        std::snprintf(text, sizeof(text), "%u", static_cast<unsigned>(hr + 0.5f));
    } else {
        std::snprintf(text, sizeof(text), "---");
    }
    mHr.setText(text);

    if (distance < App::Display::kMinDist) {
        std::snprintf(text, sizeof(text), "--- %s", isImperial ? "mi" : "km");
    } else {
        // snprintf("%f") may not be in the kernel's C library: format by hand.
        const unsigned hundredths = static_cast<unsigned>(distance * 100.0f + 0.5f);
        if (hundredths < 10000u) {
            std::snprintf(text, sizeof(text), "%u.%02u %s", hundredths / 100u, hundredths % 100u,
                          isImperial ? "mi" : "km");
        } else {
            const unsigned tenths = (hundredths + 5u) / 10u;
            std::snprintf(text, sizeof(text), "%u.%u %s", tenths / 10u, tenths % 10u,
                          isImperial ? "mi" : "km");
        }
    }
    mDistance.setText(text);
}
