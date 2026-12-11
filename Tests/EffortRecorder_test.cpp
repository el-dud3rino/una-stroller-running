#include <gtest/gtest.h>

#include <memory>
#include <string>

#include "EffortRecorder.hpp"
#include "KernelTestDoubles.hpp"

using SDK::TestSupport::KernelFixture;
using Stroller::EffortRecorder;

namespace {

// The watch's default zones: 50/60/70/80/90 % of a 190 max.
constexpr uint8_t kZones[EffortRecorder::kZoneThresholds] = { 95, 114, 133, 152, 171, 190 };

EffortRecorder::Sample sample(float speed, float hr, float grade = 0.0f, float temp = 25.0f)
{
    EffortRecorder::Sample s;
    s.speed = speed;
    s.hr = hr;
    s.hrValid = true;
    s.grade = grade;
    s.tempC = temp;
    s.tempValid = true;
    return s;
}

void run(EffortRecorder& r, uint32_t seconds, const EffortRecorder::Sample& s)
{
    for (uint32_t i = 0; i < seconds; ++i) {
        r.tick(s);
    }
}

std::string readFile(KernelFixture& fx, const char* path)
{
    std::unique_ptr<SDK::Interface::IFile> f = fx.kernel.fs.file(path);
    if (!f || !f->open()) {
        return {};
    }
    std::string out(f->size(), '\0');
    std::size_t got = 0;
    f->read(out.data(), out.size(), got);
    out.resize(got);
    f->close();
    return out;
}

std::size_t lines(const std::string& s)
{
    std::size_t n = 0;
    for (char c : s) n += (c == '\n');
    return n;
}

} // namespace

TEST(EffortRecorder, NoStretchInTheFirstEightMinutes)
{
    EffortRecorder r;
    r.start(kZones);
    run(r, EffortRecorder::kWarmupSec + 60, sample(2.8f, 150.0f));
    EXPECT_EQ(r.stretchCount(), 0u);
}

TEST(EffortRecorder, SteadyRunningGivesAStretchEveryThirtySeconds)
{
    EffortRecorder r;
    r.start(kZones);
    run(r, 20 * 60, sample(2.8f, 150.0f, 0.02f));
    // The first starts at 8:00, so ends its HR window at 9:30; then every 30 s to 20:00.
    EXPECT_EQ(r.stretchCount(), 22u);
    const auto& s = r.stretch(0);
    EXPECT_EQ(s.startSec, EffortRecorder::kWarmupSec);
    EXPECT_EQ(s.speedCms, 280);
    EXPECT_EQ(s.gradeBp, 200);
    EXPECT_EQ(s.hrDeci, 1500);
    EXPECT_EQ(s.tempDeci, 250);
}

TEST(EffortRecorder, HeartRateIsTakenThirtySecondsLate)
{
    EffortRecorder r;
    r.start(kZones);
    // HR jumps at 10:00; the stretch starting 8:30 (pace 8:30-9:30, HR 9:00-10:00) misses it,
    // the one starting 9:00 (HR 9:30-10:30) sees half of it.
    run(r, 600, sample(2.8f, 140.0f));
    run(r, 60, sample(2.8f, 160.0f));
    ASSERT_GE(r.stretchCount(), 3u);
    EXPECT_EQ(r.stretch(1).startSec, 510);
    EXPECT_EQ(r.stretch(1).hrDeci, 1400);
    EXPECT_EQ(r.stretch(2).startSec, 540);
    EXPECT_EQ(r.stretch(2).hrDeci, 1500);
}

TEST(EffortRecorder, UnsteadyPaceWalkingAndSteepHillsAreSkipped)
{
    EffortRecorder r;
    r.start(kZones);
    for (int i = 0; i < 20 * 60; ++i) {
        r.tick(sample(i % 2 ? 2.4f : 3.2f, 150.0f));   // +/- 14 %
    }
    EXPECT_EQ(r.stretchCount(), 0u);

    r.start(kZones);
    run(r, 20 * 60, sample(1.2f, 120.0f));             // walking
    EXPECT_EQ(r.stretchCount(), 0u);

    r.start(kZones);
    run(r, 20 * 60, sample(2.5f, 160.0f, 0.10f));      // 10 % climb
    EXPECT_EQ(r.stretchCount(), 0u);
}

