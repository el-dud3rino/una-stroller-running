/**
 ******************************************************************************
 * @file    AppConfigFields.hpp
 * @brief   The app's copy of the configuration contract in its app-manifest.json.
 * @details app-manifest.json never reaches the watch, so the app repeats the id,
 *          type, default and bounds of every field here. Check the two agree with
 *          the SDK's validate_app_config.py --check-bounds (see the README).
 *
 *          Keep the table in one file, one entry per line, with plain literals:
 *          that is the form the checker parses.
 ******************************************************************************
 */

#ifndef APP_CONFIG_FIELDS_HPP
#define APP_CONFIG_FIELDS_HPP

#include "SDK/AppConfig/AppConfig.hpp"

#include <cstddef>

namespace StrollerConfigFields {

/// The values file the companion app writes, as declared by "configFile".
constexpr const char *kFileName = "app_config.json";

constexpr const char *kInPounds = "weightsInPounds";
constexpr const char *kStroller = "strollerWeight";
constexpr const char *kChild    = "childWeight";
constexpr const char *kExtra    = "extraWeight";

/// The declaration, mirroring app-manifest.json's "configFields".
extern const SDK::AppConfig::Field kFields[];
extern const size_t kFieldCount;

} // namespace StrollerConfigFields

#endif // APP_CONFIG_FIELDS_HPP
