//
// Created by thomasstahl on 20.12.26.
//

#include <string>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "page.h"

namespace {

using bell_tower::test::render_page;
using bell_tower::test::sample_config;
using bell_tower::web::Mode;
using ::testing::HasSubstr;
using ::testing::Not;

class StationPage : public ::testing::Test {
  protected:
    void SetUp() override {
        page = render_page(sample_config(), Mode::Station);
    }

    std::string page;
};

TEST_F(StationPage, HasEverySection) {
    for(char const* title : {"Heute", "Läuteplan", "Schläge", "Ruhezeiten", "Weckglocke", "Glockenschwung",
                             "WLAN &amp; Uhrzeit", "Sakristei"}) {
        EXPECT_THAT(page, HasSubstr(std::string("class=\"panel-title\">") + title)) << title;
    }
}

TEST_F(StationPage, ExplainsTheQuarterChime) {
    EXPECT_THAT(page, HasSubstr("Erst die Viertel"));
    EXPECT_THAT(page, Not(HasSubstr("name=\"hour_count\"")));
}

TEST_F(StationPage, HasNoTimeZoneField) {
    EXPECT_THAT(page, Not(HasSubstr("name=\"timezone\"")));
    EXPECT_THAT(page, HasSubstr("name=\"ntp_server\""));
}

TEST_F(StationPage, CalibrationButtonsNameTheirFields) {
    for(char const* field : {"pulse_a", "pulse_rest", "pulse_b"}) {
        EXPECT_THAT(page, HasSubstr(std::string("formaction=\"/position\" name=\"field\" value=\"") + field + "\""))
            << field;
    }
}

TEST_F(StationPage, AlarmsShowTheirBursts) {
    EXPECT_THAT(page, HasSubstr("name=\"a0_bursts\" min=\"0\" max=\"99\" value=\"0\""));
    EXPECT_THAT(page, HasSubstr("name=\"a1_bursts\" min=\"0\" max=\"99\" value=\"12\""));
    EXPECT_THAT(page, HasSubstr("Weckglocke testen"));
}

TEST_F(StationPage, SwingLimitsFollowTheServo) {
    EXPECT_THAT(page, HasSubstr("name=\"half_swing_ms\" min=\"300\" max=\"4000\""));
    EXPECT_THAT(page, HasSubstr("name=\"rest_pause_ms\" min=\"0\" max=\"2000\""));
}

TEST_F(StationPage, PasswordFieldStaysEmpty) {
    EXPECT_THAT(page, HasSubstr("autocomplete=\"new-password\""));
}

TEST(SetupPortalPage, OpensTheWifiSection) {
    std::string const page = render_page(sample_config(), Mode::SetupPortal);
    EXPECT_THAT(page, HasSubstr("<details class=\"panel\" open><summary><h2 class=\"panel-title\">WLAN"));
    EXPECT_THAT(page, HasSubstr("Glockenturm-Einrichtung"));
}

} // namespace
