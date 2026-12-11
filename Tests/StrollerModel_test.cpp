#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "StrollerModel.hpp"
#include "StrollerSetup.hpp"

using namespace Stroller;

namespace {

constexpr float kLb = Stroller::Setup::kKgPerLb;

/// Parent Pace's worked example (parentpace.app/how-it-works): a 153 lb
/// runner pushing a 32.3 lb stroller and a 33 lb child.
Load example()
{
    Load l;
    l.runnerKg = 153.0f * kLb;
    l.pushedKg = (32.3f + 33.0f) * kLb;
    l.surface  = Surface::Road;
    return l;
}

/// Parent Pace's fit to the treadmill studies: the stroller's share of the
/// cost, on top of the hill's.
float parentPaceStroller(float grade, const Load& l)
{
    const float up = grade > 0.0f ? grade : 0.0f;
    return 1.0f + 0.07f + 3.5f * (l.pushedKg / l.runnerKg) * up;
}

} // namespace

TEST(HillFactor, MatchesStravaTableAtItsPoints)
{
    EXPECT_FLOAT_EQ(hillFactor(0.0f), 1.0f);
    EXPECT_NEAR(hillFactor(0.10f), 1.459f, 1e-4f);
    EXPECT_NEAR(hillFactor(-0.10f), 0.876f, 1e-4f);
    EXPECT_NEAR(hillFactor(0.20f), 2.297f, 1e-4f);
}

TEST(HillFactor, InterpolatesBetweenPoints)
{
    EXPECT_NEAR(hillFactor(0.05f), 1.1815f, 1e-4f);
    EXPECT_NEAR(hillFactor(-0.05f), 0.9045f, 1e-4f);
}

TEST(HillFactor, ClampsBeyondFortyFivePercentAndTreatsNanAsFlat)
{
    EXPECT_NEAR(hillFactor(0.80f), 4.286f, 1e-4f);
    EXPECT_NEAR(hillFactor(-0.80f), 2.096f, 1e-4f);
    EXPECT_FLOAT_EQ(hillFactor(std::numeric_limits<float>::quiet_NaN()), 1.0f);
}

TEST(EffortFactor, NoStrollerIsPlainGradeAdjustedPace)
{
    Load solo;
    solo.runnerKg = 70.0f;
    solo.pushedKg = 0.0f;
    EXPECT_FLOAT_EQ(effortFactor(0.0f, solo), 1.0f);
    EXPECT_FLOAT_EQ(effortFactor(0.06f, solo), hillFactor(0.06f));
    EXPECT_FLOAT_EQ(effortFactor(-0.06f, solo), hillFactor(-0.06f));
}

TEST(EffortFactor, StrollerShareMatchesTheStudiesFitFromFlatToTenPercent)
{
    const Load l = example();
    for (float grade : {0.0f, 0.02f, 0.05f, 0.08f, 0.10f}) {
        const float ours = effortFactor(grade, l) / hillFactor(grade);
        EXPECT_NEAR(ours, parentPaceStroller(grade, l), 0.02f) << "grade " << grade;
    }
}

TEST(EffortFactor, FlatExampleMatchesPublishedPace)
{
    // 9:30 /mi on the flat with the stroller is about 8:53 on your own.
    const float secPerMile = 570.0f / effortFactor(0.0f, example());
    EXPECT_NEAR(secPerMile, 533.0f, 3.0f);
}

TEST(EffortFactor, HeavierLoadsAndRougherSurfacesCostMore)
{
    Load l = example();
    const float base = effortFactor(0.03f, l);

    Load heavier = l;
    heavier.pushedKg += 10.0f;
    EXPECT_GT(effortFactor(0.03f, heavier), base);

    Load gravel = l;
    gravel.surface = Surface::Gravel;
    Load trail = l;
    trail.surface = Surface::Trail;
    EXPECT_GT(effortFactor(0.03f, gravel), base);
    EXPECT_GT(effortFactor(0.03f, trail), effortFactor(0.03f, gravel));
}

TEST(EffortFactor, HeavierRunnerFeelsTheSameStrollerLess)
{
    Load light = example();
    Load heavy = example();
    heavy.runnerKg += 20.0f;
    EXPECT_LT(effortFactor(0.05f, heavy), effortFactor(0.05f, light));
}

TEST(EffortFactor, DownhillNeverPaysBackMoreThanRunningSolo)
{
    // Holding the stroller back costs a little; it never helps.
    const Load l = example();
    for (float grade : {-0.02f, -0.05f, -0.10f, -0.20f}) {
        EXPECT_GE(effortFactor(grade, l), hillFactor(grade) * 1.05f) << "grade " << grade;
    }
}

TEST(EffortFactor, UnknownRunnerWeightUsesTheDefault)
{
    Load unknown = example();
    unknown.runnerKg = 0.0f;
    Load dflt = example();
    dflt.runnerKg = kDefaultRunnerKg;
    EXPECT_FLOAT_EQ(effortFactor(0.04f, unknown), effortFactor(0.04f, dflt));
}

TEST(SoloPace, IsFasterThanActualPaceWithAStroller)
{
    const float speed = 1609.344f / 570.0f;   // 9:30 /mi
    const float pace  = soloPace(speed, 0.0f, example());
    EXPECT_GT(pace, 0.0f);
    EXPECT_LT(pace, 1.0f / speed);
}

TEST(SoloPace, IsZeroWhenStandingStill)
{
    EXPECT_FLOAT_EQ(soloPace(0.0f, 0.0f, example()), 0.0f);
    EXPECT_FLOAT_EQ(soloPace(0.4f, 0.0f, example()), 0.0f);
    EXPECT_FLOAT_EQ(soloPace(std::numeric_limits<float>::quiet_NaN(), 0.0f, example()), 0.0f);
}

TEST(StrollerSetup, PushedWeightFollowsTheUnitAndTheSwitch)
{
    Stroller::Setup s;
    s.inPounds = true;
    s.stroller = 30;
    s.child    = 20;
    s.extra    = 5;
    EXPECT_NEAR(s.pushedKg(), 55.0f * kLb, 1e-4f);

    s.inPounds = false;
    EXPECT_FLOAT_EQ(s.pushedKg(), 55.0f);

    s.enabled = false;
    EXPECT_FLOAT_EQ(s.pushedKg(), 0.0f);
}

TEST(StrollerSetup, SetWeightClampsToItsMaximum)
{
    Stroller::Setup s;
    setWeight(s, Weight::Child, 400);
    EXPECT_EQ(s.child, Stroller::Setup::kMaxWeight);
    setWeight(s, Weight::Extra, 400);
    EXPECT_EQ(s.extra, Stroller::Setup::kMaxExtra);
    setWeight(s, Weight::Stroller, 31);
    EXPECT_EQ(weightOf(s, Weight::Stroller), 31);
}
