/**
 ******************************************************************************
 * @file    StrollerConfig.hpp
 * @brief   The weights in the phone's configuration file, read and written back.
 *
 * The companion app writes app_config.json when the app is installed or its
 * configuration edited; the app reads it when it starts. A weight changed on
 * the watch is written back to the same file, so the phone shows it the next
 * time its edit screen opens, and there is one value, never two that
 * disagree. Only a weight that changed is written: a field the user never
 * set stays unset, and keeps following the app's default.
 *
 * Service thread only: SDK::AppConfig is not thread-safe, and must not be
 * made in a constructor (see the SDK's app-config-fields.md).
 ******************************************************************************
 */

#ifndef STROLLER_CONFIG_HPP
#define STROLLER_CONFIG_HPP

#include <memory>

#include "SDK/Kernel/Kernel.hpp"
#include "SDK/AppConfig/AppConfig.hpp"

#include "StrollerSetup.hpp"

class StrollerConfig
{
public:
    explicit StrollerConfig(const SDK::Kernel& kernel) : mKernel(kernel) {}

    /// Read the file (again) and put its weights and unit into @p setup.
    /// The on-watch fields of @p setup are left alone.
    void load(Stroller::Setup& setup);

    /// Write the weights of @p setup that differ from the file's. True if
    /// nothing needed writing or the write worked.
    bool save(const Stroller::Setup& setup);

private:
    const SDK::Kernel&               mKernel;
    std::unique_ptr<SDK::AppConfig>  mConfig;

    SDK::AppConfig& config();
};

#endif // STROLLER_CONFIG_HPP
