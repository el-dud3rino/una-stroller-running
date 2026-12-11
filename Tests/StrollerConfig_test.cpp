#include <gtest/gtest.h>

#include <string>

#include "KernelTestDoubles.hpp"
#include "StrollerConfig.hpp"

using SDK::TestSupport::KernelFixture;

namespace {
constexpr const char* kPath = "/app_config.json";
}

TEST(StrollerConfig, NoFileGivesTheDefaults)
{
    KernelFixture fx;
    StrollerConfig cfg(fx.kernel);

    Stroller::Setup s;
    s.stroller = 1;
    s.child    = 2;
    s.extra    = 3;
    cfg.load(s);

    EXPECT_TRUE(s.inPounds);
    EXPECT_EQ(s.stroller, 25);
    EXPECT_EQ(s.child, 25);
    EXPECT_EQ(s.extra, 0);
}

TEST(StrollerConfig, ReadsWhatThePhoneWrote)
{
    KernelFixture fx;
    fx.fileSystem.seedFile(kPath,
        R"({"schema":1,"values":{"weightsInPounds":false,"strollerWeight":12,"childWeight":14,"extraWeight":3}})");
    StrollerConfig cfg(fx.kernel);

    Stroller::Setup s;
    s.enabled = false;
    s.surface = 2;
    cfg.load(s);

    EXPECT_FALSE(s.inPounds);
    EXPECT_EQ(s.stroller, 12);
    EXPECT_EQ(s.child, 14);
    EXPECT_EQ(s.extra, 3);
    // The on-watch settings are not the file's.
    EXPECT_FALSE(s.enabled);
    EXPECT_EQ(s.surface, 2);
}

TEST(StrollerConfig, ClampsOutOfRangeWeights)
{
    KernelFixture fx;
    fx.fileSystem.seedFile(kPath,
        R"({"schema":1,"values":{"strollerWeight":900,"childWeight":-4,"extraWeight":101}})");
    StrollerConfig cfg(fx.kernel);

    Stroller::Setup s;
    cfg.load(s);
    EXPECT_EQ(s.stroller, Stroller::Setup::kMaxWeight);
    EXPECT_EQ(s.child, 0);
    EXPECT_EQ(s.extra, Stroller::Setup::kMaxExtra);
}

TEST(StrollerConfig, WritesBackOnlyTheWeightThatChanged)
{
    KernelFixture fx;
    fx.fileSystem.seedFile(kPath,
        R"({"schema":1,"values":{"weightsInPounds":true,"childWeight":22,"fromNewerApp":7}})");
    StrollerConfig cfg(fx.kernel);

    Stroller::Setup s;
    cfg.load(s);
    s.child = 27;
    ASSERT_TRUE(cfg.save(s));

    const std::string file = fx.fileSystem.readFile(kPath);
    EXPECT_NE(file.find("\"childWeight\":27"), std::string::npos) << file;
    // The stroller still follows the app's default: the user never set it.
    EXPECT_EQ(file.find("strollerWeight"), std::string::npos) << file;
    // A key this version does not know is kept.
    EXPECT_NE(file.find("\"fromNewerApp\":7"), std::string::npos) << file;

    // And it reads back.
    Stroller::Setup again;
    StrollerConfig(fx.kernel).load(again);
    EXPECT_EQ(again.child, 27);
}

TEST(StrollerConfig, NothingChangedWritesNoFile)
{
    KernelFixture fx;
    StrollerConfig cfg(fx.kernel);

    Stroller::Setup s;
    cfg.load(s);
    ASSERT_TRUE(cfg.save(s));
    EXPECT_TRUE(fx.fileSystem.readFile(kPath).empty());
}

TEST(StrollerConfig, LoadSeesAChangeTheWatchSaved)
{
    KernelFixture fx;
    StrollerConfig cfg(fx.kernel);

    Stroller::Setup s;
    cfg.load(s);
    s.stroller = 31;
    ASSERT_TRUE(cfg.save(s));

    Stroller::Setup reread;
    cfg.load(reread);
    EXPECT_EQ(reread.stroller, 31);
}
