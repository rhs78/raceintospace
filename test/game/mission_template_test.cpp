/**
 * Tests of the mission templates (stage B2): loading and validation,
 * offering per scenario, duration preset, bonus window, name, save/load.
 */
#include <boost/test/unit_test.hpp>

#include <memory>
#include <sstream>
#include <string>

#include <cereal/archives/json.hpp>

#include "game/data.h"
#include "game/hardware_catalog.h"
#include "game/mission_template.h"
#include "game/mission_util.h"
#include "game/scenario.h"

BOOST_AUTO_TEST_SUITE(mission_template_suite)

BOOST_AUTO_TEST_CASE(file_loads_and_validates)
{
    const MissionTemplates& t = GetMissionTemplates();
    BOOST_REQUIRE_GE(t.all().size(), 13u);

    for (const MissionTemplate& m : t.all()) {
        BOOST_CHECK_LE(m.name.size(), size_t(MAX_TEMPLATE_NAME));
        BOOST_CHECK_LE(m.description.size(), size_t(MAX_TEMPLATE_TEXT));

        if (m.id.rfind("US.M", 0) == 0 && m.durationLevel != 0) {
            BOOST_CHECK_LE(m.durationLevel, 'B');  // Mercury: at most B
        }

        for (const std::string& r : m.requiredHardware) {
            BOOST_CHECK_MESSAGE(GetHardwareCatalog().FindById(r) != nullptr,
                                m.id << ": unknown hardware " << r);
        }
    }

    BOOST_CHECK_GE(t.IndexOf("US.MA9"), 0);
    BOOST_CHECK_EQUAL(t.IndexOf("NOPE"), -1);
}

BOOST_AUTO_TEST_CASE(validation_rejects_bad_files)
{
    const std::string head = "{\"templates\":[{\"id\":\"X\",\"name\":\"";
    const std::string mid = "\",\"date\":{\"year\":1961,\"month\":5},"
                            "\"base_mission\":\"";
    const std::string tail = "\",\"status\":\"flown\",\"description\":\"d\"}]}";

    BOOST_CHECK_NO_THROW(MissionTemplates::FromJsonText(
                             head + "OK" + mid + "MANNED SUBORBITAL" + tail));
    BOOST_CHECK_THROW(MissionTemplates::FromJsonText(
                          head + "OK" + mid + "NO SUCH MISSION" + tail),
                      std::runtime_error);
    BOOST_CHECK_THROW(MissionTemplates::FromJsonText(
                          head + std::string(25, 'N') + mid
                          + "MANNED SUBORBITAL" + tail),
                      std::runtime_error);
    BOOST_CHECK_THROW(MissionTemplates::FromJsonText("{}"),
                      std::runtime_error);
}

BOOST_AUTO_TEST_CASE(offered_only_in_scenarios_that_list_them)
{
    const int sub = Mission_SubOrbital;
    BOOST_CHECK(TemplatesForScenario("CLASSIC", sub).empty());
    BOOST_CHECK(TemplatesForScenario("CLASSIC", Mission_Earth_Orbital).empty());

    const auto hist = TemplatesForScenario("HISTORICAL_US", sub);
    BOOST_CHECK_EQUAL(hist.size(), 4u);   // MR-3 .. MR-6
    BOOST_CHECK_EQUAL(TemplatesForScenario("HISTORICAL_US",
                                           Mission_Earth_Orbital).size(), 4u);
    BOOST_CHECK_EQUAL(TemplatesForScenario("HISTORICAL_US",
                                           Mission_U_SubOrbital).size(), 2u);
    BOOST_CHECK_EQUAL(TemplatesForScenario("HISTORICAL_US",
                                           Mission_Unmanned_Earth_Orbital).size(),
                      2u);
    BOOST_CHECK_EQUAL(TemplatesForScenario("HISTORICAL_US",
                                           Mission_Orbital_Duration).size(), 1u);
    BOOST_CHECK(TemplatesForScenario("HISTORICAL_US",
                                     Mission_LunarFlyby).empty());
}

