#include "StrollerModel.hpp"

#include <cstddef>

namespace Stroller {

namespace {

/// Strava's 2017 grade-adjusted pace curve, as tabulated in specialsauce
/// (github.com/aaron-schroeder/specialsauce, MIT, Copyright (c) 2022 Aaron
/// Schroeder): grade in percent, and the factor solo flat speed / hill speed.
/// Between two points the factor is interpolated linearly.
struct HillPoint {
    float gradePct;
    float factor;
};

constexpr HillPoint kHill[] = {
    {-45.0f, 2.096f}, {-30.0f, 1.495f}, {-25.0f, 1.273f}, {-20.0f, 1.081f},
    {-15.0f, 0.941f}, {-10.0f, 0.876f}, { -8.0f, 0.876f}, { -6.0f, 0.891f},
    { -4.0f, 0.918f}, { -2.0f, 0.960f}, {  0.0f, 1.000f}, {  2.0f, 1.055f},
    {  4.0f, 1.135f}, {  6.0f, 1.228f}, {  8.0f, 1.337f}, { 10.0f, 1.459f},
    { 15.0f, 1.846f}, { 20.0f, 2.297f}, { 25.0f, 2.727f}, { 30.0f, 3.158f},
    { 45.0f, 4.286f},
};
constexpr std::size_t kHillCount = sizeof(kHill) / sizeof(kHill[0]);

float clampGrade(float grade)
{
    // NaN compares false both ways and lands on the flat.
    if (grade > kMaxGrade)  return kMaxGrade;
    if (grade < -kMaxGrade) return -kMaxGrade;
    if (!(grade == grade))  return 0.0f;
    return grade;
}

} // namespace

float hillFactor(float grade)
{
    const float pct = clampGrade(grade) * 100.0f;
    for (std::size_t i = 1; i < kHillCount; ++i) {
        if (pct <= kHill[i].gradePct) {
            const HillPoint& a = kHill[i - 1];
            const HillPoint& b = kHill[i];
            const float t = (pct - a.gradePct) / (b.gradePct - a.gradePct);
            return a.factor + t * (b.factor - a.factor);
        }
    }
    return kHill[kHillCount - 1].factor;
}

float rollingCoefficient(Surface surface)
{
    // Pneumatic jogging-stroller tyres: about 0.01 on asphalt, two to four
    // times that on gravel and grass.
    switch (surface) {
    case Surface::Gravel: return 0.020f;
    case Surface::Trail:  return 0.035f;
    case Surface::Road:
    default:              return 0.010f;
    }
}

float effortFactor(float grade, const Load& load, const Params& params)
{
    const float g    = clampGrade(grade);
    const float hill = hillFactor(g);

    if (!(load.pushedKg > 0.0f)) {
        return hill;   // No stroller: plain grade-adjusted pace.
    }

    const float runnerKg = load.runnerKg >= kMinRunnerKg ? load.runnerKg : kDefaultRunnerKg;

    // Force along the path to keep the stroller moving, per kg pushed and
    // per unit g: rolling resistance plus the slope. Negative: it runs away
    // downhill and has to be held back.
    const float net = rollingCoefficient(load.surface) + g;
    const float perJ = load.pushedKg * kGravity / (params.flatCost * runnerKg);
    const float push = net >= 0.0f ? perJ * net / params.efficiency
                                   : perJ * -net * params.brakeCost;

    return hill * (1.0f + params.gait) + push;
}

float soloPace(float speed, float grade, const Load& load, float minSpeed, const Params& params)
{
    if (!(speed > minSpeed)) {
        return 0.0f;
    }
    return 1.0f / (speed * effortFactor(grade, load, params));
}

} // namespace Stroller
