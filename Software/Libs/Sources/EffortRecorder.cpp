#include "EffortRecorder.hpp"

#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

namespace Stroller {

namespace {

template <typename T>
T clampRound(float v, float lo, float hi)
{
    if (!(v >= lo)) v = lo;   // NaN goes to lo too
    if (v > hi)     v = hi;
    return static_cast<T>(std::lround(v));
}

/// "-12.3" from tenths, without printf's %f (not in the watch's libc).
void tenths(char* out, std::size_t size, int32_t v)
{
    const char* sign = v < 0 ? "-" : "";
    const uint32_t a = static_cast<uint32_t>(v < 0 ? -v : v);
    std::snprintf(out, size, "%s%" PRIu32 ".%" PRIu32, sign, a / 10u, a % 10u);
}

/// "1.23" from hundredths.
void hundredths(char* out, std::size_t size, int32_t v)
{
    const char* sign = v < 0 ? "-" : "";
    const uint32_t a = static_cast<uint32_t>(v < 0 ? -v : v);
    std::snprintf(out, size, "%s%" PRIu32 ".%02" PRIu32, sign, a / 100u, a % 100u);
}

class Appender
{
public:
    Appender(SDK::Kernel& kernel, const char* path, const char* header)
    {
        file_ = kernel.fs.file(path);
        if (!file_ || !file_->open(true, false)) {
            file_.reset();
            return;
        }
        const std::size_t size = file_->size();
        if (size > EffortRecorder::kMaxFileBytes || !file_->seek(size)) {
            file_->close();
            file_.reset();
            return;
        }
        if (size == 0) {
            line(header);
        }
    }

    ~Appender()
    {
        if (file_) {
            file_->close();
        }
    }

    bool ok() const { return file_ != nullptr && ok_; }

