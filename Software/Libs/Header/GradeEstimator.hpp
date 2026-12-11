/**
 ******************************************************************************
 * @file    GradeEstimator.hpp
 * @brief   The slope of the last stretch of a run, from altitude over distance.
 *
 * The watch's own GRADE sensor is used when it reports a valid grade. This is
 * the fallback, and what the simulator (which has no grade sensor) uses: the
 * barometric altitude against the distance run, fitted with a least-squares
 * line over the last kWindowM metres. A fit over a stretch rather than two
 * end points keeps the barometer's half-metre jitter from turning into a
 * swinging grade.
 *
 * Pure, no kernel: unit-tested on the PC (Tests/GradeEstimator_test.cpp).
 ******************************************************************************
 */

#ifndef GRADE_ESTIMATOR_HPP
#define GRADE_ESTIMATOR_HPP

#include <cstddef>

namespace Stroller {

class GradeEstimator
{
public:
    static constexpr float       kWindowM  = 50.0f;  ///< The stretch the slope is fitted over
    static constexpr float       kMinSpanM = 20.0f;  ///< Shortest stretch that gives a grade
    static constexpr float       kStepM    = 2.0f;   ///< A sample is kept every this many metres
    static constexpr float       kMaxGrade = 0.30f;  ///< Fits steeper than this are clamped
    static constexpr std::size_t kCapacity = 40;     ///< kWindowM / kStepM, and room to spare

    /// A new point: the run's total distance, m, and the altitude there, m.
    void add(float distanceM, float altitudeM);

    /// The grade (a fraction, + uphill) over the last kWindowM metres; 0
    /// until kMinSpanM metres have been run.
    float grade() const { return mGrade; }
    bool  isValid() const { return mValid; }

    void reset();

private:
    struct Sample {
        float d;
        float a;
    };

    Sample      mSamples[kCapacity] {};
    std::size_t mHead  = 0;   ///< Where the next sample goes
    std::size_t mCount = 0;
    float       mGrade = 0.0f;
    bool        mValid = false;

    void fit();
};

} // namespace Stroller

#endif // GRADE_ESTIMATOR_HPP
