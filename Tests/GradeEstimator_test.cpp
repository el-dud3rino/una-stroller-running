#include <gtest/gtest.h>

#include "GradeEstimator.hpp"

using Stroller::GradeEstimator;

namespace {

/// Run @p metres from @p d0 at altitude a0 + grade * x, a sample a metre,
/// with a +/- @p jitter m saw-tooth on the altitude like a barometer's.
void run(GradeEstimator& g, float d0, float a0, float metres, float grade, float jitter = 0.0f)
{
    for (int i = 0; i <= static_cast<int>(metres); ++i) {
        const float noise = (i % 3 == 0) ? jitter : (i % 3 == 1 ? -jitter : 0.0f);
        g.add(d0 + i, a0 + grade * i + noise);
    }
}

} // namespace

TEST(GradeEstimator, NoGradeUntilTwentyMetres)
{
    GradeEstimator g;
    run(g, 0.0f, 100.0f, 15.0f, 0.05f);
    EXPECT_FALSE(g.isValid());
    EXPECT_FLOAT_EQ(g.grade(), 0.0f);

    run(g, 16.0f, 100.0f + 0.05f * 16.0f, 10.0f, 0.05f);
    EXPECT_TRUE(g.isValid());
    EXPECT_NEAR(g.grade(), 0.05f, 1e-3f);
}

TEST(GradeEstimator, FollowsASteadyDescent)
{
    GradeEstimator g;
    run(g, 0.0f, 50.0f, 80.0f, -0.08f);
    EXPECT_NEAR(g.grade(), -0.08f, 1e-3f);
}

TEST(GradeEstimator, BarometerJitterOnTheFlatStaysNearZero)
{
    GradeEstimator g;
    run(g, 0.0f, 10.0f, 200.0f, 0.0f, 0.4f);
    EXPECT_NEAR(g.grade(), 0.0f, 0.01f);
}

TEST(GradeEstimator, ForgetsAClimbFiftyMetresAfterIt)
{
    GradeEstimator g;
    run(g, 0.0f, 0.0f, 100.0f, 0.06f);
    EXPECT_NEAR(g.grade(), 0.06f, 1e-3f);

    run(g, 101.0f, 6.0f, 60.0f, 0.0f);
    EXPECT_NEAR(g.grade(), 0.0f, 1e-3f);
}

TEST(GradeEstimator, StandingStillAddsNothing)
{
    GradeEstimator g;
    run(g, 0.0f, 0.0f, 40.0f, 0.05f);
    const float before = g.grade();
    // Stopped at a crossing while the barometer drifts up 3 m.
    for (int i = 0; i < 60; ++i) {
        g.add(40.0f, 2.0f + i * 0.05f);
    }
    EXPECT_FLOAT_EQ(g.grade(), before);
}

TEST(GradeEstimator, ClampsImplausibleSlopes)
{
    GradeEstimator g;
    run(g, 0.0f, 0.0f, 40.0f, 0.9f);
    EXPECT_FLOAT_EQ(g.grade(), GradeEstimator::kMaxGrade);
}

TEST(GradeEstimator, StartsAgainWhenDistanceGoesBack)
{
    GradeEstimator g;
    run(g, 0.0f, 0.0f, 60.0f, 0.05f);
    EXPECT_TRUE(g.isValid());
    g.add(0.0f, 0.0f);   // A new run.
    EXPECT_FALSE(g.isValid());
}