BOOST_AUTO_TEST_CASE(duration_level_preset)
{
    const MissionTemplate* ma10 = TemplateOf(TemplateFieldOf("US.MA10"));
    BOOST_REQUIRE(ma10 != nullptr);
    BOOST_CHECK_EQUAL(ma10->baseMission, int(Mission_Orbital_Duration));
    BOOST_CHECK_EQUAL(TemplateDurationValue(*ma10), 2);   // level B

    const MissionTemplate* ma9 = TemplateOf(TemplateFieldOf("US.MA9"));
    BOOST_REQUIRE(ma9 != nullptr);
    BOOST_CHECK_EQUAL(TemplateDurationValue(*ma9), 0);    // level A: no step
    BOOST_CHECK(TemplateOf(0) == nullptr);
}

BOOST_AUTO_TEST_CASE(bonus_window_is_plus_minus_six_months)
{
    const MissionTemplate* ma6 = TemplateOf(TemplateFieldOf("US.MA6"));
    BOOST_REQUIRE(ma6 != nullptr);   // February 1962
    // launch month is 0-based: 1 = February
    BOOST_CHECK(TemplateBonusDue(*ma6, 62, 1));
    BOOST_CHECK(TemplateBonusDue(*ma6, 61, 8));    // Sep 1961: 5 months before
    BOOST_CHECK(TemplateBonusDue(*ma6, 62, 7));    // Aug 1962: 6 months after
    BOOST_CHECK(!TemplateBonusDue(*ma6, 62, 8));   // 7 months after
    BOOST_CHECK(!TemplateBonusDue(*ma6, 61, 6));   // 7 months before
    BOOST_CHECK_EQUAL(TemplateBonusPoints(TemplateFieldOf("US.MA6"), 62, 1), 2);
    BOOST_CHECK_EQUAL(TemplateBonusPoints(TemplateFieldOf("US.MA6"), 63, 1), 0);
    BOOST_CHECK_EQUAL(TemplateBonusPoints(0, 62, 1), 0);

    // Cancelled flights never give a bonus.
    BOOST_CHECK_EQUAL(TemplateBonusPoints(TemplateFieldOf("US.MA10"), 63, 5), 0);
}

BOOST_AUTO_TEST_CASE(date_text_and_wrapping)
{
    const MissionTemplate* mr3 = TemplateOf(TemplateFieldOf("US.MR3"));
    BOOST_REQUIRE(mr3 != nullptr);
    BOOST_CHECK_EQUAL(TemplateDateText(*mr3), "1961 MAY - FLOWN");
    const MissionTemplate* mr5 = TemplateOf(TemplateFieldOf("US.MR5"));
    BOOST_CHECK_EQUAL(TemplateDateText(*mr5), "1961 - CANCELLED");

    for (const MissionTemplate& m : GetMissionTemplates().all()) {
        for (const std::string& line : WrapTemplateText(m.description, 28)) {
            BOOST_CHECK_LE(line.size(), 28u + 12u);   // a long word may overhang
        }

        BOOST_CHECK_LE(WrapTemplateText(m.description, 28).size(), 5u);
    }
}

BOOST_AUTO_TEST_CASE(template_fields_survive_save_and_load)
{
    MissionType in = {};
    in.Template = 3;
    in.AirLaunch = true;
    in.Prog = 1;

    std::stringstream ss;
    {
        cereal::JSONOutputArchive ar(ss);
        ar(cereal::make_nvp("m", in));
    }

    MissionType out = {};
    {
        cereal::JSONInputArchive ar(ss);
        ar(cereal::make_nvp("m", out));
    }

    BOOST_CHECK_EQUAL(out.Template, 3);
    BOOST_CHECK(out.AirLaunch);
}

BOOST_AUTO_TEST_SUITE_END()
