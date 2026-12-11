#include <gui/containers/StrollerFace.hpp>

#include <gui/model/Model.hpp>
#include <SDK/GUI/Color.hpp>
#include <SDK/Utils/Utils.hpp>

#include <cmath>
#include <cstdio>

namespace
{
// The effort gauge: a short arc over the top, 0 degrees at 12 o'clock,
// clockwise, from 10 o'clock to 2 o'clock. It reads -20 % to +60 %: hills
// and a stroller make running harder far more often than easier.
constexpr float   kGaugeFrom   = 300.0f;
constexpr float   kGaugeSpan   = 120.0f;
constexpr float   kGaugeMin    = -0.20f;
constexpr float   kGaugeMax    = 0.60f;
constexpr float   kGaugeRadius = 106.0f;
constexpr int16_t kGaugeWidth  = 8;
constexpr float   kZeroRadius  = 2.5f;
constexpr float   kNeedleRadius = 6.0f;
/// Within this the effort reads as level: no fill, white.
constexpr float   kLevel       = 0.015f;

constexpr int16_t kEffortY      = 50;
constexpr int16_t kSoloY        = 98;
constexpr int16_t kSoloCaptionY = 135;
constexpr int16_t kPaceY        = 158;
constexpr int16_t kDistanceY    = 182;
constexpr int16_t kHrY          = 203;
constexpr int16_t kPaceGap      = 6;   ///< Between "5:45" and "actual"
constexpr int16_t kEffortGap    = 6;   ///< Between "+12%" and "effort"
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
    c.setRadius(kGaugeRadius);
    c.setLineWidth(kGaugeWidth);
    c.setCapPrecision(10);   // round ends
    p.setColor(color);
    c.setPainter(p);
}

void setupDisc(touchgfx::Circle& c, touchgfx::PainterABGR2222& p, float r)
{
    const int16_t box = static_cast<int16_t>(2.0f * r + 2.0f);
    c.setPosition(0, 0, box, box);
    c.setCenter(box / 2.0f, box / 2.0f);
    c.setRadius(r);
    c.setLineWidth(0);   // filled
    c.setPainter(p);
}

/// Centre @p c, a disc from setupDisc(), on the gauge at @p angle degrees.
void placeOnGauge(touchgfx::Circle& c, float angle)
{
    const float   a  = angle * kPi / 180.0f;
    const auto    cx = static_cast<int16_t>(std::lround(120.0f + kGaugeRadius * std::sin(a)));
    const auto    cy = static_cast<int16_t>(std::lround(120.0f - kGaugeRadius * std::cos(a)));
    c.invalidate();
    c.setXY(static_cast<int16_t>(cx - c.getWidth() / 2), static_cast<int16_t>(cy - c.getHeight() / 2));
    c.invalidate();
}

float gaugeAngle(float effort)
{
    if (effort < kGaugeMin) effort = kGaugeMin;
    if (effort > kGaugeMax) effort = kGaugeMax;
    return kGaugeFrom + kGaugeSpan * (effort - kGaugeMin) / (kGaugeMax - kGaugeMin);
}

/// Orange harder, green easier, white level.
touchgfx::colortype effortColor(float effort)
{
    if (effort > kLevel)  return SDK::GUI::Color::YELLOW_DARK;
    if (effort < -kLevel) return SDK::GUI::Color::GREEN;
    return SDK::GUI::Color::WHITE;
}
} // namespace

StrollerFace::StrollerFace()
{
    setPosition(0, 0, 240, 240);

    setupArc(mTrack, mTrackPainter, SDK::GUI::Color::GRAY_DARK);
    mTrack.setArc(kGaugeFrom, kGaugeFrom + kGaugeSpan);
    add(mTrack);

    setupArc(mFill, mFillPainter, SDK::GUI::Color::YELLOW_DARK);
    add(mFill);

    mZeroPainter.setColor(SDK::GUI::Color::WHITE);
    setupDisc(mZero, mZeroPainter, kZeroRadius);
    placeOnGauge(mZero, gaugeAngle(0.0f));
    add(mZero);

    mNeedlePainter.setColor(SDK::GUI::Color::WHITE);
    setupDisc(mNeedle, mNeedlePainter, kNeedleRadius);
    add(mNeedle);

    mEffort.init(T_TMP_SEMIBOLD_25_L, SDK::GUI::Color::WHITE);
    mEffortCaption.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::GRAY);
    mEffortCaption.setText("effort");
    add(mEffort);
    add(mEffortCaption);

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

    mDistanceTime.init(T_TMP_SEMIBOLD_20_L, SDK::GUI::Color::WHITE);
    mDistanceTime.setAnchor(120, kDistanceY);
    add(mDistanceTime);

    mHr.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::WHITE);
    mGrade.init(T_TMP_REGULAR_18_L, SDK::GUI::Color::WHITE);
    add(mHr);
    add(mGrade);

    set(0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0, false, true);
}

void StrollerFace::setGauge(float effort)
{
    const bool  known = std::isfinite(effort);
    const bool  show  = known && std::fabs(effort) > kLevel;
    const float zero  = gaugeAngle(0.0f);
    const float at    = known ? gaugeAngle(effort) : zero;

    mFill.invalidate();
    mFill.setVisible(show);
    if (show) {
        mFillPainter.setColor(effortColor(effort));
        mFill.updateArc(at < zero ? at : zero, at < zero ? zero : at);
    }
    mFill.invalidate();

    mNeedle.setVisible(known);
    placeOnGauge(mNeedle, at);
}

void StrollerFace::set(float soloPace, float pace, float grade, float hr, float distance,
                       std::time_t time, bool isImperial, bool strollerOn)
{
    char text[24];
    const char* unit = isImperial ? "mi" : "km";
    const float dist = distance > 0.0f ? distance : 0.0f;

    // The effort: how much faster than your actual pace your effort is worth.
    const bool  paces  = soloPace >= App::Display::kMinPace && pace >= App::Display::kMinPace;
    const float effort = paces ? pace / soloPace - 1.0f : NAN;
    setGauge(effort);
    if (paces) {
        const int pct = static_cast<int>(std::lround(effort * 100.0f));
        // The sign by hand: "%+d" is not in every small C library.
        if (pct == 0) {
            std::snprintf(text, sizeof(text), "0%%");
        } else {
            std::snprintf(text, sizeof(text), "%c%d%%", pct > 0 ? '+' : '-', pct > 0 ? pct : -pct);
        }
        mEffort.setColor(effortColor(effort));
    } else {
        std::snprintf(text, sizeof(text), "--%%");
        mEffort.setColor(SDK::GUI::Color::GRAY);
    }
    mEffort.setText(text);
    {
        const int16_t w1   = mEffort.getWidth();
        const int16_t w2   = mEffortCaption.getWidth();
        const int16_t left = static_cast<int16_t>(120 - (w1 + kEffortGap + w2) / 2);
        mEffort.setAnchor(static_cast<int16_t>(left + w1 / 2), kEffortY);
        mEffortCaption.setAnchor(static_cast<int16_t>(left + w1 + kEffortGap + w2 / 2), kEffortY + 1);
    }

    formatPace(text, sizeof(text), soloPace);
    mSolo.setText(text);
    mSoloCaption.setText(strollerOn ? "solo" : "hill adj.");

    // "5:45 actual", centred as one line.
    formatPace(text, sizeof(text), pace);
    mPace.setText(text);
    mPaceCaption.setText("actual");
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
