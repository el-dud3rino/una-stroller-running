#ifndef STROLLER_FACE_HPP
#define STROLLER_FACE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>
#include <touchgfx/widgets/canvas/Circle.hpp>
#include <touchgfx/widgets/canvas/PainterABGR2222.hpp>

#include <gui/containers/WorkoutLabel.hpp>

#include <ctime>

/**
 * The run's first face, made for pushing a stroller:
 *
 *      ╭───┬──●──╮          the effort gauge: how much harder you are
 *       +12% effort         working than your pace shows (orange), or
 *          5:30             easier (green); the tick is zero
 *          solo             the pace you would run on your own, on the flat,
 *       5:45 actual         for the same effort: big, to train by
 *     2.49 km  14:30        the pace you are running; distance and time
 *     151 bpm  +6%          heart rate and the grade (orange up, green down)
 *
 * The effort is actual pace / solo pace - 1, so it is the stroller and the
 * hill together. With the stroller off in the settings, "solo" reads
 * "hill adj." and the effort is the hill's alone. Values are display-ready:
 * paces in s/km or s/mi, distance in km or mi (the view converts).
 */
class StrollerFace : public touchgfx::Container
{
public:
    StrollerFace();

    /// @p soloPace and @p pace: s per km or mi; under App::Display::kMinPace
    /// shows "---". @p grade: a fraction, + uphill. @p time: the run's, s.
    void set(float soloPace, float pace, float grade, float hr, float distance,
             std::time_t time, bool isImperial, bool strollerOn);

private:
    /// The gauge at @p effort (0.12 = 12 % harder); NaN hides the fill.
    void setGauge(float effort);

    touchgfx::Circle          mTrack;
    touchgfx::Circle          mFill;
    touchgfx::Circle          mZero;    ///< Tick at 0 %
    touchgfx::Circle          mNeedle;  ///< Marker at the value
    touchgfx::PainterABGR2222 mTrackPainter, mFillPainter, mZeroPainter, mNeedlePainter;

    WorkoutLabel<8>  mEffort;
    WorkoutLabel<8>  mEffortCaption;
    WorkoutLabel<8>  mSolo;
    WorkoutLabel<12> mSoloCaption;
    WorkoutLabel<8>  mPace;
    WorkoutLabel<16> mPaceCaption;
    WorkoutLabel<24> mDistanceTime;
    WorkoutLabel<12> mHr;
    WorkoutLabel<8>  mGrade;   ///< Orange uphill, green downhill, white flat
};

#endif // STROLLER_FACE_HPP
