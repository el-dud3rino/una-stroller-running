#include <gui/containers/StrollerFace.hpp>

#include <gui/model/Model.hpp>
#include <SDK/GUI/Color.hpp>
#include <SDK/Utils/Utils.hpp>

#include <cmath>
#include <cstdio>

namespace
{
// The arc: 0 degrees is 12 o'clock, clockwise. It runs from about 7 o'clock
// round the top to about 5 o'clock, open at the bottom for the text.
constexpr float   kArcFrom   = 220.0f;
constexpr float   kArcSpan   = 280.0f;
constexpr float   kArcRadius = 101.0f;
constexpr int16_t kArcWidth  = 5;
constexpr float   kDotRadius = 4.5f;
constexpr int16_t kDotBox    = 12;

// The pill: a capsule round "KM 3".
constexpr int16_t kPillY      = 56;
constexpr int16_t kPillHeight = 20;
constexpr int16_t kPillPad    = 6;

constexpr int16_t kSoloY        = 96;
constexpr int16_t kSoloCaptionY = 133;
constexpr int16_t kPaceY        = 157;
constexpr int16_t kDistanceY    = 182;
constexpr int16_t kHrY          = 203;
constexpr int16_t kPaceGap      = 6;   ///< Between "5:45" and "w/ stroller"
constexpr int16_t kGradeGap     = 9;   ///< Between "151 bpm" and "+6%"

constexpr float kPi = 3.14159265f;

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

/// "x.xx", or "xxx.x" from 100 on. snprintf("%f") may not be in the
/// kernel's C library: by hand.
int formatDistance(char* out, size_t size, float distance)
{
    if (distance < App::Display::kMinDist) {
        return std::snprintf(out, size, "0.00");
    }
    const unsigned hundredths = static_cast<unsigned>(distance * 100.0f + 0.5f);
    if (hundredths < 10000u) {
        return std::snprintf(out, size, "%u.%02u", hundredths / 100u, hundredths % 100u);
    }
    const unsigned tenths = (hundredths + 5u) / 10u;
    return std::snprintf(out, size, "%u.%u", tenths / 10u, tenths % 10u);
}

void setupArc(touchgfx::Circle& c, touchgfx::PainterABGR2222& p, touchgfx::colortype color)
{
    c.setPosition(0, 0, 240, 240);
    c.setCenter(120, 120);
    c.setRadius(kArcRadius);
    c.setLineWidth(kArcWidth);
    c.setCapPrecision(10);   // round ends
    p.setColor(color);
    c.setPainter(p);
}

void setupDisc(touchgfx::Circle& c, touchgfx::PainterABGR2222& p, int16_t cx, int16_t cy, float r)
{
    const int16_t box = static_cast<int16_t>(2.0f * r + 2.0f);
    c.setPosition(static_cast<int16_t>(cx - box / 2), static_cast<int16_t>(cy - box / 2), box, box);
    c.setCenter(box / 2.0f, box / 2.0f);
    c.setRadius(r);
    c.setLineWidth(0);   // filled
    c.setPainter(p);
}
} // namespace

StrollerFace::StrollerFace()
{
    setPosition(0, 0, 240, 240);

    setupArc(mTrack, mTrackPainter, SDK::GUI::Color::BLUE_DARK);
    mTrack.setArc(kArcFrom, kArcFrom + kArcSpan);
    add(mTrack);

    setupArc(mFill, mFillPainter, SDK::GUI::Color::SKY);
    add(mFill);

    mDotPainter.setColor(SDK::GUI::Color::WHITE);
    setupDisc(mDot, mDotPainter, 120, 12, kDotRadius);
    add(mDot);

    mPillPainter.setColor(SDK::GUI::Color::BLUE_DARK);
    mPillMiddle.setColor(SDK::GUI::Color::BLUE_DARK);
    add(mPillMiddle);
    add(mPillLeft);
    add(mPillRight);
    mPill.init(T_TMP_MEDIUM_18_L, SDK::GUI::Color::SKY);
    mPill.setAnchor(120, kPillY);
    add(mPill);

    mSolo.init(T_TMP_SEMIBOLD_60_L, SDK::GUI::Color::WHITE);
    mSolo.setAnchor(120, kSoloY);
    add(mSolo);

    mSoloCaption.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::GRAY);
    mSoloCaption.setAnchor(120, kSoloCaptionY);
    add(mSoloCaption);

    mPace.init(T_TMP_SEMIBOLD_25_L, SDK::GUI::Color::GRAY);
    mPaceCaption.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::GRAY);
    add(mPace);
    add(mPaceCaption);

    mDistanceTime.init(T_TMP_SEMIBOLD_20_L, SDK::GUI::Color::SKY);
    mDistanceTime.setAnchor(120, kDistanceY);
    add(mDistanceTime);

    mHr.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::WHITE);
    mGrade.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::WHITE);
    add(mHr);
    add(mGrade);

    set(0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0, false, true);
}

