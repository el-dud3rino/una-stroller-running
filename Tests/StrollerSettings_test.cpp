#include <gtest/gtest.h>

#include <string>

#include "KernelTestDoubles.hpp"
#include "SettingsSerializer.hpp"

using SDK::TestSupport::KernelFixture;

namespace {
constexpr const char* kPath = "/settings.json";
}

TEST(StrollerSettings, OnOffAndSurfaceSurviveASaveAndLoad)
{
    KernelFixture fx;
    SettingsSerializer io(fx.kernel, kPath);

    Settings out;
    out.stroller.enabled = false;
    out.stroller.surface = 2;
    ASSERT_TRUE(io.save(out));

    Settings in;
    ASSERT_TRUE(io.load(in));
    EXPECT_FALSE(in.stroller.enabled);
    EXPECT_EQ(in.stroller.surface, 2);
}

TEST(StrollerSettings, WeightsAreNotKeptInSettings)
{
    // They are the phone's: one copy, in app_config.json.
    KernelFixture fx;
    SettingsSerializer io(fx.kernel, kPath);

    Settings out;
    out.stroller.child = 41;
    ASSERT_TRUE(io.save(out));
    EXPECT_EQ(fx.fileSystem.readFile(kPath).find("41"), std::string::npos);
}

TEST(StrollerSettings, OlderFileLoadsTheDefaults)
{
    KernelFixture fx;
    fx.fileSystem.seedFile(kPath, R"({"version":1,"phone_notif_en":false})");
    SettingsSerializer io(fx.kernel, kPath);

    Settings in;
    ASSERT_TRUE(io.load(in));
    EXPECT_TRUE(in.stroller.enabled);
    EXPECT_EQ(in.stroller.surface, 0);
}

TEST(StrollerSettings, UnknownSurfaceFallsBackToRoad)
{
    KernelFixture fx;
    fx.fileSystem.seedFile(kPath, R"({"version":1,"stroller":{"enabled":true,"surface":9}})");
    SettingsSerializer io(fx.kernel, kPath);

    Settings in;
    ASSERT_TRUE(io.load(in));
    EXPECT_EQ(in.stroller.surface, 0);
}
