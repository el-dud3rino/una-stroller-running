#ifndef EFFORT_RECORDER_HPP
#define EFFORT_RECORDER_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <ctime>

#include "SDK/Kernel/Kernel.hpp"

namespace Stroller {

/**
 * Version 2, phase 1: records what personal calibration will learn from.
 *
 * Fed once per active second of a run. It keeps:
 * - steady stretches: 60 s of running at a steady pace (speed spread under
 *   6 %, on grades within +/- 8 %), after the first 8 minutes, with the heart
 *   rate of the 60 s ending 30 s later, since HR lags a change of pace;
 * - the run's time in each heart-rate zone, from the watch's zones, and from
 *   it the run's effort: High when at least half its time with a heart rate
 *   is in zone 4 or above (a run club, a race, a tempo run), else Normal.
 *   Hard efforts read higher for the same pace, so the two are calibrated
 *   apart.
 *
 * Nothing is applied yet: save() appends the run to two CSV files for phase 2
 * to fit, and for anyone to look at.
 */
class EffortRecorder
{
public:
    static constexpr std::size_t kZoneThresholds = 6;     ///< Zone 1-5 floors, then max HR
    static constexpr uint32_t    kWarmupSec      = 480;   ///< Stretches start after this
    static constexpr uint32_t    kWindowSec      = 60;
    static constexpr uint32_t    kHrLagSec       = 30;
    static constexpr uint32_t    kStepSec        = 30;    ///< A stretch may start every 30 s
    static constexpr float       kMinSpeed       = 1.5f;  ///< m/s, 17:53 /mi: slower is walking
    static constexpr float       kMaxSpread      = 0.06f; ///< Speed SD / mean within a stretch
    static constexpr float       kMaxGrade       = 0.08f; ///< |grade| of a stretch
    static constexpr float       kMinHrShare     = 0.8f;  ///< Seconds with a trusted HR, per window
    static constexpr float       kHighEffortShare = 0.5f; ///< Time in zone 4+ for a High run
    static constexpr uint32_t    kMinHrSec       = 300;   ///< Below this the effort is Unknown
    static constexpr std::size_t kMaxStretches   = 480;   ///< 4 hours at one per 30 s
    static constexpr int16_t     kNoTemp         = INT16_MIN;
    /// Files larger than this are left as they are: phase 2 will compact them.
    static constexpr std::size_t kMaxFileBytes   = 2u * 1024u * 1024u;

    enum class Effort : uint8_t { Unknown, Normal, High };

    /// One active second.
    struct Sample {
        float speed     = 0.0f;   ///< m/s
        float grade     = 0.0f;   ///< fraction, 0.05 = 5 %
        float hr        = 0.0f;   ///< bpm
        bool  hrValid   = false;  ///< Fresh and trusted
        float tempC     = 0.0f;   ///< Ambient, deg C
        bool  tempValid = false;
    };

    /// A steady stretch, packed: up to kMaxStretches are held until the end.
    struct Stretch {
        uint16_t startSec;  ///< Active seconds into the run
        uint16_t speedCms;  ///< cm/s
        int16_t  gradeBp;   ///< 0.01 %
        uint16_t hrDeci;    ///< 0.1 bpm
        int16_t  tempDeci;  ///< 0.1 deg C, kNoTemp without a reading
    };

    /// What the run was, for the runs file.
    struct RunInfo {
        std::time_t startUtc   = 0;
        bool        strollerOn = false;
        float       pushedKg   = 0.0f;
        uint8_t     surface    = 0;
        float       runnerKg   = 0.0f;
        uint32_t    activeSec  = 0;
        float       distanceM  = 0.0f;
        uint32_t    appVersion = 0;
    };

    /// A new run, with the watch's HR zones (floors of zones 1-5, max HR).
    void start(const uint8_t (&thresholds)[kZoneThresholds]);

    /// One active second.
    void tick(const Sample& s);

    /// A pause: the stretch in progress is dropped, as the effort before it.
    void pause();

    Effort   effort() const;
    uint32_t hrSeconds() const { return mHrSec; }
    uint32_t zoneSeconds(std::size_t zone) const { return zone < mZoneSec.size() ? mZoneSec[zone] : 0; }
    std::size_t stretchCount() const { return mStretchCount; }
    const Stretch& stretch(std::size_t i) const { return mStretches[i]; }
    /// Mean ambient over the run, deg C; false without readings.
    bool meanTemp(float& tempC) const;

    /// Append the run to @p runsPath and its stretches to @p stretchesPath,
    /// writing each file's header when it is new.
    bool save(SDK::Kernel& kernel, const char* runsPath, const char* stretchesPath,
              const RunInfo& run) const;

    static const char* effortName(Effort e);

private:
    static constexpr std::size_t kRing = kWindowSec + kHrLagSec;

    std::array<Sample, kRing>  mRing{};
    std::size_t                mRingCount = 0;   ///< Since the start or the last pause
    std::size_t                mRingHead  = 0;   ///< Where the next sample goes
    uint32_t                   mActiveSec = 0;   ///< Active seconds since the start

    std::array<uint8_t, kZoneThresholds> mThresholds{};
    std::array<uint32_t, kZoneThresholds> mZoneSec{};  ///< Below zone 1, then zones 1-5
    uint32_t                   mHrSec = 0;

    double                     mTempSum = 0.0;
    uint32_t                   mTempCount = 0;

    std::array<Stretch, kMaxStretches> mStretches{};
    std::size_t                mStretchCount = 0;

    /// The sample @p back seconds ago (0 = latest).
    const Sample& ago(std::size_t back) const;
    void tryStretch();
};

} // namespace Stroller

#endif
