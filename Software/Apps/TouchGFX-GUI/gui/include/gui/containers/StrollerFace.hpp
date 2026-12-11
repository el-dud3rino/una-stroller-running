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
 *        ╭──── ●            the arc fills through the current km or mile
 *       (  KM 3  )
 *         5:30              the pace you would run on your own, on the flat,
 *         solo              for the same effort: big, to train by
 *    5:45 w/ stroller       the pace you are running
 *    2.49 km  14:30         distance and time
 *    151 bpm  flat          heart rate and the grade the solo pace is for
 *                           (orange uphill, green downhill)
 *
 * With the stroller off in the settings, "solo" reads "hill adj.": the
 * same, for the hill alone. Values are display-ready: paces in s/km or s/mi,
 * distance in km or mi (the view converts).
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
    void setProgress(float fraction);

    touchgfx::Circle          mTrack;
    touchgfx::Circle          mFill;
    touchgfx::Circle          mDot;
    touchgfx::PainterABGR2222 mTrackPainter, mFillPainter, mDotPainter, mPillPainter;

    touchgfx::Circle mPillLeft, mPillRight;
    touchgfx::Box    mPillMiddle;
    WorkoutLabel<8>  mPill;

    WorkoutLabel<8>  mSolo;
    WorkoutLabel<12> mSoloCaption;
    WorkoutLabel<8>  mPace;
    WorkoutLabel<16> mPaceCaption;
    WorkoutLabel<24> mDistanceTime;
    WorkoutLabel<12> mHr;
    WorkoutLabel<8>  mGrade;   ///< Orange uphill, green downhill, white flat
};

#endif // STROLLER_FACE_HPP
