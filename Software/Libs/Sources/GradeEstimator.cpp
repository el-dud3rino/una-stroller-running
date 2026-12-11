#include "GradeEstimator.hpp"

namespace Stroller {

void GradeEstimator::reset()
{
    mHead  = 0;
    mCount = 0;
    mGrade = 0.0f;
    mValid = false;
}

void GradeEstimator::add(float distanceM, float altitudeM)
{
    if (!(distanceM == distanceM) || !(altitudeM == altitudeM)) {
        return;   // NaN
    }

    if (mCount > 0) {
        const Sample& last = mSamples[(mHead + kCapacity - 1) % kCapacity];
        if (distanceM < last.d) {
            reset();   // A new run, or distance went back: start again.
        } else if (distanceM - last.d < kStepM) {
            return;    // Standing, or not far enough for a new point yet.
        }
    }

    mSamples[mHead] = Sample{distanceM, altitudeM};
    mHead = (mHead + 1) % kCapacity;
    if (mCount < kCapacity) {
        ++mCount;
    }
    fit();
}

void GradeEstimator::fit()
{
    const Sample& newest = mSamples[(mHead + kCapacity - 1) % kCapacity];

    // The samples within kWindowM of the newest, newest first. Distances are
    // taken relative to the newest so the sums stay small.
    float n = 0, sx = 0, sy = 0, sxx = 0, sxy = 0;
    float span = 0.0f;
    for (std::size_t i = 0; i < mCount; ++i) {
        const Sample& s = mSamples[(mHead + kCapacity - 1 - i) % kCapacity];
        const float   x = s.d - newest.d;   // <= 0
        if (-x > kWindowM) {
            break;
        }
        const float y = s.a - newest.a;
        n += 1; sx += x; sy += y; sxx += x * x; sxy += x * y;
        span = -x;
    }

    const float den = n * sxx - sx * sx;
    if (n < 3 || span < kMinSpanM || den <= 0) {
        mGrade = 0.0f;
        mValid = false;
        return;
    }

    float g = (n * sxy - sx * sy) / den;
    if (g > kMaxGrade)  g = kMaxGrade;
    if (g < -kMaxGrade) g = -kMaxGrade;
    mGrade = g;
    mValid = true;
}

} // namespace Stroller
