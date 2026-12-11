#ifndef STROLLER_FACE_HPP
#define STROLLER_FACE_HPP

#include <touchgfx/containers/Container.hpp>
#include <touchgfx/widgets/Box.hpp>

#include <gui/containers/WorkoutLabel.hpp>

/**
 * The run's first face, made for pushing a stroller:
 *
 *        SOLO /mi
 *         8:53           the pace you would run on your own, on the flat,
 *   ─────────────────    for the same effort: big, to train by
 *    Pace +4%  │  HR
 *     9:30     │  152    the pace you are running, the grade it is on,
 *   ─────────────────    and heart rate
 *       3.42 mi          distance
 *
 * With the stroller off in the settings the top reads GAP: the same, for
 * the hill alone. Values are display-ready: paces in s/km or s/mi, distance
 * in km or mi (the view converts).
 */
class StrollerFace : public touchgfx::Container
{
public:
    StrollerFace();

    /// @p soloPace and @p pace: s per km or mi; under App::Display::kMinPace
    /// shows "---". @p grade: a fraction, + uphill.
    void set(float soloPace, float pace, float grade, float hr, float distance,
             bool isImperial, bool strollerOn);

private:
    WorkoutLabel<16> mSoloCaption;
    WorkoutLabel<8>  mSolo;
    touchgfx::Box    mDividerTop;
    touchgfx::Box    mColumns;
    WorkoutLabel<16> mPaceCaption;
    WorkoutLabel<8>  mPace;
    WorkoutLabel<8>  mHrCaption;
    WorkoutLabel<8>  mHr;
    touchgfx::Box    mDividerBottom;
    WorkoutLabel<16> mDistance;
};

#endif // STROLLER_FACE_HPP
