#include <gtest/gtest.h>

#include "esphome/components/bme68x_bsec2/bme68x_bsec2.h"

// The unit test build defines USE_BSEC2 and builds against the library double in __sdk; clang-tidy does not.
#ifdef USE_BSEC2

namespace esphome::bme68x_bsec2::testing {
namespace {

class TestBSEC2 : public BME68xBSEC2Component {
 public:
  uint32_t get_hash() override { return 0; }
  void drop_scheduled_work() {
    // setup() that continues schedules the next run and read; drop them before the component is destroyed.
    this->cancel_timeout(static_cast<uint32_t>(0));
    this->cancel_timeout(static_cast<uint32_t>(1));
  }
};

class BSEC2SetupTest : public ::testing::Test {
 protected:
  void SetUp() override {
    bsec2_double::get_state_calls = 0;
    bsec2_double::update_subscription_status = BSEC_OK;
    this->component.set_temperature_sensor(&this->temperature);
    this->component.set_pressure_sensor(&this->pressure);
    this->component.set_humidity_sensor(&this->humidity);
  }

  void TearDown() override { this->component.drop_scheduled_work(); }

  void configure_ulp_hub_with_lp_overrides() {
    this->component.set_sample_rate(SAMPLE_RATE_ULP);
    this->component.set_temperature_sample_rate(SAMPLE_RATE_LP);
    this->component.set_pressure_sample_rate(SAMPLE_RATE_LP);
    this->component.set_humidity_sample_rate(SAMPLE_RATE_LP);
  }

  TestBSEC2 component;
  sensor::Sensor temperature, pressure, humidity;
};

TEST_F(BSEC2SetupTest, SetupSucceedsWhenSubscriptionStatusIsOk) {
  this->configure_ulp_hub_with_lp_overrides();
  this->component.setup();
  EXPECT_FALSE(this->component.is_failed());
  // setup() disables the loop after a successful subscription.
  EXPECT_TRUE(this->component.is_idle());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchContinuesForUlpHubWithLpOverrides) {
  this->configure_ulp_hub_with_lp_overrides();
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_FALSE(this->component.is_failed());
  EXPECT_TRUE(this->component.is_idle());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchContinuesWhenOnlyTemperatureOverridesToLp) {
  this->component.set_sample_rate(SAMPLE_RATE_ULP);
  this->component.set_temperature_sample_rate(SAMPLE_RATE_LP);
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_FALSE(this->component.is_failed());
  EXPECT_TRUE(this->component.is_idle());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchContinuesWhenOnlyPressureOverridesToLp) {
  this->component.set_sample_rate(SAMPLE_RATE_ULP);
  this->component.set_pressure_sample_rate(SAMPLE_RATE_LP);
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_FALSE(this->component.is_failed());
  EXPECT_TRUE(this->component.is_idle());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchContinuesWhenOnlyHumidityOverridesToLp) {
  this->component.set_sample_rate(SAMPLE_RATE_ULP);
  this->component.set_humidity_sample_rate(SAMPLE_RATE_LP);
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_FALSE(this->component.is_failed());
  EXPECT_TRUE(this->component.is_idle());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchFailsWithoutAnLpOverride) {
  this->component.set_sample_rate(SAMPLE_RATE_ULP);
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_TRUE(this->component.is_failed());
  EXPECT_FALSE(this->component.is_idle());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchFailsWhenSensorsStayOnUlp) {
  this->component.set_sample_rate(SAMPLE_RATE_ULP);
  this->component.set_temperature_sample_rate(SAMPLE_RATE_ULP);
  this->component.set_pressure_sample_rate(SAMPLE_RATE_ULP);
  this->component.set_humidity_sample_rate(SAMPLE_RATE_ULP);
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_TRUE(this->component.is_failed());
}

TEST_F(BSEC2SetupTest, SampleRateMismatchFailsOnAnLpHub) {
  this->component.set_sample_rate(SAMPLE_RATE_LP);
  this->component.set_temperature_sample_rate(SAMPLE_RATE_LP);
  bsec2_double::update_subscription_status = BSEC_W_SU_SAMPLERATEMISMATCH;
  this->component.setup();
  EXPECT_TRUE(this->component.is_failed());
}

TEST_F(BSEC2SetupTest, OtherSubscriptionErrorsStayFatalOnAnUlpHubWithLpOverrides) {
  this->configure_ulp_hub_with_lp_overrides();
  bsec2_double::update_subscription_status = BSEC_E_SU_SAMPLERATELIMITS;
  this->component.setup();
  EXPECT_TRUE(this->component.is_failed());
}

TEST_F(BSEC2SetupTest, InfoStatusForNoSubscribedOutputsStaysFatal) {
  this->configure_ulp_hub_with_lp_overrides();
  bsec2_double::update_subscription_status = BSEC_I_SU_SUBSCRIBEDOUTPUTGATES;
  this->component.setup();
  EXPECT_TRUE(this->component.is_failed());
}

}  // namespace
}  // namespace esphome::bme68x_bsec2::testing
#endif  // USE_BSEC2
