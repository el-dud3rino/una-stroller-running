#include "StrollerConfig.hpp"

#include "AppConfigFields.hpp"

namespace F = StrollerConfigFields;

SDK::AppConfig& StrollerConfig::config()
{
    if (!mConfig) {
        mConfig.reset(new SDK::AppConfig(mKernel, F::kFileName, F::kFields, F::kFieldCount));
    }
    return *mConfig;
}

void StrollerConfig::load(Stroller::Setup& setup)
{
    mConfig.reset();   // Read the file as it is now.
    SDK::AppConfig& c = config();

    // getInt clamps to the declared bounds, which match Setup's.
    setup.inPounds = c.getBool(F::kInPounds);
    setup.stroller = static_cast<uint16_t>(c.getInt(F::kStroller));
    setup.child    = static_cast<uint16_t>(c.getInt(F::kChild));
    setup.extra    = static_cast<uint16_t>(c.getInt(F::kExtra));
}

bool StrollerConfig::save(const Stroller::Setup& setup)
{
    SDK::AppConfig& c = config();
    bool dirty = false;

    const auto put = [&](const char* id, uint16_t value) {
        if (c.getInt(id) != static_cast<int32_t>(value)) {
            c.setInt(id, value);
            dirty = true;
        }
    };
    put(F::kStroller, setup.stroller);
    put(F::kChild,    setup.child);
    put(F::kExtra,    setup.extra);

    return !dirty || c.save();
}