    void line(const char* text)
    {
        if (!file_) return;
        const std::size_t n = std::strlen(text);
        std::size_t w = 0;
        ok_ = file_->write(text, n, w) && w == n && ok_;
        ok_ = file_->write("\n", 1, w) && w == 1 && ok_;
    }

private:
    std::unique_ptr<SDK::Interface::IFile> file_;
    bool ok_ = true;
};

bool ensureDir(SDK::Kernel& kernel, const char* path)
{
    const char* slash = std::strrchr(path, '/');
    if (slash == nullptr) {
        return true;
    }
    char dir[SDK::Interface::IFileSystem::skMaxPathLen]{};
    std::snprintf(dir, sizeof(dir), "%.*s", static_cast<int>(slash - path), path);
    return kernel.fs.exist(dir) || kernel.fs.mkdir(dir);
}

} // namespace

void EffortRecorder::start(const uint8_t (&thresholds)[kZoneThresholds])
{
    for (std::size_t i = 0; i < kZoneThresholds; ++i) {
        mThresholds[i] = thresholds[i];
    }
    mRingCount = 0;
    mRingHead  = 0;
    mActiveSec = 0;
    mZoneSec.fill(0);
    mHrSec     = 0;
    mTempSum   = 0.0;
    mTempCount = 0;
    mStretchCount = 0;
}

void EffortRecorder::pause()
{
    mRingCount = 0;
    mRingHead  = 0;
}

const EffortRecorder::Sample& EffortRecorder::ago(std::size_t back) const
{
    return mRing[(mRingHead + kRing - 1 - back) % kRing];
}

void EffortRecorder::tick(const Sample& s)
{
    mRing[mRingHead] = s;
    mRingHead = (mRingHead + 1) % kRing;
    if (mRingCount < kRing) {
        ++mRingCount;
    }
    ++mActiveSec;

    if (s.hrValid) {
        ++mHrSec;
        // Zone 0 is below zone 1's floor; zone 5 runs from its floor to max.
        std::size_t zone = 0;
        for (std::size_t i = 0; i < kZoneThresholds - 1; ++i) {
            if (mThresholds[i] > 0 && s.hr >= mThresholds[i]) {
                zone = i + 1;
            }
        }
        ++mZoneSec[zone];
    }
    if (s.tempValid) {
        mTempSum += s.tempC;
        ++mTempCount;
    }

    if (mRingCount == kRing && mActiveSec % kStepSec == 0) {
        tryStretch();
    }
}

void EffortRecorder::tryStretch()
{
    if (mStretchCount >= kMaxStretches) {
        return;
    }
    // The ring holds the last kRing seconds: the pace window is the oldest
    // 60 of them, the HR window the latest 60, 30 s behind it.
    const uint32_t startSec = mActiveSec - static_cast<uint32_t>(kRing);
    if (startSec < kWarmupSec) {
        return;
    }

    double sum = 0.0, sumSq = 0.0, grade = 0.0, temp = 0.0;
    uint32_t tempN = 0;
    for (std::size_t back = kHrLagSec; back < kRing; ++back) {
        const Sample& p = ago(back);
        if (!(p.speed >= kMinSpeed)) {
            return;
        }
        sum   += p.speed;
        sumSq += static_cast<double>(p.speed) * p.speed;
        grade += p.grade;
        if (p.tempValid) {
            temp += p.tempC;
            ++tempN;
        }
    }
    const double n    = static_cast<double>(kWindowSec);
    const double mean = sum / n;
    const double var  = sumSq / n - mean * mean;
    const double sd   = var > 0.0 ? std::sqrt(var) : 0.0;
    if (sd / mean > kMaxSpread) {
        return;
    }
    grade /= n;
    if (std::fabs(grade) > kMaxGrade) {
        return;
    }

    double hr = 0.0;
    uint32_t hrN = 0;
    for (std::size_t back = 0; back < kWindowSec; ++back) {
        const Sample& p = ago(back);
        if (p.hrValid) {
            hr += p.hr;
            ++hrN;
        }
    }
    if (hrN < static_cast<uint32_t>(kMinHrShare * kWindowSec)) {
        return;
    }
    hr /= hrN;

    Stretch& st = mStretches[mStretchCount++];
    st.startSec = clampRound<uint16_t>(static_cast<float>(startSec), 0.0f, 65535.0f);
    st.speedCms = clampRound<uint16_t>(static_cast<float>(mean * 100.0), 0.0f, 65535.0f);
    st.gradeBp  = clampRound<int16_t>(static_cast<float>(grade * 10000.0), -32767.0f, 32767.0f);
    st.hrDeci   = clampRound<uint16_t>(static_cast<float>(hr * 10.0), 0.0f, 65535.0f);
    st.tempDeci = tempN * 2 >= kWindowSec
        ? clampRound<int16_t>(static_cast<float>(temp / tempN * 10.0), -999.0f, 999.0f)
        : kNoTemp;
}

EffortRecorder::Effort EffortRecorder::effort() const
{
    if (mHrSec < kMinHrSec || mThresholds[3] == 0) {
        return Effort::Unknown;
    }
    const uint32_t hard = mZoneSec[4] + mZoneSec[5];
    return static_cast<float>(hard) >= kHighEffortShare * static_cast<float>(mHrSec)
        ? Effort::High : Effort::Normal;
}

bool EffortRecorder::meanTemp(float& tempC) const
{
    if (mTempCount == 0) {
        return false;
    }
    tempC = static_cast<float>(mTempSum / mTempCount);
    return true;
}

const char* EffortRecorder::effortName(Effort e)
{
    switch (e) {
    case Effort::Normal: return "normal";
    case Effort::High:   return "high";
    case Effort::Unknown:
    default:             return "unknown";
    }
}

bool EffortRecorder::save(SDK::Kernel& kernel, const char* runsPath, const char* stretchesPath,
                          const RunInfo& run) const
{
    if (!ensureDir(kernel, runsPath) || !ensureDir(kernel, stretchesPath)) {
        return false;
    }
    const uint32_t utc = static_cast<uint32_t>(run.startUtc);
    char line[192];
    char a[16], b[16], c[16], d[16];

    bool ok = true;
    {
        Appender runs(kernel, runsPath,
            "run_utc,stroller,pushed_kg,surface,runner_kg,active_s,distance_m,effort,"
            "hr_s,z0_s,z1_s,z2_s,z3_s,z4_s,z5_s,temp_c,stretches,app_version");
        float t = 0.0f;
        const bool hasTemp = meanTemp(t);
        tenths(a, sizeof(a), clampRound<int32_t>(run.pushedKg * 10.0f, 0.0f, 9999.0f));
        tenths(b, sizeof(b), clampRound<int32_t>(run.runnerKg * 10.0f, 0.0f, 9999.0f));
        tenths(c, sizeof(c), clampRound<int32_t>(run.distanceM * 10.0f, 0.0f, 2.0e9f));
        if (hasTemp) {
            tenths(d, sizeof(d), clampRound<int32_t>(t * 10.0f, -999.0f, 999.0f));
        } else {
            d[0] = '\0';
        }
        std::snprintf(line, sizeof(line),
            "%" PRIu32 ",%d,%s,%u,%s,%" PRIu32 ",%s,%s,%" PRIu32 ",%" PRIu32 ",%" PRIu32
            ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%s,%u,%" PRIu32,
            utc, run.strollerOn ? 1 : 0, a, static_cast<unsigned>(run.surface), b,
            run.activeSec, c, effortName(effort()), mHrSec,
            mZoneSec[0], mZoneSec[1], mZoneSec[2], mZoneSec[3], mZoneSec[4], mZoneSec[5],
            d, static_cast<unsigned>(mStretchCount), run.appVersion);
        runs.line(line);
        ok = runs.ok() && ok;
    }
    if (mStretchCount > 0) {
        Appender st(kernel, stretchesPath, "run_utc,start_s,speed_ms,grade_pct,hr_bpm,temp_c");
        for (std::size_t i = 0; i < mStretchCount; ++i) {
            const Stretch& s = mStretches[i];
            hundredths(a, sizeof(a), s.speedCms);
            hundredths(b, sizeof(b), s.gradeBp);
            tenths(c, sizeof(c), s.hrDeci);
            if (s.tempDeci != kNoTemp) {
                tenths(d, sizeof(d), s.tempDeci);
            } else {
                d[0] = '\0';
            }
            std::snprintf(line, sizeof(line), "%" PRIu32 ",%u,%s,%s,%s,%s",
                          utc, static_cast<unsigned>(s.startSec), a, b, c, d);
            st.line(line);
        }
        ok = st.ok() && ok;
    }
    return ok;
}

} // namespace Stroller