TEST(EffortRecorder, MissingHeartRateSkipsTheStretch)
{
    EffortRecorder r;
    r.start(kZones);
    EffortRecorder::Sample s = sample(2.8f, 150.0f);
    s.hrValid = false;
    run(r, 20 * 60, s);
    EXPECT_EQ(r.stretchCount(), 0u);
    EXPECT_EQ(r.effort(), EffortRecorder::Effort::Unknown);
}

TEST(EffortRecorder, APauseDropsTheStretchInProgress)
{
    EffortRecorder r;
    r.start(kZones);
    run(r, 600, sample(2.8f, 150.0f));
    const std::size_t before = r.stretchCount();
    r.pause();
    run(r, 89, sample(2.8f, 150.0f));     // not yet a full 90 s after the pause
    EXPECT_EQ(r.stretchCount(), before);
    run(r, 31, sample(2.8f, 150.0f));
    EXPECT_GT(r.stretchCount(), before);
}

TEST(EffortRecorder, MissingTemperatureIsMarked)
{
    EffortRecorder r;
    r.start(kZones);
    EffortRecorder::Sample s = sample(2.8f, 150.0f);
    s.tempValid = false;
    run(r, 15 * 60, s);
    ASSERT_GT(r.stretchCount(), 0u);
    EXPECT_EQ(r.stretch(0).tempDeci, EffortRecorder::kNoTemp);
    float t = 0.0f;
    EXPECT_FALSE(r.meanTemp(t));
}

TEST(EffortRecorder, EffortFollowsTimeInZoneFourAndUp)
{
    EffortRecorder r;
    r.start(kZones);
    run(r, 1800, sample(2.7f, 145.0f));   // zone 3
    EXPECT_EQ(r.effort(), EffortRecorder::Effort::Normal);
    EXPECT_EQ(r.zoneSeconds(3), 1800u);

    r.start(kZones);
    run(r, 600, sample(2.7f, 145.0f));
    run(r, 1200, sample(3.1f, 165.0f));   // zone 4 for two thirds of it
    EXPECT_EQ(r.effort(), EffortRecorder::Effort::High);
    EXPECT_EQ(r.zoneSeconds(4), 1200u);
}

TEST(EffortRecorder, SaveAppendsRunsAndStretchesWithHeaders)
{
    KernelFixture fx;
    EffortRecorder r;
    EffortRecorder::RunInfo info;
    info.startUtc   = 1700000000;
    info.strollerOn = true;
    info.pushedKg   = 31.5f;
    info.surface    = 1;
    info.runnerKg   = 80.0f;
    info.activeSec  = 1200;
    info.distanceM  = 3360.0f;

    r.start(kZones);
    run(r, 1200, sample(2.8f, 150.0f, -0.015f, 31.2f));
    ASSERT_TRUE(r.save(fx.kernel, "Calibration/runs.csv", "Calibration/stretches.csv", info));

    info.startUtc   = 1700100000;
    info.strollerOn = false;
    ASSERT_TRUE(r.save(fx.kernel, "Calibration/runs.csv", "Calibration/stretches.csv", info));

    const std::string runs = readFile(fx, "Calibration/runs.csv");
    EXPECT_EQ(lines(runs), 3u);
    EXPECT_EQ(runs.rfind("run_utc,stroller,", 0), 0u);
    EXPECT_NE(runs.find("\n1700000000,1,31.5,1,80.0,1200,3360.0,normal,1200,0,0,0,1200,0,0,31.2,"),
              std::string::npos) << runs;
    EXPECT_NE(runs.find("\n1700100000,0,"), std::string::npos);

    const std::string st = readFile(fx, "Calibration/stretches.csv");
    EXPECT_EQ(lines(st), 1u + 2u * r.stretchCount());
    EXPECT_NE(st.find("\n1700000000,480,2.80,-1.50,150.0,31.2\n"), std::string::npos) << st;
}