void StrollerFace::setProgress(float fraction)
{
    if (!(fraction > 0.0f)) {
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    const float end = kArcFrom + kArcSpan * fraction;

    mFill.invalidate();
    mFill.setVisible(fraction > 0.004f);
    mFill.updateArc(kArcFrom, end);
    mFill.invalidate();

    const float a  = end * kPi / 180.0f;
    const auto  cx = static_cast<int16_t>(std::lround(120.0f + kArcRadius * std::sin(a)));
    const auto  cy = static_cast<int16_t>(std::lround(120.0f - kArcRadius * std::cos(a)));
    mDot.invalidate();
    mDot.setXY(static_cast<int16_t>(cx - kDotBox / 2), static_cast<int16_t>(cy - kDotBox / 2));
    mDot.invalidate();
}

void StrollerFace::set(float soloPace, float pace, float grade, float hr, float distance,
                       std::time_t time, bool isImperial, bool strollerOn)
{
    char text[24];
    const char* unit = isImperial ? "mi" : "km";
    const float dist = distance > 0.0f ? distance : 0.0f;

    // The arc and the pill: how far through the current km or mile.
    const float whole = std::floor(dist);
    setProgress(dist - whole);

    std::snprintf(text, sizeof(text), "%s %u", isImperial ? "MI" : "KM",
                  static_cast<unsigned>(whole) + 1u);
    mPill.setText(text);
    const int16_t pillW   = static_cast<int16_t>(mPill.getWidth() + 2 * kPillPad);
    const int16_t pillX   = static_cast<int16_t>(120 - pillW / 2);
    const int16_t pillTop = static_cast<int16_t>(kPillY - kPillHeight / 2);
    mPillMiddle.invalidate();
    mPillMiddle.setPosition(pillX, pillTop, pillW, kPillHeight);
    mPillMiddle.invalidate();
    mPillLeft.invalidate();
    mPillRight.invalidate();
    setupDisc(mPillLeft, mPillPainter, pillX, kPillY, kPillHeight / 2.0f);
    setupDisc(mPillRight, mPillPainter, static_cast<int16_t>(pillX + pillW), kPillY,
              kPillHeight / 2.0f);
    mPillLeft.invalidate();
    mPillRight.invalidate();

    formatPace(text, sizeof(text), soloPace);
    mSolo.setText(text);
    mSoloCaption.setText(strollerOn ? "solo" : "hill adj.");

    // "5:45 w/ stroller", centred as one line. Short: "12:45" is wide.
    formatPace(text, sizeof(text), pace);
    mPace.setText(text);
    mPaceCaption.setText(strollerOn ? "w/ stroller" : "actual");
    const int16_t w1   = mPace.getWidth();
    const int16_t w2   = mPaceCaption.getWidth();
    const int16_t left = static_cast<int16_t>(120 - (w1 + kPaceGap + w2) / 2);
    mPace.setAnchor(static_cast<int16_t>(left + w1 / 2), kPaceY);
    // A smaller font sits a little low beside a larger one: nudge it level.
    mPaceCaption.setAnchor(static_cast<int16_t>(left + w1 + kPaceGap + w2 / 2), kPaceY + 1);

    // "2.49 km  14:30"
    int n = formatDistance(text, sizeof(text), dist);
    const auto hms = SDK::Utils::toHMS(time > 0 ? time : 0);
    if (n > 0 && static_cast<size_t>(n) < sizeof(text)) {
        if (hms.h > 0) {
            std::snprintf(text + n, sizeof(text) - n, " %s  %u:%02u:%02u", unit,
                          static_cast<unsigned>(hms.h), static_cast<unsigned>(hms.m),
                          static_cast<unsigned>(hms.s));
        } else {
            std::snprintf(text + n, sizeof(text) - n, " %s  %u:%02u", unit,
                          static_cast<unsigned>(hms.m), static_cast<unsigned>(hms.s));
        }
    }
    mDistanceTime.setText(text);

    // "151 bpm  flat", "163 bpm  +6%": the grade orange uphill, green
    // downhill, centred with the heart rate as one line.
    if (hr >= 1.0f) {
        std::snprintf(text, sizeof(text), "%u bpm", static_cast<unsigned>(hr + 0.5f));
    } else {
        std::snprintf(text, sizeof(text), "--- bpm");
    }
    mHr.setText(text);

    const int pct = static_cast<int>(std::lround(grade * 100.0f));
    if (pct == 0) {
        std::snprintf(text, sizeof(text), "flat");
        mGrade.setColor(SDK::GUI::Color::WHITE);
    } else {
        // The sign by hand: "%+d" is not in every small C library.
        std::snprintf(text, sizeof(text), "%c%d%%", pct > 0 ? '+' : '-', pct > 0 ? pct : -pct);
        mGrade.setColor(pct > 0 ? SDK::GUI::Color::YELLOW_DARK : SDK::GUI::Color::GREEN);
    }
    mGrade.setText(text);

    const int16_t hw    = mHr.getWidth();
    const int16_t gw    = mGrade.getWidth();
    const int16_t start = static_cast<int16_t>(120 - (hw + kGradeGap + gw) / 2);
    mHr.setAnchor(static_cast<int16_t>(start + hw / 2), kHrY);
    mGrade.setAnchor(static_cast<int16_t>(start + hw + kGradeGap + gw / 2), kHrY);
}
