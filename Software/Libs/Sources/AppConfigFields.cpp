#include "AppConfigFields.hpp"

namespace StrollerConfigFields {

using SDK::AppConfig;

// Every value here must match Output/app-manifest.json exactly, and the
// bounds Stroller::Setup's kMaxWeight and kMaxExtra.
const AppConfig::Field kFields[] = {
    AppConfig::boolField("weightsInPounds", true),
    AppConfig::intField("strollerWeight", 25, 0, 150),
    AppConfig::intField("childWeight", 25, 0, 150),
    AppConfig::intField("extraWeight", 0, 0, 100),
};

const size_t kFieldCount = sizeof(kFields) / sizeof(kFields[0]);

} // namespace StrollerConfigFields
